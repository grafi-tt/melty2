// SPDX-License-Identifier: Apache-2.0
// bcsub [flags] [tests...] : tests of TestU01 on the output stream of the flags of ../dynrng_stream.h (--structure,
// --m, --seed, --swap, --pair, --streams), by default the selected tests of BigCrush (by the numbers of
// bbattery_RepeatBigCrush), which are a subset that took long for weak structures if no test is given.
//   --battery B      small, crush or big for the whole SmallCrush, Crush or BigCrush
#include <array>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

extern "C" {
#include <bbattery.h>
#include <unif01.h>
}

#include "common/flags.h"
#include "common/logging.h"
#include "common/number.h"
#include "verify/dynrng_stream.h"

ABSL_FLAG(std::string, battery, "",
          "small, crush or big for the whole SmallCrush, Crush or BigCrush (default: the selected tests)");

namespace melty2::search {

namespace {

// the stream for next(), which TestU01 calls without arguments
std::unique_ptr<verify::DynRngStream> stream;
std::array<uint32_t, 1024> buf;
size_t buf_at = buf.size();

unsigned int next() {
    if (buf_at == buf.size()) {
        stream->fill(buf.data(), buf.size());
        buf_at = 0;
    }
    return buf[buf_at++];
}

constexpr int kDefaultTests[] = {12, 22, 23, 24, 34, 40, 41, 42, 43, 44, 45, 66,
                                 67, 76, 77, 78, 79, 80, 81, 82, 93, 94, 95, 96};

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg =
        parse_flags(argc, argv, "bcsub [flags] [tests...]: tests of TestU01 on the output stream");
    const std::string battery = absl::GetFlag(FLAGS_battery);
    if (!battery.empty() && battery != "small" && battery != "crush" && battery != "big") usage();
    if (!battery.empty() && !arg.empty()) {
        LOG(ERROR) << "test numbers are only for the selected tests of BigCrush";
        return 1;
    }
    std::array<int, 200> rep{};
    for (const std::string_view a : arg) {
        const int t = number::parse<int>(a);
        if (t < 1 || t > 106) {
            LOG(ERROR) << "test numbers must be in [1, 106]";
            return 1;
        }
        rep[t] = 1;
    }
    if (arg.empty())
        for (const int t : kDefaultTests) rep[t] = 1;
    stream = std::make_unique<verify::DynRngStream>();
    std::fprintf(stderr, "bcsub: %s\n", stream->description().c_str());
    std::string name = stream->name();
    unif01_Gen* g = unif01_CreateExternGenBits(name.data(), next);
    if (battery.empty())
        bbattery_RepeatBigCrush(g, rep.data());
    else if (battery == "small")
        bbattery_SmallCrush(g);
    else if (battery == "crush")
        bbattery_Crush(g);
    else
        bbattery_BigCrush(g);
    unif01_DeleteExternGenBits(g);
    return 0;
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
