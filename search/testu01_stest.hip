// SPDX-License-Identifier: Apache-2.0
//
// testu01_stest [flags] "structure" M : the tests of BigCrush, implemented on GPU (LinearComp and
// LempelZiv on the host), for the outputs of the first M ops of the structure.
//   --seed N         the key is that of melty2_init(N, 0, 0, 0) (default 1), modified by MELTY2_KEYMOD
//   --swap           swap the halves of the counter (the other counter order)
//   --tests LIST     comma-separated tests: poker, coupon, gap, maxoft, collision, birthday, closepairs,
//                    permutation, run, serial, collpermut, weight, savir2, gcd, hamweight, hamcorr,
//                    hamindep, bitrun, longhead, autocor, samplecorr, sampleprod, samplemean, walk,
//                    periods, sumcoll, fourier, linearcomp, matrixrank, appearance, lempelziv (default
//                    all)
//   --scale X        multiply the sample sizes n of BigCrush by X (default 1)
//   --keylist F      run the tests for every key modification spec of the file F (one per line, "-" for
//                    none; instead of MELTY2_KEYMOD) in one process; a spec "keymod@streams" takes the
//                    streams (as --streams) for it, and a spec "...#seed" the key of that seed (as --seed)
//   --offset X       start the counters of the tests at X instead of 0 (e.g. those of the later tests
//                    of BigCrush, which TestU01 runs on a single stream from 0)
//   --streams S      test the interleaved outputs of 2^b streams instead of a single stream: "ctr:b:c"
//                    for the streams of the counters index + (s << c), as with a stream number in the
//                    high bits of the counter; "key:b:w" for the streams of the keys with the word w
//                    xored with s (related keys). The output i is that of the stream i mod 2^b.
//
// After the tests of a key, a line "summary <TAB> M=.. <TAB> seed=.. <TAB> swap=.. <TAB> keymod=.. <TAB>
// min_p=.. <TAB> max_p=.. <TAB> flagged=.. <TAB> streams=.." gives the smallest and the largest p-values and the number
// of them outside [0.001, 0.999].
//   --memory MB      the device memory of the large tests in MiB (default 2048): beyond it, they make their
//                    points again by parts (the results are the same)
//   --log_sum        (the score modes) the score is the sum of log(1 + z) of the largest z-scores of every key,
//                    step count and counter order (logsum=), a test failing completely counting as z = 1e6
//                    (instead of stopping the structure with z = inf), and the limit stops the tests once the
//                    sum is above it: for comparing structures failing badly
//   --fast           faster computations whose results may differ from those of TestU01 in rounding (the
//                    Anderson-Darling statistics of SampleProd and SampleMean summed on GPU)
//   --pidfile F      write the process ID to the file F (see common/pidfile.hpp)
//
// testu01_stest --score=M[,M...] [--seed --tests --scale --keylist --streams --offset --deadline ...]
// : the score mode for searches. For every structure of stdin (one per line), the tests
// run quietly for the outputs of its first M ops (or of each M of the list, e.g. 15,16), for every key
// (as --keylist, or MELTY2_KEYMOD) in both counter orders, and a line "score <TAB> max_z=.. <TAB> min_p=..
// <TAB> flagged=.. <TAB> valid=.. <TAB> propagated=.. <TAB> repeated=.. <TAB> stopped=.. <TAB> logsum=.. <TAB>
// structure" gives the largest z-score of the statistics (the excess of a chi-square statistic over its degrees of
// freedom in standard deviations, or of a number of collisions over its mean; not for ClosePairs), the smallest
// p-value, the number of flagged ones, and arx::valid, arx::keys_propagated_by(deadline) (default 12) and arx::repeated
// of the whole structure. A line "structure <TAB> limit" stops the tests at a z-score above the limit (stopped=1; the
// z-score is then that of the tests so far, for Collision and Birthday that of their replications so far).
//
// testu01_stest --plan=plan [--seed --streams --deadline ...] : the score mode of several stages, in one
// process: every line "M[,M...] tests scale keylist [offset]" of the file plan is a stage (as --score=M --tests=tests
// --scale=scale --keylist=keylist --offset=offset), and the stages run in their order for every structure; the line
// "score ..." is that of all of them (the limit stopping the later ones). Lines from "#" are comments.
// With --verbose, the score modes also print a line "key <TAB> M=.. <TAB> swap=.. <TAB> key=keymod@streams#seed
// <TAB> tests=.. <TAB> scale=.. <TAB> max_z=.. <TAB> min_p=.. <TAB> flagged=.." for every key, step count
// and counter order, before the line "score ...".
//
//
// The tests are those of the library testu01_gpu (third_party/testu01_gpu, see its README.md), on the outputs of
// the first M ops of the structure as a counter-based generator: the position of the sequence is the
// counter (or that of the interleaved streams, see --streams).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "arx.hpp"
#include "common/flags.hpp"
#include "common/gpu_runtime.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"
#include "common/pidfile.hpp"
#include "common/signal.hpp"
#include "keymod.hpp"
#include "testu01_gpu.hpp"

ABSL_FLAG(uint32_t, seed, 1, "the key is that of melty2_init(N, 0, 0, 0), modified by MELTY2_KEYMOD");
ABSL_FLAG(bool, swap, false, "swap the halves of the counter (the other counter order)");
ABSL_FLAG(std::string, tests, "", "comma-separated tests (default all)");
ABSL_FLAG(double, scale, 1, "multiply the sample sizes n of BigCrush by X");
ABSL_FLAG(std::string, keylist, "",
          "run the tests for every key modification spec of the file (instead of MELTY2_KEYMOD)");
ABSL_FLAG(uint64_t, offset, 0, "start the counters of the tests at X instead of 0");
ABSL_FLAG(std::string, streams, "-",
          "test the interleaved outputs of 2^b streams: ctr:b:c or key:b:w (default -, a single stream)");
ABSL_FLAG(uint64_t, memory, 2048, "the device memory of the large tests in MiB");
ABSL_FLAG(bool, log_sum, false, "(the score modes) the score is the sum of log(1 + z) of the largest z-scores");
ABSL_FLAG(bool, fast, false, "faster computations whose results may differ from those of TestU01 in rounding");
ABSL_FLAG(std::string, pidfile, "", "write the process ID to this file (see common/pidfile.hpp)");
ABSL_FLAG(std::string, score, "", "the score mode for the steps M[,M...]");
ABSL_FLAG(std::string, plan, "", "the score mode of the stages of the file");
ABSL_FLAG(int, deadline, 12, "(the score modes) the deadline of arx::keys_propagated_by");
ABSL_FLAG(bool, verbose, false, "(the score modes) a line per key, step count and counter order");

namespace melty2::search {

namespace {

using testu01_gpu::Summary;

// The key and the counter order, and the streams interleaved: the output at the position p of the
// sequence is that of the stream s = p mod 2^sbits at its index p >> sbits. With cbit >= 0, the
// stream s takes the counters index + (s << cbit) (streams of counters differing in the high bits);
// with kword >= 0, the stream s takes the key with the word kword xored with s (related keys). With
// sbits = 0, the sequence is the single stream of the key.
struct Gen {
    uint32_t k[6];
    int swp;
    int sbits = 0, cbit = -1, kword = -1;
    // the state of the generator source at the position 0 (see generator_source)
    testu01_gpu::State state() const {
        testu01_gpu::State s{};
        std::copy(k, k + 6, s.w);
        s.w[6] = static_cast<uint64_t>(swp);
        s.w[7] = static_cast<uint64_t>(sbits);
        s.w[8] = static_cast<uint64_t>(cbit);
        s.w[9] = static_cast<uint64_t>(kword);
        return s;  // (and the position w[10] = 0)
    }
};

// The structure as a generator for testu01_gpu: the ops as straight-line code on the words v[w][l] of the
// lanes l (which is several times faster than interpreting the ops on GPU), the output being the word
// written by the last op; the counter and the key as in melty2, and the streams of Gen. The state is that of
// Gen.state() with the position (w[10]), which a jump adds to.
std::string generator_source(const arx::Arx& a) {
    std::string ops;
    for (const arx::Op& o : a) {
        const std::string d = "v[" + std::to_string(o.d) + "][l]", s = "v[" + std::to_string(o.s) + "][l]";
        std::string e;
        switch (o.t) {
            case arx::kAdd:
                e = d + " += " + s + ";";
                break;
            case arx::kXor:
                e = d + " ^= " + s + ";";
                break;
            case arx::kSub:
                e = d + " -= " + s + ";";
                break;
            default:
                e = o.r ? d + " = rotl_u(" + d + " ^ " + s + ", " + std::to_string(o.r) + ");" : d + " ^= " + s + ";";
                break;
        }
        ops += "#pragma unroll\n    for (int l = 0; l < kLanes; ++l) " + e + "\n";
    }
    return R"(
__device__ inline uint32_t rotl_u(uint32_t x, int r) { return x << r | x >> (32 - r); }

__device__ inline void testu01_gpu_jump(testu01_gpu::State &g, uint64_t n) { g.w[10] += n; }

__device__ inline void testu01_gpu_next(testu01_gpu::State &g, uint32_t (&out)[testu01_gpu::kLanes]) {
    constexpr int kLanes = testu01_gpu::kLanes;
    const uint64_t p0 = g.w[10];
    g.w[10] = p0 + kLanes;
    const int swp = static_cast<int>(g.w[6]), sbits = static_cast<int>(g.w[7]), cbit = static_cast<int>(g.w[8]), kword = static_cast<int>(g.w[9]);
    uint32_t v[6][kLanes];
#pragma unroll
    for (int l = 0; l < kLanes; ++l) {
        const uint64_t p = p0 + l, s = p & ((UINT64_C(1) << sbits) - 1);
        uint64_t c = p >> sbits;
        if (cbit >= 0) c += s << cbit;
        if (swp) c = c << 32 | c >> 32;
        const uint32_t lo = static_cast<uint32_t>(c), hi = static_cast<uint32_t>(c >> 32);
        uint32_t k[6];
        for (int i = 0; i < 6; ++i) k[i] = static_cast<uint32_t>(g.w[i]);
        if (kword >= 0) k[kword] ^= static_cast<uint32_t>(s);
        v[0][l] = k[0] ^ lo; v[1][l] = k[1] + hi; v[2][l] = k[2] ^ hi; v[3][l] = k[3] + lo;
        v[4][l] = k[4]; v[5][l] = k[5];
    }
)" + ops + "#pragma unroll\n    for (int l = 0; l < kLanes; ++l) out[l] = v[" +
           std::to_string(a.back().d) + "][l];\n}\n";
}

// the kernels of the tests for the structure
std::unique_ptr<testu01_gpu::Generator> compile(const arx::Arx& a) {
    return std::make_unique<testu01_gpu::Generator>(generator_source(a), "structure");
}

struct Options {
    testu01_gpu::Options t;  // the tests, scale, first counter and limit
    bool quiet = false;      // no line per test (the score mode)
    bool logsum = false;     // the score mode limits the sum of log(1 + z) over the keys (--log_sum)
};

constexpr double kFailZ = 1e6;  // the z-score of a test failing completely, for the sum of log(1 + z)

double seconds_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

// run the tests of o for the key of g, printing a line per statistic unless quiet
Summary run_tests(const Options& o, testu01_gpu::Battery& battery, const testu01_gpu::Generator& gen, const Gen& g) {
    testu01_gpu::Options t = o.t;
    if (!o.quiet) t.report = [](const testu01_gpu::Result& r) { std::cout << testu01_gpu::format(r) << std::endl; };
    return battery.run(gen, g.state(), t);
}

// the streams of g by the spec "ctr:b:c" or "key:b:w" (see --streams), or a single stream for "-"
void set_streams(Gen& g, const std::string& streams) {
    g.sbits = 0;
    g.cbit = g.kword = -1;
    if (streams == "-") return;
    std::string_view s = streams;
    const std::string_view kind = s.substr(0, 3);
    s.remove_prefix(kind.size());
    // ":n"
    const auto field = [&s]() -> std::optional<int> {
        if (!s.starts_with(':')) return std::nullopt;
        s.remove_prefix(1);
        return number::take<int>(s);
    };
    const std::optional<int> b = field(), x = b ? field() : std::nullopt;
    if (!x || !s.empty() || *b < 1 || *b > 16 ||
        !((kind == "ctr" && *x >= 0 && *x < 64) || (kind == "key" && *x >= 0 && *x < 6)))
        throw std::invalid_argument("invalid streams (ctr:b:c or key:b:w): " + streams);
    g.sbits = *b;
    if (kind == "ctr")
        g.cbit = *x;
    else
        g.kword = *x;
}

// a key of the tests: a key spec "keymod[@streams][#seed]" (see --keylist)
struct KeyRun {
    std::string keymod, streams;
    Gen g;  // the key and the streams (the counter order is set later)
    uint32_t seed;
};

// the key specs of the list (one per line; "-" for none), or without a list that of MELTY2_KEYMOD
std::vector<std::string> read_specs(const std::string& list) {
    std::vector<std::string> specs;
    if (!list.empty()) {
        std::ifstream f(list);
        if (!f) throw std::runtime_error(list + ": cannot open");
        std::string line;
        while (std::getline(f, line)) {
            line.erase(std::find_if(line.begin(), line.end(), [](char c) { return c == '\r' || c == '\n'; }),
                       line.end());
            if (line.empty() || line[0] == '#') continue;
            if (line.find_first_of(" \t") != std::string::npos)
                throw std::invalid_argument(list + ": a line holds one key spec, without spaces: " + line);
            specs.push_back(line);
        }
    } else {
        const char* km = std::getenv("MELTY2_KEYMOD");
        specs.push_back(km && *km ? km : "-");
    }
    return specs;
}

// the keys of the specs: a spec "keymod@streams" takes its own streams instead of those of --streams, and a
// spec "...#seed" the key of that seed instead of that of --seed
std::vector<KeyRun> make_keys(const std::vector<std::string>& specs, uint32_t seed, const std::string& streams,
                              const Gen& g) {
    std::vector<KeyRun> keys;
    for (const std::string& spec : specs) {
        const size_t hash = spec.find('#');
        const std::string ks = spec.substr(0, hash);
        const size_t at = ks.find('@');
        KeyRun k{ks.substr(0, at), at == std::string::npos ? streams : ks.substr(at + 1), g,
                 hash == std::string::npos ? seed : number::parse<uint32_t>(std::string_view(spec).substr(hash + 1))};
        arx::Key key = keymod::seed_key(k.seed);
        if (k.keymod != "-") keymod::apply(key, k.keymod);
        std::copy(key.begin(), key.end(), k.g.k);
        set_streams(k.g, k.streams);
        keys.push_back(k);
    }
    return keys;
}

// a stage of the score mode: its step counts, tests, scale, offset and keys
struct Stage {
    std::vector<int> ms;
    Options o;
    std::vector<KeyRun> keys;
};

// the step counts "M[,M...]"
std::vector<int> parse_ms(std::string_view arg) {
    std::vector<int> ms;
    for (std::string_view q = arg; !q.empty();) {
        const std::optional<int> m = number::take<int>(q);
        if (!m || *m <= 0 || (!q.empty() && !q.starts_with(',')) || q == ",")
            throw std::invalid_argument("invalid steps: " + std::string(arg));
        ms.push_back(*m);
        if (!q.empty()) q.remove_prefix(1);
    }
    return ms;
}

int run_main(int argc, char** argv) {
    const std::vector<std::string_view> arg = parse_flags(
        argc, argv,
        "testu01_stest [flags] structure M: the tests of BigCrush on GPU for the first M ops of the structure\n"
        "       testu01_stest --score=M[,M...] [flags] < structures: the score mode for searches\n"
        "       testu01_stest --plan=plan [flags] < structures: the score mode of the stages of the plan");
    Options o;
    const uint32_t seed = absl::GetFlag(FLAGS_seed);
    const int swp = absl::GetFlag(FLAGS_swap) ? 1 : 0, deadline = absl::GetFlag(FLAGS_deadline);
    const bool verbose = absl::GetFlag(FLAGS_verbose);
    if (const std::string t = absl::GetFlag(FLAGS_tests); !t.empty()) o.t.tests = t;
    o.t.scale = absl::GetFlag(FLAGS_scale);
    o.t.first = absl::GetFlag(FLAGS_offset);
    o.t.memory = static_cast<size_t>(absl::GetFlag(FLAGS_memory)) << 20;
    o.t.fast = absl::GetFlag(FLAGS_fast);
    o.logsum = absl::GetFlag(FLAGS_log_sum);
    const std::string streams = absl::GetFlag(FLAGS_streams), score_flag = absl::GetFlag(FLAGS_score);
    const std::vector<int> score_ms = score_flag.empty() ? std::vector<int>{} : parse_ms(score_flag);
    // (empty: none)
    const std::string pidfile = absl::GetFlag(FLAGS_pidfile), list = absl::GetFlag(FLAGS_keylist),
                      plan = absl::GetFlag(FLAGS_plan);
    const bool score = !score_ms.empty() || !plan.empty();
    if (arg.size() != (score ? 0u : 2u) || (!score_ms.empty() && !plan.empty())) usage();
    if (!pidfile.empty()) pidfile::write(pidfile);
    // wait for the device by blocking the thread, instead of spinning on a CPU core
    CHECK_GPU(gpuSetDeviceFlags(gpuDeviceScheduleBlockingSync));
    Gen g;
    g.swp = swp;

    // the stages of the score mode: those of the plan, or one of the options
    std::vector<Stage> stages;
    if (!plan.empty()) {
        std::ifstream f(plan);
        if (!f) throw std::runtime_error(plan + ": cannot open");
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream in(line);
            std::string ms, tests, scale, keylist, offset = "0";
            if (!(in >> ms) || ms[0] == '#') continue;
            if (!(in >> tests >> scale >> keylist))
                throw std::invalid_argument(plan + ": M[,M...] tests scale keylist [offset]: " + line);
            in >> offset;
            Stage st{parse_ms(ms), o, make_keys(read_specs(keylist), seed, streams, g)};
            st.o.t.tests = tests;
            st.o.t.scale = number::parse<double>(scale);
            st.o.t.first = number::parse<uint64_t>(offset);
            stages.push_back(st);
        }
    } else {
        stages.push_back(Stage{score_ms, o, make_keys(read_specs(list), seed, streams, g)});
    }
    // the kernels and the device memory of the tests are kept across the keys (and the stages and
    // structures of the score mode)
    testu01_gpu::Battery battery;
    if (score) {
        std::string line;
        while (std::getline(std::cin, line)) {
            if (line.empty() || line[0] == '#') continue;
            const size_t tab = line.find('\t');
            const double limit =
                tab == std::string::npos ? HUGE_VAL : number::parse<double>(std::string_view(line).substr(tab + 1));
            const arx::Arx full = arx::parse(line.substr(0, tab));
            Summary s;
            double lsum = 0;  // the sum of log(1 + z) over the keys, step counts and counter orders
            const bool lm = o.logsum;
            const auto over = [&] { return lm ? lsum > limit : s.max_z > limit; };
            std::map<int, std::unique_ptr<testu01_gpu::Generator>> kns;  // the kernels of each step count
            try {
                for (Stage& st : stages) {
                    st.o.quiet = true;
                    st.o.t.limit = limit;
                    for (const int m : st.ms) {
                        if (over()) break;
                        if (m > static_cast<int>(full.size())) throw std::invalid_argument("M must satisfy M <= (ops)");
                        if (!kns.count(m)) {
                            arx::Arx a = full;
                            a.resize(m);
                            kns[m] = compile(a);
                        }
                        for (int w = 0; w < 2; ++w)
                            for (KeyRun k : st.keys) {
                                if (over()) break;
                                signals::throw_if_stopped();
                                k.g.swp = w;
                                // with --log_sum, a key stops once its z-score alone takes the sum over the limit, and
                                // a test failing completely counts as kFailZ
                                if (lm) st.o.t.limit = std::expm1(std::min(limit - lsum, 700.0));
                                Summary ks;
                                try {
                                    ks = run_tests(st.o, battery, *kns[m], k.g);
                                } catch (const testu01_gpu::TestFailure&) {
                                    if (!lm) throw;
                                    ks.add(0, kFailZ);
                                }
                                s.add(ks);
                                lsum += std::log1p(std::min(std::max(ks.max_z, 0.0), kFailZ));
                                if (verbose)
                                    std::cout << std::format(
                                        "key\tM={}\tswap={}\tkey={}@{}#{}\ttests={}\tscale={:g}\tmax_z={:.3f}\tmin_p={:"
                                        ".3g}\tflagged={}\n",
                                        m, w, k.keymod, k.streams, k.seed, st.o.t.tests, st.o.t.scale, ks.max_z,
                                        ks.min_p, ks.flagged);
                            }
                    }
                }
            } catch (const testu01_gpu::TestFailure&) {  // a test failing completely, e.g. running out of its counters
                s.add(0, HUGE_VAL);
            }
            std::cout << std::format(
                             "score\tmax_z={:.3f}\tmin_p={:.3g}\tflagged={}\tvalid={:d}\tpropagated={:d}\trepeated={:d}"
                             "\tstopped={:d}\tlogsum={:.4f}\t{}",
                             s.max_z, s.min_p, s.flagged, arx::valid(full), arx::keys_propagated_by(full, deadline),
                             arx::repeated(full), over(), lsum, arx::to_string(full))
                      << std::endl;
        }
        return 0;
    }
    arx::Arx a = arx::parse(arg[0]);
    const int M = number::parse<int>(arg[1]);
    if (M < 1 || M > static_cast<int>(a.size())) throw std::invalid_argument("M must satisfy 1 <= M <= (ops)");
    a.resize(M);
    const auto t0 = std::chrono::steady_clock::now();
    const auto kn = compile(a);
    LOG(INFO) << std::format("compiled the kernels in {:.1f}s", seconds_since(t0));
    for (const KeyRun& k : stages[0].keys) {
        signals::throw_if_stopped();
        std::cout << std::format("# M={} seed={}{} keymod={} scale={:g} streams={}\n", M, k.seed, swp ? " swap" : "",
                                 k.keymod, o.t.scale, k.streams);
        const Summary s = run_tests(o, battery, *kn, k.g);
        std::cout
            << std::format(
                   "summary\tM={}\tseed={}\tswap={}\tkeymod={}\tmin_p={:.3g}\tmax_p={:.6g}\tflagged={}\tstreams={}", M,
                   k.seed, swp, k.keymod, s.min_p, s.max_p, s.flagged, k.streams)
            << std::endl;
    }
    return 0;
}

}  // namespace

}  // namespace melty2::search

int main(int argc, char** argv) {
    using namespace melty2::search;
    init_logging();
    signals::watch({SIGINT, SIGTERM});
    try {
        return run_main(argc, argv);
    } catch (const signals::Interrupted&) {
        LOG(WARNING) << "interrupted";
        return signals::kInterrupted;
    } catch (const std::exception& e) {
        LOG(ERROR) << e.what();
        return 1;
    }
}
