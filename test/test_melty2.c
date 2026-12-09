#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "melty2.h"

#include <inttypes.h>
#include <stdio.h>

#include "test_melty2_init.h"

int check_number32(char* title, uint32_t result, uint32_t expected) {
    if (result == expected) {
        return 0;
    } else {
        fprintf(stderr, "%s -- Result: 0x%08" PRIx32 ", Expected: 0x%08" PRIx32 "\n", title, result, expected);
        return 1;
    }
}

int test_init(const TestCase* test_case) {
    const uint32_t* seed = test_case->seed;
    char title[55];
    sprintf(title, "seed={0x%08" PRIx32 ",0x%08" PRIx32 ",0x%08" PRIx32 ",0x%08" PRIx32 "} i=0", seed[0], seed[1],
            seed[2], seed[3]);
    const uint32_t* expected = test_case->key;

    melty2_key key;
    melty2_init(&key, seed[0], seed[1], seed[2], seed[3]);
    uint32_t* result = key.v_;

    for (int i = 0; i < 6; ++i) {
        if (check_number32(title, result[i], expected[i])) {
            return 1;
        }
        title[sizeof(title) - 2]++;
    }
    return 0;
}

int test_init_u64(const TestCase* test_case) {
    const uint32_t* seed = test_case->seed;
    char title[64];
    sprintf(title, "init_u64 seed={0x%08" PRIx32 ",0x%08" PRIx32 ",0x%08" PRIx32 ",0x%08" PRIx32 "}", seed[0], seed[1],
            seed[2], seed[3]);

    melty2_key key;
    melty2_init_u64(&key, (uint64_t)seed[0] | (uint64_t)seed[1] << 32, (uint64_t)seed[2] | (uint64_t)seed[3] << 32);
    for (int i = 0; i < 6; ++i) {
        if (check_number32(title, key.v_[i], test_case->key[i])) {
            return 1;
        }
    }
    return 0;
}

int main(void) {
    int n_err = 0;

    melty2_key key;
    melty2_init(&key, 0, 0, 0, 0);
    uint32_t result8[8];
    melty2_gen(&key, 0, 8, result8);
    n_err += check_number32("ctr=0", result8[0], UINT32_C(0xd97ce047));
    n_err += check_number32("ctr=1", result8[1], UINT32_C(0x7b4ad437));
    n_err += check_number32("ctr=2", result8[2], UINT32_C(0x45c9b258));
    n_err += check_number32("ctr=3", result8[3], UINT32_C(0x3d7bc10f));
    n_err += check_number32("ctr=4", result8[4], UINT32_C(0x61829fb0));
    n_err += check_number32("ctr=5", result8[5], UINT32_C(0xb518a90e));
    n_err += check_number32("ctr=6", result8[6], UINT32_C(0x47479248));
    n_err += check_number32("ctr=7", result8[7], UINT32_C(0x95b9bcd5));

    for (size_t t = 0; t < sizeof(test_cases) / sizeof(TestCase); ++t) {
        n_err += test_init(&test_cases[t]);
        n_err += test_init_u64(&test_cases[t]);
    }

    return !!n_err;
}
