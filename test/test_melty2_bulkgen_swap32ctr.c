#include "melty2_bulkgen_swap32ctr.h"

#include <inttypes.h>
#include <stdio.h>

static uint32_t expected(const melty2_key *key, uint64_t ctr) {
    uint32_t r;
    melty2_gen(key, ctr << 32 | ctr >> 32, 1, &r);
    return r;
}

static uint32_t out[1000];

static int test_gen(const melty2_key *key, uint64_t ctr, size_t len) {
    melty2_gen_swap32ctr(key, ctr, len, out);
    for (size_t k = 0; k < len; ++k) {
        if (out[k] != expected(key, ctr + k)) {
            printf("gen_swap32ctr ctr=0x%016" PRIx64 " len=%zu: [%zu] 0x%08" PRIx32 ", expected 0x%08" PRIx32 "\n",
                   ctr, len, k, out[k], expected(key, ctr + k));
            return 1;
        }
    }
    return 0;
}

static int test_rawblkgen(const melty2_key *key, uint32_t ctr_lo, uint32_t ctr_hi) {
    melty2_rawblkgen_swap32ctr(key, ctr_lo, ctr_hi, out);
    for (uint32_t k = 0; k < MELTY2_RAWBLKLEN; ++k) {
        const uint64_t ctr = (uint64_t)ctr_hi << 32 | (ctr_lo + k);
        if (out[k] != expected(key, ctr)) {
            printf("rawblkgen_swap32ctr ctr_lo=0x%08" PRIx32 " ctr_hi=0x%08" PRIx32 ": [%" PRIu32 "] 0x%08" PRIx32
                   ", expected 0x%08" PRIx32 "\n", ctr_lo, ctr_hi, k, out[k], expected(key, ctr));
            return 1;
        }
    }
    return 0;
}

int main(void) {
    static const uint64_t ctrs[] = {0, 1, 31, 33, 0xffffffe0u, 0xfffffff7u, 0x123456789abcdefull, 0xffffffffffffffe5ull};
    static const size_t lens[] = {0, 1, 7, 32, 100, 1000};
    int n_err = 0;
    for (uint32_t s = 0; s < 3; ++s) {
        melty2_key key;
        melty2_init(&key, s, s * 7, 0, s ? 0xdeadbeef : 0);
        for (size_t i = 0; i < sizeof(ctrs) / sizeof(ctrs[0]); ++i) {
            for (size_t j = 0; j < sizeof(lens) / sizeof(lens[0]); ++j) {
                n_err += test_gen(&key, ctrs[i], lens[j]);
            }
            n_err += test_rawblkgen(&key, (uint32_t)ctrs[i] & ~(uint32_t)(MELTY2_RAWBLKLEN - 1), (uint32_t)(ctrs[i] >> 32));
        }
    }
    if (n_err) {
        printf("%d errors\n", n_err);
        return 1;
    }
    return 0;
}
