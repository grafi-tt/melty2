// SPDX-License-Identifier: Apache-2.0
// genlow [flags] structure M seed swap nbits : the lower nbits bits (after >> shift) of the outputs of
// the first M ops of the structure (see gen.cc), packed into 32bit words from the LSB, to stdout. The least
// significant bits of ARX outputs mix slowly, as an addition has no carry into bit 0, so their stream
// is tested separately.
//   --shift N      right shift of the outputs before taking the lower bits (default 0)
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "keymod.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"

#include "verify/generator.hpp"

ABSL_FLAG(int, shift, 0, "right shift of the outputs before taking the lower bits");

namespace melty2::search {

namespace {

int run(int argc, char **argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "genlow [flags] structure M seed swap nbits");
    if (arg.size() != 5) usage();
    const verify::Generator gen(arx::parse(verify::structure_text(arg[0])), number::parse<int>(arg[1]));
    const int sh = absl::GetFlag(FLAGS_shift);
    const auto seed = number::parse<uint32_t>(arg[2]);
    const int swp = number::parse<int>(arg[3]), nb = number::parse<int>(arg[4]);
    if (nb < 1 || nb > 32 || 32 % nb != 0) {
        LOG(ERROR) << "nbits must divide 32";
        return 1;
    }
    arx::Key key = keymod::seed_key(seed);
    keymod::from_env(key);
    const uint32_t mask = nb == 32 ? ~UINT32_C(0) : ((UINT32_C(1) << nb) - 1);
    const int per = 32 / nb;  // outputs per packed word
    constexpr int kOut = 1 << 14;
    std::vector<uint32_t> out(kOut);
    constexpr int kLanes = verify::Generator::kLanes;
    std::array<uint32_t, kLanes> buf;
    uint64_t ctr = 0;
    for (;;) {
        for (int o = 0; o < kOut;) {
            gen.fill(key, ctr, swp, buf.data(), kLanes);
            ctr += kLanes;
            for (int base = 0; base < kLanes; base += per, ++o) {
                uint32_t w = 0;
                for (int f = 0; f < per; ++f) w |= ((buf[base + f] >> sh) & mask) << (f * nb);
                out[o] = w;
            }
        }
        if (std::fwrite(out.data(), 4, kOut, stdout) != kOut) return 0;
    }
}

}  // namespace

}  // namespace melty2::search

int main(int argc, char **argv) {
    using namespace melty2::search;
    init_logging();
    try {
        return run(argc, argv);
    } catch (const std::exception &e) {
        LOG(ERROR) << e.what();
        return 1;
    }
}
