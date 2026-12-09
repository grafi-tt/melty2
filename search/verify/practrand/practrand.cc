// SPDX-License-Identifier: Apache-2.0
// practrand [flags] [-- RNG_test options...] : PractRand (RNG_test stdin32) on the output stream of the flags of
// ../dynrng_stream.h (--structure, --m, --seed, --swap, --pair, --streams), written to the stdin of RNG_test, which is
// run by fork and exec. The positional arguments are the options of RNG_test ("--" before them, as they start with
// "-"), by default "-tlmin 512MB -tlmax 64GB -tlfail" (the reports at 512MB, 1GB, ..., 64GB, stopping at a failure;
// without -tlmin, RNG_test starts the reports after 1.5 seconds, at a length depending on the speed). The exit status
// is that of RNG_test.
//   --rng_test PATH  RNG_test (default: that of this build, MELTY2_VERIFY_PRACTRAND)
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <exception>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "common/flags.h"
#include "common/logging.h"
#include "verify/dynrng_stream.h"

#ifndef MELTY2_VERIFY_RNG_TEST
#define MELTY2_VERIFY_RNG_TEST "RNG_test"
#endif

ABSL_FLAG(std::string, rng_test, MELTY2_VERIFY_RNG_TEST, "RNG_test of PractRand");

namespace melty2::search {

namespace {

// write the whole of the n bytes to fd; false if the reader is gone
bool write_all(int fd, const char* p, size_t n) {
    while (n > 0) {
        const ssize_t w = write(fd, p, n);
        if (w < 0) {
            if (errno == EINTR) continue;
            if (errno == EPIPE) return false;
            throw std::runtime_error(std::format("write: {}", std::strerror(errno)));
        }
        p += w;
        n -= static_cast<size_t>(w);
    }
    return true;
}

int run(int argc, char** argv) {
    const std::vector<std::string_view> arg =
        parse_flags(argc, argv, "practrand [flags] [-- RNG_test options...]: PractRand on the output stream");
    std::vector<std::string> cmd = {absl::GetFlag(FLAGS_rng_test), "stdin32"};
    if (arg.empty())
        cmd.insert(cmd.end(), {"-tlmin", "512MB", "-tlmax", "64GB", "-tlfail"});
    else
        cmd.insert(cmd.end(), arg.begin(), arg.end());
    // (the structure is compiled before RNG_test starts, so that an error of it comes first)
    verify::DynRngStream stream;
    std::fprintf(stderr, "practrand: %s\n", stream.description().c_str());
    std::vector<char*> cargv;
    for (std::string& a : cmd) cargv.push_back(a.data());
    cargv.push_back(nullptr);

    int fds[2];
    if (pipe(fds) != 0) throw std::runtime_error(std::format("pipe: {}", std::strerror(errno)));
    std::fflush(nullptr);
    const pid_t pid = fork();
    if (pid < 0) throw std::runtime_error(std::format("fork: {}", std::strerror(errno)));
    if (pid == 0) {
        dup2(fds[0], STDIN_FILENO);
        close(fds[0]);
        close(fds[1]);
        execv(cargv[0], cargv.data());
        std::fprintf(stderr, "practrand: cannot run %s: %s\n", cargv[0], std::strerror(errno));
        _exit(127);
    }
    close(fds[0]);
    // the end of RNG_test closes the pipe: a write fails with EPIPE instead of the signal
    std::signal(SIGPIPE, SIG_IGN);
    constexpr size_t kBuf = 1 << 16;
    std::vector<uint32_t> buf(kBuf);
    for (;;) {
        stream.fill(buf.data(), kBuf);
        if (!write_all(fds[1], reinterpret_cast<const char*>(buf.data()), kBuf * 4)) break;
    }
    close(fds[1]);
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) throw std::runtime_error(std::format("waitpid: {}", std::strerror(errno)));
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    LOG(ERROR) << cmd[0] << " ended by the signal " << WTERMSIG(status);
    return 1;
}

}  // namespace

}  // namespace melty2::search

int main(int argc, char** argv) {
    using namespace melty2::search;
    init_logging();
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        LOG(ERROR) << e.what();
        return 1;
    }
}
