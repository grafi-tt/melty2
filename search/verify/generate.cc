// SPDX-License-Identifier: Apache-2.0
// generate [flags] : the output stream of the flags of stream.hpp (--structure, --m, --seed, --swap, --pair,
// --streams) as 32bit words in the byte order of the host (little-endian on x86-64 and AArch64) to stdout, e.g. for
// another test reading them.
#include <cstdio>
#include <exception>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "common/logging.hpp"
#include "verify/stream.hpp"

namespace melty2::search {

namespace {

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "generate [flags]: the output stream to stdout");
    if (!arg.empty()) usage();
    verify::Stream stream;
    constexpr int kBuf = 1 << 16;
    std::vector<uint32_t> buf(kBuf);
    for (;;) {
        stream.fill(buf.data(), kBuf);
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
