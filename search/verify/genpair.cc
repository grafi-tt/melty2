// SPDX-License-Identifier: Apache-2.0
// genpair structure M seed swap mask mode : a stream of the first M ops of the structure (see gen.cc) combining two
// keys which share the words in mask (bit i set: word i is shared). Key A is from seed, and key B takes the other words
// from seed + 0x10000. mode 0: A(c) ^ B(c); 1: A(c), B(c) interleaved; 2: A(c) - B(c).
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"
#include "keymod.hpp"

#include "verify/generator.hpp"

namespace melty2::search {

namespace {

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "genpair structure M seed swap mask mode");
    if (arg.size() != 6) usage();
    const verify::Generator gen(arx::parse(verify::structure_text(arg[0])), number::parse<int>(arg[1]));
    const auto seed = number::parse<uint32_t>(arg[2]);
    const int swp = number::parse<int>(arg[3]), mask = number::parse<int>(arg[4]), mode = number::parse<int>(arg[5]);
    arx::Key a = keymod::seed_key(seed), b = keymod::seed_key(seed + 0x10000);
    keymod::from_env(a);
    for (int i = 0; i < 6; ++i)
        if (mask >> i & 1) b[i] = a[i];
    constexpr int kOut = 1 << 14;
    std::vector<uint32_t> out(kOut);
    constexpr int kLanes = verify::Generator::kLanes;
    std::array<uint32_t, kLanes> ba, bb;
    uint64_t ctr = 0;
    for (;;) {
        for (int o = 0; o < kOut;) {
            gen.fill(a, ctr, swp, ba.data(), kLanes);
            gen.fill(b, ctr, swp, bb.data(), kLanes);
            ctr += kLanes;
            for (int l = 0; l < kLanes; ++l) {
                if (mode == 0)
                    out[o++] = ba[l] ^ bb[l];
                else if (mode == 2)
                    out[o++] = ba[l] - bb[l];
                else {
                    out[o++] = ba[l];
                    out[o++] = bb[l];
                }
            }
        }
        if (std::fwrite(out.data(), 4, kOut, stdout) != kOut) return 0;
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
