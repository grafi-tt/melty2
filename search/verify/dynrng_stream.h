// SPDX-License-Identifier: Apache-2.0
// The output stream tested by the tools of verify/ (generate, bcsub, practrand and hwd32), given by their common
// flags:
//   --structure S  the structure: the ops, a name kXxx of arx.h, or @FILE (see structure_text; default kMelty2)
//   --m M          the first M ops of the structure (default: all of them)
//   --seed N       the key of melty2_init(N, 0, 0, 0) (default 0), modified by MELTY2_KEYMOD (see keymod.h)
//   --swap         the halves of the counter swapped (the upper 32bit incrementing first)
//   --pair C:MASK  the outputs of two keys combined by C (xor, interleave or sub; see Combine): the key above, and that
//                  of the seed N + 0x10000 sharing the words in MASK with it (bit i set: word i is shared)
//   --streams ctr:b:c  the interleaved outputs of 2^b streams (1 <= b <= 12), as testu01_stest --streams: the output
//                  at the position p is that of the stream s = p mod 2^b at its index p >> b, the position
//                  index + (s << c) of the stream above
// The tools take them by parse_flags of common/flags.h, and make the stream by DynRngStream().
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "arx.h"
#include "verify/dynrng.h"

namespace melty2::search::verify {

class DynRngStream {
public:
    // the stream of the flags, compiling the structure (see DynRng); throws std::invalid_argument for invalid flags
    DynRngStream();

    // the next n words of the stream to out
    void fill(uint32_t* out, size_t n);

    // the generator of TestU01 and the results name it by this: e.g. "M=19 seed0=1 swap32 streams=ctr:4:48"
    const std::string& name() const { return name_; }
    // a line describing the stream for the log: the structure, M, the seed, MELTY2_KEYMOD and the flags above
    const std::string& description() const { return description_; }

private:
    // The combination of the outputs of the two keys of --pair, a and b, at the same counters, as one stream:
    //   kXor: a(c) ^ b(c); kInterleave: a(c), b(c) in turn; kSub: a(c) - b(c)
    // e.g. of keys sharing some words, as related keys arise when seeds share parts.
    enum class Combine { kXor, kInterleave, kSub };
    // the combination named xor, interleave or sub; throws std::invalid_argument for another name
    static Combine parse_combine(std::string_view name);

    // The outputs of the n positions from p of the stream of a single key, or of the paired keys combined by
    // combine_, to out: the position p is the counter p, except for kInterleave, where it is a(p / 2) if p is even,
    // else b(p / 2) (n a multiple of kBlock, and p even).
    void fill_positions(uint64_t p, uint32_t* out, size_t n) const;

    // (a block of the paired keys interleaved is kLanes counters of both)
    static constexpr size_t kBlock = 2 * DynRng::kLanes;

    std::unique_ptr<DynRng> gen_;
    arx::Key key_{}, key2_{};
    bool paired_ = false;
    Combine combine_{};
    int swp_ = 0;
    int sbits_ = 0, cbit_ = 0;  // the streams; sbits_ = 0 for a single stream
    uint64_t index_ = 0;        // the index of the next block (of kBlock positions) of every stream
    std::vector<uint32_t> buf_, tmp_;
    size_t buf_at_ = 0;  // the next word of buf_ (buf_.size(): none left)
    std::string name_, description_;
};

}  // namespace melty2::search::verify
