// SPDX-License-Identifier: Apache-2.0
// The output stream of hwd32 (see prngs_hwd.c and CMakeLists.txt): the first M ops of a structure (see
// ../generator.hpp), taken from the environment variables
//   MELTY2_HWD_STRUCTURE  the structure: the ops, a name kXxx of arx.hpp, or @FILE (default kMelty2)
//   MELTY2_HWD_M          M, from 1 to the ops of the structure (default: all of them)
//   MELTY2_HWD_SEED       the key of melty2_init(seed, 0, 0, 0) (default 0), modified by MELTY2_KEYMOD (see keymod.hpp)
//   MELTY2_HWD_SWAP       1 to swap the halves of the counter (default 0)
// as the stream of gen (../gen.cc) of the same structure, M, seed and swap. They are read from the environment, as
// hwd.c takes its own arguments.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <format>
#include <memory>
#include <string>

#include "keymod.hpp"
#include "common/number.hpp"
#include "verify/generator.hpp"

namespace melty2::search {

namespace {

template <typename T>
T env_number(const char *name, T def) {
    const char *const s = std::getenv(name);
    return s && *s ? number::parse<T>(s) : def;
}

struct Stream {
    std::unique_ptr<verify::Generator> gen;
    arx::Key key;
    int swp;
    uint64_t ctr = 0;
};

Stream make_stream() {
    const char *const st = std::getenv("MELTY2_HWD_STRUCTURE");
    const arx::Arx a = arx::parse(verify::structure_text(st && *st ? st : "kMelty2"));
    const int m = env_number<int>("MELTY2_HWD_M", static_cast<int>(a.size()));
    const uint32_t seed = env_number<uint32_t>("MELTY2_HWD_SEED", 0);
    const int swp = env_number<int>("MELTY2_HWD_SWAP", 0);
    if (swp != 0 && swp != 1) throw std::invalid_argument(std::format("MELTY2_HWD_SWAP {} not 0 or 1", swp));
    arx::Key key = keymod::seed_key(seed);
    keymod::from_env(key);
    auto gen = std::make_unique<verify::Generator>(a, m);
    const char *const km = std::getenv("MELTY2_KEYMOD");
    std::fprintf(stderr, "hwd32: the first %d ops of \"%s\", seed %u%s%s, swap %d\n", m, arx::to_string(a).c_str(), seed,
                 km && *km ? ", MELTY2_KEYMOD " : "", km && *km ? km : "", swp);
    return {std::move(gen), key, swp};
}

}  // namespace

}  // namespace melty2::search

// the next n words of the stream into out (n a multiple of 64), for next() of prngs_hwd.c
extern "C" void melty2_hwd_fill(uint32_t *out, size_t n) {
    using namespace melty2::search;
    static Stream s = [] {
        try {
            return make_stream();
        } catch (const std::exception &e) {
            std::fprintf(stderr, "hwd32: %s\n", e.what());
            std::exit(1);
        }
    }();
    s.gen->fill(s.key, s.ctr, s.swp, out, n);
    s.ctr += n;
}
