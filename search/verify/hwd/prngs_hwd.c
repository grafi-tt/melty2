/* SPDX-License-Identifier: Apache-2.0 */

/* The function next() for the Hamming-weight dependency test of Blackman and Vigna: the 32bit words of the stream of
 * hwd_gen.cc, made in this process 1 MiB at a time (the words are made as fast as gen makes them, without passing them
 * from another process).
 *
 * The test program hwd.c itself is distributed under the GPL
 * (https://raw.githubusercontent.com/vigna/hwd-repr/c4c188d4efd2aa5c23d53182d5b750b1e8345952/hwd.c) and
 * isn't included here: cmake -DMELTY2_VERIFY_HWD=ON downloads it and builds build/hwd32 with this file.
 */

/* (hwd_gen.cc) the next n words of the stream into out, n a multiple of 64 */
void melty2_hwd_fill(uint32_t *out, size_t n);

#define HWD_BUF_WORDS (1 << 18)
static uint32_t hwd_buf[HWD_BUF_WORDS];
static size_t hwd_i = HWD_BUF_WORDS;

static uint32_t next(void) {
    if (hwd_i == HWD_BUF_WORDS) {
        melty2_hwd_fill(hwd_buf, HWD_BUF_WORDS);
        hwd_i = 0;
    }
    return hwd_buf[hwd_i++];
}
