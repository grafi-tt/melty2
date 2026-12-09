// SPDX-License-Identifier: Apache-2.0
// bcsub [flags] structure M seed swap [tests...] : tests of TestU01 for the first M ops of the
// structure (see ../gen.cc), by default the selected tests of BigCrush (by the numbers of
// bbattery_RepeatBigCrush), which are a subset that took long for weak structures if no test is given.
//   --battery B      small, crush or big for the whole SmallCrush, Crush or BigCrush
//   --streams S      the interleaved outputs of 2^b streams "ctr:b:c" (b <= 12), as testu01_stest --streams:
//                    the output at the position p is that of the stream s = p mod 2^b at its index
//                    p >> b, of the counter index + (s << c)
#include <array>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

extern "C" {
#include <bbattery.h>
#include <unif01.h>
}

#include "common/flags.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"
#include "keymod.hpp"

#include "verify/generator.hpp"

ABSL_FLAG(std::string, battery, "",
          "small, crush or big for the whole SmallCrush, Crush or BigCrush (default: the selected tests)");
ABSL_FLAG(std::string, streams, "",
          "the interleaved outputs of 2^b streams \"ctr:b:c\" (b <= 12), as testu01_stest --streams");

namespace melty2::search {

namespace {

constexpr int kLanes = verify::Generator::kLanes;

// the generator state for next(), which TestU01 calls without arguments
struct Stream {
    std::unique_ptr<verify::Generator> gen;
    int swp = 0;
    arx::Key key{};
    int sbits = 0, cbit = 0;  // the streams (see -m); sbits = 0 for a single stream
    std::vector<uint32_t> buf = std::vector<uint32_t>(1024);
    std::array<uint32_t, kLanes> tmp{};
    uint64_t ctr = 0;  // the index of the next block in every stream
    size_t idx = 1024;
} stream;

void refill() {
    auto& st = stream;
    if (st.sbits == 0) {
        st.gen->fill(st.key, st.ctr, st.swp, st.buf.data(), st.buf.size());
        st.ctr += st.buf.size();
        return;
    }
    const uint64_t ns = uint64_t{1} << st.sbits;
    for (uint64_t s = 0; s < ns; ++s) {
        st.gen->fill(st.key, st.ctr + (s << st.cbit), st.swp, st.tmp.data(), kLanes);
        for (int l = 0; l < kLanes; ++l) st.buf[(static_cast<uint64_t>(l) << st.sbits) | s] = st.tmp[l];
    }
    st.ctr += kLanes;
}

unsigned int next() {
    if (stream.idx >= stream.buf.size()) {
        refill();
        stream.idx = 0;
    }
    return stream.buf[stream.idx++];
}

constexpr int kDefaultTests[] = {12, 22, 23, 24, 34, 40, 41, 42, 43, 44, 45, 66,
                                 67, 76, 77, 78, 79, 80, 81, 82, 93, 94, 95, 96};

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "bcsub [flags] structure M seed swap [tests...]");
    const std::string battery = absl::GetFlag(FLAGS_battery), streams = absl::GetFlag(FLAGS_streams);
    if (!streams.empty()) {
        // "ctr:b:c"
        std::string_view s = streams;
        const auto field = [&s]() -> std::optional<int> {
            if (!s.starts_with(':')) return std::nullopt;
            s.remove_prefix(1);
            return number::take<int>(s);
        };
        const bool ctr = s.starts_with("ctr");
        if (ctr) s.remove_prefix(3);
        const std::optional<int> b = ctr ? field() : std::nullopt, c = b ? field() : std::nullopt;
        if (!c || !s.empty() || *b < 1 || *b > 12 || *c < 0 || *c > 63) {
            LOG(ERROR) << "invalid streams (ctr:b:c, 1 <= b <= 12): " << streams;
            return 1;
        }
        stream.sbits = *b;
        stream.cbit = *c;
        stream.buf.assign(static_cast<size_t>(kLanes) << stream.sbits, 0);
        stream.idx = stream.buf.size();
    }
    if (arg.size() < 4) usage();
    if (!battery.empty() && battery != "small" && battery != "crush" && battery != "big") usage();
    if (!battery.empty() && arg.size() > 4) {
        LOG(ERROR) << "test numbers are only for the selected tests of BigCrush";
        return 1;
    }
    const int narg = static_cast<int>(arg.size());
    const int m = number::parse<int>(arg[1]);
    stream.gen = std::make_unique<verify::Generator>(arx::parse(verify::structure_text(arg[0])), m);
    const auto s0 = number::parse<uint32_t>(arg[2]);
    stream.swp = number::parse<int>(arg[3]);
    stream.key = keymod::seed_key(s0);
    keymod::from_env(stream.key);
    std::array<int, 200> rep{};
    if (narg > 4) {
        for (int i = 4; i < narg; ++i) {
            const int t = number::parse<int>(arg[i]);
            if (t < 1 || t > 106) {
                LOG(ERROR) << "test numbers must be in [1, 106]";
                return 1;
            }
            rep[t] = 1;
        }
    } else {
        for (const int t : kDefaultTests) rep[t] = 1;
    }
    std::string name =
        "M=" + std::to_string(m) + " seed0=" + std::to_string(s0) + (stream.swp ? " swap32" : "") +
        (stream.sbits ? " streams=ctr:" + std::to_string(stream.sbits) + ":" + std::to_string(stream.cbit) : "");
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
