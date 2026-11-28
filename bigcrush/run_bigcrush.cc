#include <charconv>
#include <iostream>
#include <optional>
#include <string_view>

extern "C" {
#include <bbattery.h>
#include <unif01.h>
//#include <sknuth.h>
}

#include "melty2.hpp"
#include "melty2_bulkgen_swap32ctr.h"

namespace {

void show_help() {
    std::cerr << "usage: bigcrush [--swap32-ctr] seeds...\n"
                 "    seeds consists of 4 unsigned 32bit integers, with default value 0\n"
                 "    --swap32-ctr: the other counter order, with the lower and upper 32bit of the counter swapped\n";
}

std::optional<uint32_t> parse_seed(std::string_view arg) {
    uint32_t v;
    auto [ptr, ec] = ([&]() {
        if (arg.starts_with("0x")) {
            return std::from_chars(arg.data() + 2, arg.data() + arg.size(), v, 16);
        }
        if (arg.starts_with("0o")) {
            return std::from_chars(arg.data() + 2, arg.data() + arg.size(), v, 8);
        }
        if (arg.starts_with("0b")) {
            return std::from_chars(arg.data() + 2, arg.data() + arg.size(), v, 2);
        }
        if (arg.starts_with("0d")) {
            return std::from_chars(arg.data() + 2, arg.data() + arg.size(), v, 10);
        }
        return std::from_chars(arg.data(), arg.data() + arg.size(), v, 10);
    })();
    if (ec != std::errc{} || ptr != arg.data() + arg.size()) {
        return std::nullopt;
    }
    return v;
}

}  // namespace

int main(int argc, const char **argv) {
    static std::array<uint32_t, 4> seed{};
    bool swap32_ctr = false;

    int argi = 1;
    int num_seed = 0;
    while (argi < argc) {
        std::string_view arg{argv[argi++]};
        if (arg == "--swap32-ctr") {
            swap32_ctr = true;
            continue;
        }
        if (num_seed < 4) {
            if (std::optional<uint32_t> v = parse_seed(arg)) {
                seed[num_seed++] = *v;
                continue;
            }
        }
        show_help();
        return 1;
    }

    static melty2::generator gen(seed);
    auto next = []() -> unsigned int {
        return gen();
    };

    /* the numbers for the counters 0, 1, 2, ... with the halves of the counter swapped */
    static melty2_key key;
    melty2_init(&key, seed[0], seed[1], seed[2], seed[3]);
    auto next_swap32_ctr = []() -> unsigned int {
        static uint32_t buf[MELTY2_RAWBLKLEN];
        static uint64_t ctr = 0;
        static size_t idx = MELTY2_RAWBLKLEN;
        if (idx == MELTY2_RAWBLKLEN) {
            melty2_gen_swap32ctr(&key, ctr, MELTY2_RAWBLKLEN, buf);
            ctr += MELTY2_RAWBLKLEN;
            idx = 0;
        }
        return buf[idx++];
    };

    char name[] = "melty2";
    char name_swap32_ctr[] = "melty2 swap32ctr";
    unif01_Gen *ugen = swap32_ctr ? unif01_CreateExternGenBits(name_swap32_ctr, next_swap32_ctr)
                                  : unif01_CreateExternGenBits(name, next);
    bbattery_BigCrush(ugen);
    unif01_DeleteExternGenBits(ugen);

    return 0;
}
