/* SPDX-License-Identifier: Apache-2.0 */
/*
 * A ring buffer in POSIX shared memory, passing the output stream of gen --shm=NAME to hwd32 (MELTY2_HWD_SHM=NAME, see
 * hwd/prngs_hwd.c) without the system calls and the copies of a pipe: one writer and one reader, which wait by polling.
 *
 * gen creates the shared memory object NAME of SIMPLE_SHM_RINGBUFFER_BYTES bytes (zero, as ftruncate makes it), and
 * hwd32 opens it once it has this size, and unlinks NAME. head and tail count the words written and read: gen writes
 * a chunk at head (mod the words of the ring) once the ring has room for it, and then advances head; hwd32 reads the
 * words below head, and advances tail. hwd32 sets closed when it exits, so that gen stops. head, tail and closed are
 * accessed atomically (C11 atomics in C, std::atomic_ref in C++), head and tail by acquire loads and release stores.
 */
#pragma once

#include <stdint.h>

#define SIMPLE_SHM_RINGBUFFER_WORDS (UINT64_C(1) << 20) /* the words of the ring: 4 MiB, 4 chunks */
#define SIMPLE_SHM_RINGBUFFER_CHUNK (UINT64_C(1) << 18) /* the words of a chunk: 1 MiB */
#define SIMPLE_SHM_RINGBUFFER_DATA 64                    /* the words start after the header */
#define SIMPLE_SHM_RINGBUFFER_BYTES (SIMPLE_SHM_RINGBUFFER_DATA + SIMPLE_SHM_RINGBUFFER_WORDS * 4)

struct simple_shm_ringbuffer {
    uint64_t head;   /* the words written (by gen) */
    uint64_t tail;   /* the words read (by hwd32) */
    uint64_t closed; /* nonzero once hwd32 has ended */
};
