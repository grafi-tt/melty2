// SPDX-License-Identifier: Apache-2.0
// gen [--shm=NAME] seed swap : the output stream of the compiled-in structure (see run.sh) as 32bit
// words in the byte order of the host (little-endian on x86-64 and AArch64) to stdout, e.g. for "| RNG_test
// stdin32" of PractRand, or with --shm to the ring buffer in the POSIX shared memory object NAME (see
// simple_shm_ringbuffer.h) for hwd32 (see hwd.sh). The key is that of melty2_init(seed, 0, 0, 0), modified by
// MELTY2_KEYMOD; with swap = 1, the halves of the counter are swapped.
#include <fcntl.h>
#include <sched.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "common/flags.hpp"
#include "keymod.hpp"
#include "common/logging.hpp"
#include "common/number.hpp"
#include "verify/simple_shm_ringbuffer.h"

#include "kern.hpp"

ABSL_FLAG(std::string, shm, "",
          "the POSIX shared memory object (e.g. /melty2-hwd-1234) of the ring buffer to write to, instead of stdout");

namespace melty2::search {

namespace {

// wait a little longer as spins grows: spinning first, then sched_yield, then sleeping 20us
void backoff(int spins) {
    if (spins < 64) return;
    if (spins < 128) {
        sched_yield();
        return;
    }
    const timespec t{0, 20000};
    nanosleep(&t, nullptr);
}

// the stream to the ring buffer of the new shared memory object name, until the reader closes it
int run_shm(const std::string &name, const arx::Key &key, int swp) {
    constexpr uint64_t kWords = SIMPLE_SHM_RINGBUFFER_WORDS, kChunk = SIMPLE_SHM_RINGBUFFER_CHUNK;
    static_assert(kChunk % kLanes == 0 && kWords % kChunk == 0);
    const int fd = shm_open(name.c_str(), O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) throw std::runtime_error("shm_open " + name + ": " + std::strerror(errno));
    void *const p = ftruncate(fd, SIMPLE_SHM_RINGBUFFER_BYTES) == 0
                        ? mmap(nullptr, SIMPLE_SHM_RINGBUFFER_BYTES, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)
                        : MAP_FAILED;
    const int e = errno;
    close(fd);
    if (p == MAP_FAILED) {
        shm_unlink(name.c_str());
        throw std::runtime_error("ftruncate or mmap " + name + ": " + std::strerror(e));
    }
    auto *const r = static_cast<simple_shm_ringbuffer *>(p);
    uint32_t *const data = reinterpret_cast<uint32_t *>(static_cast<char *>(p) + SIMPLE_SHM_RINGBUFFER_DATA);
    const std::atomic_ref<uint64_t> head(r->head), tail(r->tail), closed(r->closed);
    uint64_t h = 0, ctr = 0;
    for (;;) {
        for (int spins = 0; h + kChunk - tail.load(std::memory_order_acquire) > kWords; ++spins) {
            if (closed.load(std::memory_order_relaxed)) {
                shm_unlink(name.c_str());  // (normally unlinked by the reader already)
                return 0;
            }
            backoff(spins);
        }
        uint32_t *const out = data + (h & (kWords - 1));
        for (uint64_t i = 0; i < kChunk; i += kLanes, ctr += kLanes) block(key.data(), ctr, swp, out + i);
        h += kChunk;
        head.store(h, std::memory_order_release);
    }
}

int run(int argc, char **argv) {
    const std::vector<std::string_view> arg = parse_flags(argc, argv, "gen [--shm=NAME] seed swap");
    if (arg.size() != 2) usage();
    const int swp = number::parse<int>(arg[1]);
    arx::Key key = keymod::seed_key(number::parse<uint32_t>(arg[0]));
    keymod::from_env(key);
    if (const std::string shm = absl::GetFlag(FLAGS_shm); !shm.empty()) return run_shm(shm, key, swp);
    constexpr int kBuf = 1 << 16;
    std::vector<uint32_t> buf(kBuf);
    uint64_t ctr = 0;
    for (;;) {
        for (int i = 0; i < kBuf; i += kLanes, ctr += kLanes) block(key.data(), ctr, swp, buf.data() + i);
        if (std::fwrite(buf.data(), 4, kBuf, stdout) != kBuf) return 0;
    }
}

}  // namespace

}  // namespace melty2::search

int main(int argc, char **argv) {
    using namespace melty2::search;
    init_logging();
    try {
        return run(argc, argv);
    } catch (const std::exception &e) {
        LOG(ERROR) << e.what();
        return 1;
    }
}
