/* SPDX-License-Identifier: Apache-2.0 */

/* The function next() for the Hamming-weight dependency test of Blackman and Vigna, reading 32bit words from stdin
 * (in the byte order of the host, as verify/run.sh gen writes them: little-endian on x86-64 and AArch64).
 * This next() lets the test take the outputs of any random number generator via a pipe.
 *
 * The test program hwd.c itself is distributed under the GPL
 * (https://raw.githubusercontent.com/vigna/hwd-repr/c4c188d4efd2aa5c23d53182d5b750b1e8345952/hwd.c) and
 * isn't included here: cmake -DMELTY2_VERIFY_HWD=ON downloads it and builds build/hwd32 with this file.
 */

#define HWD_BUFW (1u << 16)
static uint32_t hwd_buf[HWD_BUFW];
static size_t hwd_n = 0, hwd_i = 0;
static uint32_t next(void) {
    if (hwd_i == hwd_n) {
        hwd_n = fread(hwd_buf, 4, HWD_BUFW, stdin);
        hwd_i = 0;
        if (hwd_n == 0) {
            fprintf(stderr, "input ended\n");
            exit(1);
        }
    }
    return hwd_buf[hwd_i++];
}
