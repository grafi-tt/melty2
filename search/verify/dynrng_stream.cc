// SPDX-License-Identifier: Apache-2.0
// See dynrng_stream.h.
#include "verify/dynrng_stream.h"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>

#include "common/flags.h"
#include "common/number.h"
#include "keymod.h"

ABSL_FLAG(std::string, structure, "kMelty2", "the structure: the ops, a name kXxx of arx.h, or @FILE");
ABSL_FLAG(int, m, 0, "the first M ops of the structure (default: all of them)");
ABSL_FLAG(uint32_t, seed, 0, "the key of melty2_init(seed, 0, 0, 0), modified by MELTY2_KEYMOD");
ABSL_FLAG(bool, swap, false, "the halves of the counter swapped (the upper 32bit incrementing first)");
ABSL_FLAG(std::string, pair, "",
          "the outputs of two keys combined by C:MASK (C xor, interleave or sub; MASK the words shared with the key of "
          "seed + 0x10000)");
ABSL_FLAG(std::string, streams, "", "the interleaved outputs of 2^b streams \"ctr:b:c\" (1 <= b <= 12)");

namespace melty2::search::verify {

DynRngStream::DynRngStream() {
    const arx::Arx a = arx::parse(structure_text(absl::GetFlag(FLAGS_structure)));
    const int m = absl::GetFlag(FLAGS_m) ? absl::GetFlag(FLAGS_m) : static_cast<int>(a.size());
    const uint32_t seed = absl::GetFlag(FLAGS_seed);
    swp_ = absl::GetFlag(FLAGS_swap);
    key_ = keymod::seed_key(seed);
    keymod::from_env(key_);

    // --pair C:MASK
    const std::string pair = absl::GetFlag(FLAGS_pair);
    if (!pair.empty()) {
        const size_t colon = pair.find(':');
        if (colon == std::string::npos) throw std::invalid_argument(std::format("--pair={} is not C:MASK", pair));
        combine_ = parse_combine(std::string_view(pair).substr(0, colon));
        const int mask = number::parse<int>(std::string_view(pair).substr(colon + 1));
        if (mask < 0 || mask >= 1 << 6)
            throw std::invalid_argument(std::format("--pair mask {} is not of the 6 words", mask));
        paired_ = true;
        key2_ = keymod::seed_key(seed + 0x10000);
        for (int i = 0; i < 6; ++i)
            if (mask >> i & 1) key2_[i] = key_[i];
    }

    // --streams ctr:b:c
    const std::string streams = absl::GetFlag(FLAGS_streams);
    if (!streams.empty()) {
        std::string_view s = streams;
        const auto field = [&s]() -> std::optional<int> {
            if (!s.starts_with(':')) return std::nullopt;
            s.remove_prefix(1);
            return number::take<int>(s);
        };
        const bool ctr = s.starts_with("ctr");
        if (ctr) s.remove_prefix(3);
        const std::optional<int> b = ctr ? field() : std::nullopt, c = b ? field() : std::nullopt;
        if (!c || !s.empty() || *b < 1 || *b > 12 || *c < 0 || *c > 63)
            throw std::invalid_argument(std::format("--streams={} is not ctr:b:c with 1 <= b <= 12", streams));
        // (the positions of a stream of interleaved keys start at even ones)
        if (paired_ && combine_ == Combine::kInterleave && *c == 0)
            throw std::invalid_argument("--streams=ctr:b:0 with --pair=interleave");
        sbits_ = *b;
        cbit_ = *c;
        tmp_.resize(kBlock);
    }
    buf_.resize(kBlock << sbits_);
    buf_at_ = buf_.size();

    gen_ = std::make_unique<DynRng>(a, m);

    name_ = std::format("M={} seed0={}{}{}{}", m, seed, swp_ ? " swap32" : "",
                        sbits_ ? std::format(" streams=ctr:{}:{}", sbits_, cbit_) : "", paired_ ? " pair=" + pair : "");
    const char* const km = std::getenv("MELTY2_KEYMOD");
    description_ = std::format("the first {} ops of \"{}\", seed {}{}{}{}{}{}", m, arx::to_string(a), seed,
                               km && *km ? ", MELTY2_KEYMOD " : "", km && *km ? km : "",
                               swp_ ? ", the halves of the counter swapped" : "", paired_ ? ", paired by " + pair : "",
                               sbits_ ? ", streams " + streams : "");
}

DynRngStream::Combine DynRngStream::parse_combine(std::string_view name) {
    if (name == "xor") return Combine::kXor;
    if (name == "interleave") return Combine::kInterleave;
    if (name == "sub") return Combine::kSub;
    throw std::invalid_argument(std::format("--pair: the combination {} is not xor, interleave or sub", name));
}

void DynRngStream::fill_positions(uint64_t p, uint32_t* out, size_t n) const {
    constexpr size_t kLanes = DynRng::kLanes;
    if (!paired_) {
        gen_->fill(key_, p, swp_, out, n);
        return;
    }
    uint32_t oa[kLanes], ob[kLanes];
    if (combine_ == Combine::kInterleave) {
        for (size_t i = 0; i < n; i += 2 * kLanes) {
            gen_->fill(key_, (p + i) / 2, swp_, oa, kLanes);
            gen_->fill(key2_, (p + i) / 2, swp_, ob, kLanes);
            for (size_t l = 0; l < kLanes; ++l) {
                out[i + 2 * l] = oa[l];
                out[i + 2 * l + 1] = ob[l];
            }
        }
        return;
    }
    for (size_t i = 0; i < n; i += kLanes) {
        gen_->fill(key_, p + i, swp_, oa, kLanes);
        gen_->fill(key2_, p + i, swp_, ob, kLanes);
        for (size_t l = 0; l < kLanes; ++l) out[i + l] = combine_ == Combine::kXor ? oa[l] ^ ob[l] : oa[l] - ob[l];
    }
}

void DynRngStream::fill(uint32_t* out, size_t n) {
    while (n > 0) {
        if (buf_at_ == buf_.size()) {
            // a block of every stream, directly to out if it takes whole blocks of a single stream
            if (sbits_ == 0 && n >= kBlock) {
                const size_t len = n / kBlock * kBlock;
                fill_positions(index_ * kBlock, out, len);
                index_ += len / kBlock;
                out += len;
                n -= len;
                continue;
            }
            if (sbits_ == 0) {
                fill_positions(index_ * kBlock, buf_.data(), kBlock);
            } else {
                for (uint64_t s = 0; s < uint64_t{1} << sbits_; ++s) {
                    fill_positions(index_ * kBlock + (s << cbit_), tmp_.data(), kBlock);
                    for (size_t l = 0; l < kBlock; ++l) buf_[(l << sbits_) | s] = tmp_[l];
                }
            }
            ++index_;
            buf_at_ = 0;
        }
        const size_t len = std::min(n, buf_.size() - buf_at_);
        std::copy_n(buf_.data() + buf_at_, len, out);
        buf_at_ += len;
        out += len;
        n -= len;
    }
}

}  // namespace melty2::search::verify
