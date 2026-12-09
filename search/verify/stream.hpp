// SPDX-License-Identifier: Apache-2.0
// The output stream tested by the tools of verify/ (generate, bcsub, practrand and hwd32), given by their common
// flags:
//   --structure S  the structure: the ops, a name kXxx of arx.hpp, or @FILE (see structure_text; default kMelty2)
//   --m M          the first M ops of the structure (default: all of them)
//   --seed N       the key of melty2_init(N, 0, 0, 0) (default 0), modified by MELTY2_KEYMOD (see keymod.hpp)
//   --swap         the halves of the counter swapped (the upper 32bit incrementing first)
//   --pair C:MASK  the outputs of two keys combined by C (xor, interleave or sub; see Combine): the key above, and that
//                  of the seed N + 0x10000 sharing the words in MASK with it (bit i set: word i is shared)
//   --streams ctr:b:c  the interleaved outputs of 2^b streams (1 <= b <= 12), as testu01_stest --streams: the output
//                  at the position p is that of the stream s = p mod 2^b at its index p >> b, the position
//                  index + (s << c) of the stream above
// The tools take them by parse_flags of common/flags.hpp, and make the stream by Stream().
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "arx.hpp"
#include "verify/generator.hpp"

namespace melty2::search::verify {

class Stream {
public:
    // the stream of the flags, compiling the structure (see Generator); throws std::invalid_argument for invalid flags
    Stream();

    // the next n words of the stream to out
    void fill(uint32_t* out, size_t n);

    // the generator of TestU01 and the results name it by this: e.g. "M=19 seed0=1 swap32 streams=ctr:4:48"
    const std::string& name() const { return name_; }
    // a line describing the stream for the log: the structure, M, the seed, MELTY2_KEYMOD and the flags above
    const std::string& description() const { return description_; }

private:
    // the outputs of the n positions from p of the stream of a single or paired key (n a multiple of kBlock)
    void fill_positions(uint64_t p, uint32_t* out, size_t n) const;

    static constexpr size_t kBlock = 2 * Generator::kLanes;  // (for Generator::fill_pair)

    std::unique_ptr<Generator> gen_;
    arx::Key key_{}, key2_{};
    bool paired_ = false;
    Combine combine_{};
    int swp_ = 0;
    int sbits_ = 0, cbit_ = 0;  // the streams; sbits_ = 0 for a single stream
    uint64_t index_ = 0;        // the index of the next block (of kBlock positions) of every stream
    std::vector<uint32_t> buf_, tmp_;
    size_t buf_at_ = 0;  // the next word of buf_ (buf_.size(): none left)
    std::string name_, description_;
};

}  // namespace melty2::search::verify
