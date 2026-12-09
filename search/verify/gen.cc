// SPDX-License-Identifier: Apache-2.0
// gen structure M seed swap : the output stream of the first M ops of the structure (see generator.hpp) as 32bit words
// in the byte order of the host (little-endian on x86-64 and AArch64) to stdout, e.g. for "| RNG_test stdin32" of
// PractRand. The key is that of melty2_init(seed, 0, 0, 0), modified by MELTY2_KEYMOD; with swap = 1, the halves of
// the counter are swapped.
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
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "gen structure M seed swap");
    if (arg.size() != 4) usage();
    const verify::Generator gen(arx::parse(verify::structure_text(arg[0])), number::parse<int>(arg[1]));
    const int swp = number::parse<int>(arg[3]);
    arx::Key key = keymod::seed_key(number::parse<uint32_t>(arg[2]));
    keymod::from_env(key);
    constexpr int kBuf = 1 << 16;
    std::vector<uint32_t> buf(kBuf);
    uint64_t ctr = 0;
    for (;;) {
        gen.fill(key, ctr, swp, buf.data(), kBuf);
        ctr += kBuf;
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
