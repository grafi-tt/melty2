// SPDX-License-Identifier: Apache-2.0
// gen [flags] structure M seed swap : the output stream of the first M ops of the structure (see generator.hpp) as
// 32bit words in the byte order of the host (little-endian on x86-64 and AArch64) to stdout, e.g. for "| RNG_test
// stdin32" of PractRand. The key is that of melty2_init(seed, 0, 0, 0), modified by MELTY2_KEYMOD; with swap = 1, the
// halves of the counter are swapped.
//   --pair C:MASK  the stream of two keys combined by C (xor, interleave or sub; see verify::Combine): the key above,
//                  and that of seed + 0x10000 sharing the words in MASK with it (bit i set: word i is shared)
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"
#include "keymod.hpp"

#include "verify/generator.hpp"

ABSL_FLAG(std::string, pair, "",
          "the stream of two keys combined by C:MASK (C xor, interleave or sub; MASK the words shared)");

namespace melty2::search {

namespace {

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "gen [flags] structure M seed swap");
    if (arg.size() != 4) usage();
    const verify::Generator gen(arx::parse(verify::structure_text(arg[0])), number::parse<int>(arg[1]));
    const auto seed = number::parse<uint32_t>(arg[2]);
    const int swp = number::parse<int>(arg[3]);
    arx::Key key = keymod::seed_key(seed);
    keymod::from_env(key);
    // the second key and the combination of --pair
    const std::string pair = absl::GetFlag(FLAGS_pair);
    const bool paired = !pair.empty();
    verify::Combine combine{};
    arx::Key key2{};
    if (paired) {
        const size_t colon = pair.find(':');
        if (colon == std::string::npos) throw std::invalid_argument(std::format("--pair={} is not C:MASK", pair));
        combine = verify::parse_combine(std::string_view(pair).substr(0, colon));
        const int mask = number::parse<int>(std::string_view(pair).substr(colon + 1));
        if (mask < 0 || mask >= 1 << 6)
            throw std::invalid_argument(std::format("--pair mask {} is not of 6 words", mask));
        key2 = keymod::seed_key(seed + 0x10000);
        for (int i = 0; i < 6; ++i)
            if (mask >> i & 1) key2[i] = key[i];
    }
    constexpr int kBuf = 1 << 16;
    std::vector<uint32_t> buf(kBuf);
    for (uint64_t pos = 0;; pos += kBuf) {
        if (paired)
            gen.fill_pair(key, key2, combine, pos, swp, buf.data(), kBuf);
        else
            gen.fill(key, pos, swp, buf.data(), kBuf);
        if (std::fwrite(buf.data(), 4, kBuf, stdout) != kBuf) return 0;
    }
}

}  // namespace

}  // namespace melty2::search

int main(int argc, char** argv) {
    using namespace melty2::search;
    init_logging();
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        LOG(ERROR) << e.what();
        return 1;
    }
}
