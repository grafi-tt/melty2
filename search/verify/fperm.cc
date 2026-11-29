// SPDX-License-Identifier: Apache-2.0
// fperm seed swap N r t : permutation test of N t-tuples of consecutive outputs of the compiled-in
// structure (see run.sh), after dropping the top r bits (the statistic of sknuth_Permutation of
// TestU01). Prints chi2, and the z score and the upper-tail p-value by the Wilson-Hilferty
// approximation.
#include <array>
#include <cmath>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "keymod.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"

#include "kern.hpp"

namespace melty2::search {

namespace {

int run(int argc, char **argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "fperm seed swap N r t");
    if (arg.size() != 5) usage();
    const auto seed = number::parse<uint32_t>(arg[0]);
    const int swp = number::parse<int>(arg[1]);
    const long N = number::parse<long>(arg[2]);
    const int r = number::parse<int>(arg[3]), t = number::parse<int>(arg[4]);
    if (t < 2 || t > 8) {
        LOG(ERROR) << "t must be in [2, 8]";
        return 1;
    }
    arx::Key key = keymod::seed_key(seed);
    keymod::from_env(key);
    int fact = 1;
    for (int i = 2; i <= t; ++i) fact *= i;
    std::vector<uint64_t> cnt(fact);
    std::array<uint32_t, kLanes> buf;
    std::array<uint32_t, 8> u;
    int idx = kLanes;
    uint64_t ctr = 0;
    for (long n = 0; n < N; ++n) {
        for (int j = 0; j < t; ++j) {
            if (idx == kLanes) {
                block(key.data(), ctr, swp, buf.data());
                ctr += kLanes;
                idx = 0;
            }
            u[j] = buf[idx++] << r;
        }
        int code = 0;  // Lehmer code of the order
        for (int j = 0; j < t - 1; ++j) {
            int c = 0;
            for (int q = j + 1; q < t; ++q) c += u[q] < u[j];
            code = code * (t - j) + c;
        }
        cnt[code]++;
    }
    const double e = static_cast<double>(N) / fact;
    double chi = 0;
    for (const uint64_t c : cnt) {
        const double d = c - e;
        chi += d * d / e;
    }
    const double df = fact - 1;
    const double z = (std::cbrt(chi / df) - (1 - 2 / (9 * df))) / std::sqrt(2 / (9 * df));
    const double p = 0.5 * std::erfc(z / std::sqrt(2));
    std::cout << std::format("M={} seed={} swap={} N={} r={} t={} chi2={:.1f} z={:.2f} p={:.3g}\n", kKernM, seed, swp, N, r, t, chi, z, p);
    return 0;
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
