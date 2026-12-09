// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <bit>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>

namespace melty2::search::verify {
namespace {

/**
 * @brief Simple Blake3 checksum implementation.
 *
 * It doesn't support keyed hashing and checksum longer than 512 bits.
 * Correctness is checked against the official test vector.
 */
class Blake3 {
public:
    constexpr void update(std::string_view msg) {
        for (char c : msg) {
            if (bytes_ && !(bytes_ % UINT64_C(64))) {
                renew_block();
            }
            block_[bytes_++ % UINT64_C(64)] = static_cast<uint8_t>(c);
        }
    }

    constexpr std::array<uint32_t, 16> finalize() {
        uint64_t t = 0;
        uint32_t b = 0;
        uint32_t d = UINT32_C(1) | UINT32_C(1) << 1;
        if (bytes_) {
            t = (bytes_ - UINT64_C(1)) >> 10;
            b = (static_cast<uint32_t>(bytes_) - UINT32_C(1)) % UINT32_C(64) + UINT32_C(1);
            d &= ~uint32_t{(bytes_ - 1) % UINT64_C(1024) >= UINT64_C(64)};
            bytes_ = 0;
        }
        d |= uint32_t{!t} << 3;
        std::array<uint32_t, 16> m = load_m();
        std::array<uint32_t, 16> x = compress(t, b, d, m);
        chain_ = kIV;
        d = UINT32_C(1) << 2;
        while (t) {
            uint64_t lsb = t & -t;
            t &= ~lsb;
            d |= uint32_t{!t} << 3;
            int l = std::popcount(lsb - 1);
            for (int i = 0; i < 8; ++i) {
                m[i] = left_nodes_[l][i];
            }
            for (int i = 0; i < 8; ++i) {
                m[i + 8] = x[i];
            }
            x = compress(0, 64, d, m);
        }
        return x;
    }

private:
    constexpr void renew_block() {
        uint64_t t = (bytes_ - UINT64_C(1)) >> 10;
        uint32_t chunk_end = !(bytes_ % UINT64_C(1024));
        uint32_t d = uint32_t{bytes_ % UINT64_C(1024) == UINT64_C(64)} | chunk_end << 1;
        std::array<uint32_t, 16> m = load_m();
        std::array<uint32_t, 16> x = compress(t, 64, d, m);
        if (chunk_end) {
            chain_ = kIV;
            d = UINT32_C(1) << 2;
            int l = 0;
            while (t & UINT64_C(1) << l) {
                for (int i = 0; i < 8; ++i) {
                    m[i] = left_nodes_[l][i];
                }
                ++l;
                for (int i = 0; i < 8; ++i) {
                    m[i + 8] = x[i];
                }
                x = compress(0, 64, d, m);
            }
            for (int i = 0; i < 8; ++i) {
                left_nodes_[l][i] = x[i];
            }
        } else {
            for (int i = 0; i < 8; ++i) {
                chain_[i] = x[i];
            }
        }
    }

    constexpr std::array<uint32_t, 16> load_m() {
        std::array<uint32_t, 16> m{};
        for (int i = 0; i < 64; i += 4) {
            m[i / 4] = uint32_t{block_[i]} | uint32_t{block_[i + 1]} << 8 |  //
                       uint32_t{block_[i + 2]} << 16 | uint32_t{block_[i + 3]} << 24;
        }
        block_ = {};
        return m;
    }

    constexpr std::array<uint32_t, 16> compress(uint64_t t, uint32_t b, uint32_t d, std::array<uint32_t, 16>& m) {
        uint32_t t0 = static_cast<uint32_t>(t);
        uint32_t t1 = static_cast<uint32_t>(t >> 32);
        std::array<uint32_t, 16> x = {
            chain_[0], chain_[1], chain_[2], chain_[3], chain_[4], chain_[5], chain_[6], chain_[7],
            kIV[0],    kIV[1],    kIV[2],    kIV[3],    t0,        t1,        b,         d,
        };
        for (int r = 0; r < 7; ++r) {
            round(x, m);
        }
        for (int i = 0; i < 8; ++i) {
            x[i] ^= x[i + 8];
        }
        for (int i = 0; i < 8; ++i) {
            x[i + 8] ^= chain_[i];
        }
        return x;
    }

    static constexpr void round(std::array<uint32_t, 16>& x, std::array<uint32_t, 16>& m) {
        g(x, 0, 4, 8, 12, m[0], m[1]);
        g(x, 1, 5, 9, 13, m[2], m[3]);
        g(x, 2, 6, 10, 14, m[4], m[5]);
        g(x, 3, 7, 11, 15, m[6], m[7]);
        g(x, 0, 5, 10, 15, m[8], m[9]);
        g(x, 1, 6, 11, 12, m[10], m[11]);
        g(x, 2, 7, 8, 13, m[12], m[13]);
        g(x, 3, 4, 9, 14, m[14], m[15]);
        m = {m[2], m[6], m[3], m[10], m[7], m[0], m[4], m[13], m[1], m[11], m[12], m[5], m[9], m[14], m[15], m[8]};
    }

    static constexpr void g(std::array<uint32_t, 16>& x, int a, int b, int c, int d, uint32_t ma, uint32_t mb) {
        x[a] = x[a] + x[b] + ma;
        x[d] = std::rotr(x[d] ^ x[a], 16);
        x[c] = x[c] + x[d];
        x[b] = std::rotr(x[b] ^ x[c], 12);
        x[a] = x[a] + x[b] + mb;
        x[d] = std::rotr(x[d] ^ x[a], 8);
        x[c] = x[c] + x[d];
        x[b] = std::rotr(x[b] ^ x[c], 7);
    }

    static constexpr std::array<uint32_t, 8> kIV = {
        UINT32_C(0x6a09e667), UINT32_C(0xbb67ae85), UINT32_C(0x3c6ef372), UINT32_C(0xa54ff53a),  //
        UINT32_C(0x510e527f), UINT32_C(0x9b05688c), UINT32_C(0x1f83d9ab), UINT32_C(0x5be0cd19),  //
    };

    std::array<uint32_t, 8> chain_ = kIV;
    std::array<uint8_t, 64> block_{};
    uint64_t bytes_{};
    std::array<std::array<uint32_t, 8>, 54> left_nodes_{};
};

/**
 * @brief Returns 256 bits blake3 checksum (in hex format) of semicolon-separated strings.
 */
std::string b3sum256(std::initializer_list<std::string_view> ss) {
    Blake3 h;
    for (const std::string_view& s : ss) {
        h.update(s);
        h.update(";");
    }
    std::array<uint32_t, 16> out = h.finalize();
    std::array<char, 64> checksum{};
    char* p = checksum.data();
    for (int i = 0; i < 8; ++i) {
        uint32_t n = out[i];
        for (int j = 0; j < 4; ++j) {
            uint8_t b = static_cast<uint8_t>(n);
            n >>= 8;
            uint8_t b0 = b >> 4;
            uint8_t b1 = b % 16;
            *p++ = (b0 < 10 ? '0' : 'a' - static_cast<char>(10)) + b0;
            *p++ = (b1 < 10 ? '0' : 'a' - static_cast<char>(10)) + b1;
        }
    }
    return std::string{std::string_view{checksum.data(), checksum.size()}};
}

}  // namespace
}  // namespace melty2::search::verify
