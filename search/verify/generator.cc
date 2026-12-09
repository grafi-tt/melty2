// SPDX-License-Identifier: Apache-2.0
// See generator.hpp.
#include "verify/generator.hpp"

#include <dlfcn.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "verify/blake3.hpp"

extern char** environ;

namespace melty2::search::verify {

namespace {

// the defaults of the build (CMakeLists.txt)
#ifndef MELTY2_VERIFY_CXX
#define MELTY2_VERIFY_CXX "c++"
#endif
#ifndef MELTY2_VERIFY_CXXFLAGS
#define MELTY2_VERIFY_CXXFLAGS "-O3"
#endif
#ifndef MELTY2_VERIFY_CACHE
#define MELTY2_VERIFY_CACHE "verify_cache"
#endif

std::string env_or(const char* name, const char* def) {
    const char* const s = std::getenv(name);
    return s && *s ? s : def;
}

// The C++ source of the first m ops: melty2_verify_fill(k, c0, swp, out, n), the outputs of the n counters from c0
// (by blocks of kLanes, each op a statement over the lanes).
std::string source(const arx::Arx& a, int m) {
    std::string ops;
    for (int i = 0; i < m; ++i) {
        const arx::Op& o = a[i];
        const std::string d = std::format("v{}", o.d), s = std::format("v{}", o.s);
        switch (o.t) {
            case arx::kAdd:
                ops += std::format("            {} += {};\n", d, s);
                break;
            case arx::kXor:
                ops += std::format("            {} ^= {};\n", d, s);
                break;
            case arx::kSub:
                ops += std::format("            {} -= {};\n", d, s);
                break;
            default:
                ops += o.r ? std::format("            {0} ^= {1}; {0} = ({0} << {2}) | ({0} >> {3});\n", d, s, o.r,
                                         32 - o.r)
                           : std::format("            {} ^= {};\n", d, s);
                break;
        }
    }
    return std::format(R"(// the first {0} ops of "{1}" (verify/generator.cc)
#include <cstddef>
#include <cstdint>

namespace {{

constexpr int kLanes = {2};

template <bool Swp>
inline void block(const uint32_t *k, uint64_t c0, uint32_t *__restrict out) {{
    const uint32_t k0 = k[0], k1 = k[1], k2 = k[2], k3 = k[3];
    [[maybe_unused]] const uint32_t k4 = k[4], k5 = k[5];
    for (int l = 0; l < kLanes; ++l) {{
        uint64_t c = c0 + static_cast<uint64_t>(l);
        if (Swp) c = c << 32 | c >> 32;
        const uint32_t lo = static_cast<uint32_t>(c), hi = static_cast<uint32_t>(c >> 32);
        [[maybe_unused]] uint32_t v0 = k0 ^ lo, v1 = k1 + hi, v2 = k2 ^ hi, v3 = k3 + lo, v4 = k4, v5 = k5;
{3}        out[l] = v{4};
    }}
}}

}}  // namespace

extern "C" void melty2_verify_fill(const uint32_t *k, uint64_t c0, int swp, uint32_t *__restrict out, size_t n) {{
    if (swp)
        for (size_t i = 0; i < n; i += kLanes) block<true>(k, c0 + i, out + i);
    else
        for (size_t i = 0; i < n; i += kLanes) block<false>(k, c0 + i, out + i);
}}
)",
                       m, arx::to_string(arx::Arx(a.begin(), a.begin() + m)), Generator::kLanes, ops, a[m - 1].d);
}

// the words of the flags, split at spaces
std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::istringstream in(s);
    for (std::string x; in >> x;) w.push_back(x);
    return w;
}

// run the command (its output to that of this process), throwing if it fails
void run(const std::vector<std::string>& cmd) {
    std::vector<char*> argv;
    for (const std::string& a : cmd) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid;
    if (const int e = posix_spawnp(&pid, argv[0], nullptr, nullptr, argv.data(), environ))
        throw std::runtime_error(std::format("cannot run {}: {}", cmd[0], std::strerror(e)));
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) throw std::runtime_error(std::format("waitpid: {}", std::strerror(errno)));
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) throw std::runtime_error(std::format("{} failed", cmd[0]));
}

// The shared object of the source, compiled into the cache unless it is there. Every process writes its own
// temporary files and renames them, so that concurrent ones never see a partial file.
std::filesystem::path shared_object(const std::string& src) {
    const std::string cxx = env_or("MELTY2_VERIFY_CXX", MELTY2_VERIFY_CXX);
    const std::string flags = env_or("MELTY2_VERIFY_CXXFLAGS", MELTY2_VERIFY_CXXFLAGS);
    const std::filesystem::path dir = env_or("MELTY2_VERIFY_CACHE", MELTY2_VERIFY_CACHE);
    std::string name = b3sum256({cxx, flags, src});
    const std::filesystem::path so = dir / (name + ".so");
    if (std::filesystem::exists(so)) return so;
    std::filesystem::create_directories(dir);
    const std::string tmp = std::format(".tmp.{}", getpid());
    const std::filesystem::path cc = dir / (name + ".cc"), cc_tmp = dir / (name + ".cc" + tmp),
                                so_tmp = dir / (name + ".so" + tmp);
    {
        std::ofstream out(cc_tmp);
        out << src;
        if (!out) throw std::runtime_error(std::format("cannot write {}", cc_tmp.string()));
    }
    std::filesystem::rename(cc_tmp, cc);
    std::vector<std::string> cmd = {cxx};
    for (std::string& w : words(flags)) cmd.push_back(std::move(w));
    for (const char* a : {"-std=c++20", "-fPIC", "-shared", "-o"}) cmd.push_back(a);
    cmd.push_back(so_tmp.string());
    cmd.push_back(cc.string());
    try {
        run(cmd);
    } catch (...) {
        std::filesystem::remove(so_tmp);
        throw;
    }
    std::filesystem::rename(so_tmp, so);
    return so;
}

}  // namespace

std::string structure_text(std::string_view arg) {
    if (arg.starts_with('@')) {
        const std::string file(arg.substr(1));
        std::ifstream in(file);
        if (!in) throw std::invalid_argument(std::format("cannot read {}", file));
        std::string s;
        for (std::string line; std::getline(in, line);) s += line.substr(0, line.find('#')) + ';';
        return s;
    }
    if (arg.size() > 1 && arg[0] == 'k' && std::isupper(static_cast<unsigned char>(arg[1])))
        return std::string(arx::named(arg));
    return std::string(arg);
}

Generator::Generator(const arx::Arx& a, int m) {
    if (m < 1 || m > static_cast<int>(a.size()))
        throw std::invalid_argument(std::format("M = {} is not in [1, {}] (the ops of the structure)", m, a.size()));
    const std::filesystem::path so = shared_object(source(a, m));
    handle_ = dlopen(so.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle_) throw std::runtime_error(std::format("dlopen: {}", dlerror()));
    fill_ = reinterpret_cast<Fill>(dlsym(handle_, "melty2_verify_fill"));
    if (!fill_) {
        dlclose(handle_);
        throw std::runtime_error(std::format("{}: no melty2_verify_fill", so.string()));
    }
    // the outputs against arx::eval, in both counter orders
    const arx::Key k = {0x01234567, 0x89abcdef, 0xdeadbeef, 0x0badf00d, 0x13579bdf, 0x2468ace0};
    const uint64_t c0 = 0xfedcba98ffffffe0;  // (a carry into the upper half within the block)
    uint32_t out[kLanes];
    for (int swp = 0; swp < 2; ++swp) {
        fill(k, c0, swp, out, kLanes);
        for (int l = 0; l < kLanes; ++l) {
            const uint64_t c = c0 + static_cast<uint64_t>(l);
            if (out[l] != arx::eval(a, m, k, swp ? c << 32 | c >> 32 : c)) {
                dlclose(handle_);
                throw std::runtime_error(std::format("{}: the outputs differ from those of arx::eval", so.string()));
            }
        }
    }
}

Generator::~Generator() {
    dlclose(handle_);
}

Combine parse_combine(std::string_view name) {
    if (name == "xor") return Combine::kXor;
    if (name == "interleave") return Combine::kInterleave;
    if (name == "sub") return Combine::kSub;
    throw std::invalid_argument(std::format("the combination {} is not xor, interleave or sub", name));
}

void Generator::fill_pair(const arx::Key& a, const arx::Key& b, Combine c, uint64_t p0, int swp, uint32_t* out,
                          size_t n) const {
    uint32_t oa[kLanes], ob[kLanes];
    if (c == Combine::kInterleave) {
        for (size_t i = 0; i < n; i += 2 * kLanes) {
            fill(a, (p0 + i) / 2, swp, oa, kLanes);
            fill(b, (p0 + i) / 2, swp, ob, kLanes);
            for (int l = 0; l < kLanes; ++l) {
                out[i + 2 * l] = oa[l];
                out[i + 2 * l + 1] = ob[l];
            }
        }
        return;
    }
    for (size_t i = 0; i < n; i += kLanes) {
        fill(a, p0 + i, swp, oa, kLanes);
        fill(b, p0 + i, swp, ob, kLanes);
        for (int l = 0; l < kLanes; ++l) out[i + l] = c == Combine::kXor ? oa[l] ^ ob[l] : oa[l] - ob[l];
    }
}

}  // namespace melty2::search::verify
