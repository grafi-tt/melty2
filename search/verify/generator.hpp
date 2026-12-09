// SPDX-License-Identifier: Apache-2.0
// The output stream of a structure for the tools of verify/: the first M ops of the structure, given at run time,
// compiled by the C++ compiler into a shared object and loaded (see Generator).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "arx.hpp"

namespace melty2::search::verify {

// The text form of a structure given as an argument: the ops themselves (e.g. "R1 0 5;A2 1;..."), a name kXxx of
// arx.hpp (e.g. kMelty2), or @FILE, the ops in FILE (separated by ";" or lines, "#" starting a comment).
std::string structure_text(std::string_view arg);

// The combination of the outputs of two keys a and b at the same counters, as one stream (see Generator::fill_pair):
//   kXor: a(c) ^ b(c); kInterleave: a(c), b(c) in turn; kSub: a(c) - b(c)
// e.g. of keys sharing some words, as related keys arise when seeds share parts.
enum class Combine { kXor, kInterleave, kSub };

// the combination named xor, interleave or sub; throws std::invalid_argument for another name
Combine parse_combine(std::string_view name);

// The first m ops of a structure as a counter-based generator: the output at the counter c is that of arx::eval for
// the key, with the halves of c swapped if swp. The ops are written as straight-line C++ code over kLanes counters
// (which the compiler vectorizes), compiled by the C++ compiler of the build into a shared object, and loaded. The
// shared objects are cached by the hash of their source and the compiler command, so a structure is compiled once
// (in a tenth of a second or so). The environment variables MELTY2_VERIFY_CXX, MELTY2_VERIFY_CXXFLAGS and
// MELTY2_VERIFY_CACHE replace the compiler, its flags and the directory of the cache (by default those of the build).
// The outputs are checked against arx::eval when loaded. Throws std::invalid_argument for m out of [1, ops], and
// std::runtime_error if the compilation or the loading fails.
class Generator {
public:
    static constexpr int kLanes = 64;

    Generator(const arx::Arx& a, int m);
    ~Generator();
    Generator(const Generator&) = delete;
    Generator& operator=(const Generator&) = delete;

    // the outputs of the n counters from c0 to out (n a multiple of kLanes)
    void fill(const arx::Key& k, uint64_t c0, int swp, uint32_t* out, size_t n) const {
        fill_(k.data(), c0, swp, out, n);
    }

    // the n outputs from the position p0 of the stream combining the keys a and b by c to out: the position p is the
    // counter p, except for kInterleave, where it is a(p / 2) if p is even, else b(p / 2) (n a multiple of 2 kLanes,
    // and p0 even)
    void fill_pair(const arx::Key& a, const arx::Key& b, Combine c, uint64_t p0, int swp, uint32_t* out,
                   size_t n) const;

private:
    using Fill = void (*)(const uint32_t*, uint64_t, int, uint32_t*, size_t);
    void* handle_ = nullptr;
    Fill fill_ = nullptr;
};

}  // namespace melty2::search::verify
