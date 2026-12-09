// SPDX-License-Identifier: Apache-2.0
// hwd32 [flags] [-- hwd options...] : the Hamming-weight dependency test (hwd.c; see CMakeLists.txt) on the output
// stream of the flags of ../dynrng_stream.h (--structure, --m, --seed, --swap, --pair, --streams). The positional
// arguments go to the main() of hwd.c (compiled as hwd_main), e.g. "-- 1e14 --progress --low-pv=1e-20" ("--" before
// its options starting with "-"). The words of the stream are made in the process (prngs_hwd.c calls
// melty2_hwd_fill).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "common/flags.h"
#include "common/logging.h"
#include "verify/dynrng_stream.h"

extern "C" int hwd_main(int argc, char** argv);

namespace {

std::unique_ptr<melty2::search::verify::DynRngStream> stream;

}  // namespace

// the next n words of the stream into out, for next() of prngs_hwd.c
extern "C" void melty2_hwd_fill(uint32_t* out, size_t n) {
    stream->fill(out, n);
}

int main(int argc, char** argv) {
    using namespace melty2::search;
    init_logging();
    std::vector<std::string> args = {argv[0]};
    try {
        for (const std::string_view a : parse_flags(argc, argv, "hwd32 [flags] [-- hwd options...]: the test of hwd.c"))
            args.emplace_back(a);
        stream = std::make_unique<verify::DynRngStream>();
    } catch (const std::exception& e) {
        LOG(ERROR) << e.what();
        return 1;
    }
    std::fprintf(stderr, "hwd32: %s\n", stream->description().c_str());
    std::vector<char*> hwd_argv;
    for (std::string& a : args) hwd_argv.push_back(a.data());
    hwd_argv.push_back(nullptr);
    return hwd_main(static_cast<int>(args.size()), hwd_argv.data());
}
