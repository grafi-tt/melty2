/* SPDX-License-Identifier: Apache-2.0 */

/* The function next() for the Hamming-weight dependency test of Blackman and Vigna, reading 32bit words from the ring
 * buffer in the POSIX shared memory object named by the environment variable MELTY2_HWD_SHM, written by
 * verify/run.sh gen --shm=NAME (see ../simple_shm_ringbuffer.h and ../hwd.sh). The words are read where gen writes
 * them, without the system calls and the copies of a pipe, which would take a large part of the time of the test (in a
 * single thread).
 *
 * The test program hwd.c itself is distributed under the GPL
 * (https://raw.githubusercontent.com/vigna/hwd-repr/c4c188d4efd2aa5c23d53182d5b750b1e8345952/hwd.c) and
 * isn't included here: cmake -DMELTY2_VERIFY_HWD=ON downloads it and builds build/hwd32 with this file.
 */

#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "simple_shm_ringbuffer.h"

static struct simple_shm_ringbuffer *hwd_ring = NULL;
static const uint32_t *hwd_data;
static const uint32_t *hwd_p;     /* the words being read: hwd_p[hwd_i], ..., hwd_p[hwd_n - 1] */
static size_t hwd_n = 0, hwd_i = 0;
static uint64_t hwd_pos = 0;      /* the words read before hwd_p */

#define HWD_ATOMIC(field) ((_Atomic uint64_t *)&hwd_ring->field)

/* wait a little longer as spins grows (spinning, sched_yield, then sleeping 20us); give up after 3000000 sleeps (a
   minute or more), as gen must have ended */
static void hwd_backoff(int spins, const char *what) {
    if (spins < 64) return;
    if (spins < 128) {
        sched_yield();
        return;
    }
    if (spins > 128 + 3000000) {
        fprintf(stderr, "no %s from gen for a minute\n", what);
        exit(1);
    }
    const struct timespec t = {0, 20000};
    nanosleep(&t, NULL);
}

static void hwd_close(void) { atomic_store_explicit(HWD_ATOMIC(closed), 1, memory_order_relaxed); }

/* open the ring buffer of the shared memory object name, once gen has made it, and unlink the name */
static void hwd_open(const char *name) {
    int fd = -1;
    struct stat st;
    for (int spins = 0; fd < 0 || fstat(fd, &st) != 0 || (uint64_t)st.st_size != SIMPLE_SHM_RINGBUFFER_BYTES; ++spins) {
        if (fd < 0) {
            fd = shm_open(name, O_RDWR, 0);
            if (fd < 0 && errno != ENOENT) break;
        }
        hwd_backoff(spins, "shared memory");
    }
    void *const p =
        fd < 0 ? MAP_FAILED : mmap(NULL, SIMPLE_SHM_RINGBUFFER_BYTES, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "shared memory %s: %s\n", name, strerror(errno));
        exit(1);
    }
    close(fd);
    shm_unlink(name);
    hwd_ring = (struct simple_shm_ringbuffer *)p;
    hwd_data = (const uint32_t *)((const char *)p + SIMPLE_SHM_RINGBUFFER_DATA);
    atexit(hwd_close);
}

/* the next words of the ring buffer, up to the end of the chunk at most, after waiting for gen */
static void hwd_refill(void) {
    if (!hwd_ring) {
        const char *const name = getenv("MELTY2_HWD_SHM");
        if (!name || !*name) {
            fprintf(stderr, "MELTY2_HWD_SHM (the shared memory of gen --shm) is not set; see verify/hwd.sh\n");
            exit(1);
        }
        hwd_open(name);
    }
    hwd_pos += hwd_n;
    atomic_store_explicit(HWD_ATOMIC(tail), hwd_pos, memory_order_release);
    uint64_t head;
    for (int spins = 0; (head = atomic_load_explicit(HWD_ATOMIC(head), memory_order_acquire)) == hwd_pos; ++spins)
        hwd_backoff(spins, "words");
    const uint64_t to_chunk = SIMPLE_SHM_RINGBUFFER_CHUNK - (hwd_pos & (SIMPLE_SHM_RINGBUFFER_CHUNK - 1));
    hwd_n = (size_t)(head - hwd_pos < to_chunk ? head - hwd_pos : to_chunk);
    hwd_p = hwd_data + (hwd_pos & (SIMPLE_SHM_RINGBUFFER_WORDS - 1));
    hwd_i = 0;
}

static uint32_t next(void) {
    if (hwd_i == hwd_n) hwd_refill();
    return hwd_p[hwd_i++];
}
