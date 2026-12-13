// SPDX-License-Identifier: Apache-2.0
//
// Chained structures (as chain.py): writing an op of destination j and source i as j <- i, a structure is chained if
//   1. its ops alternate R and an additive op (A or S), from an R: R at the ops 1, 3, 5, ..., A or S at 2, 4, ...;
//   2. every op after the first continues the previous one j <- i: it is either k <- j (a link: the chain goes on from
//      j) or j <- k (a fold of k into j), and it is a fold if and only if it is the last op using k (k appears in no
//      later op); and the source of the first op is used again.
// So the folds retire the words one by one into the output word, the last op being one of them.
#ifndef MELTY2_SEARCH_CHAIN_H_
#define MELTY2_SEARCH_CHAIN_H_

#include <array>
#include <cstdint>
#include <vector>

#include "arx.h"

namespace melty2::search::chain {

inline constexpr int kWords = 6;  // the words of the state

// whether a is chained (see above)
inline bool chained(const arx::Arx& a) {
    const int n = static_cast<int>(a.size());
    std::array<int, kWords> last;
    last.fill(-1);
    for (int t = 0; t < n; ++t) {
        const arx::Op& o = a[t];
        if ((o.t == arx::kRot) != (t % 2 == 0) || o.t == arx::kXor || o.d == o.s) return false;
        last[o.d] = last[o.s] = t;
    }
    if (n > 1 && last[a[0].s] == 0) return false;
    for (int t = 1; t < n; ++t) {
        const arx::Op &p = a[t - 1], &o = a[t];
        bool fold;
        if (o.s == p.d)
            fold = false;
        else if (o.d == p.d)
            fold = true;
        else
            return false;
        if (fold != (last[o.s] == t)) return false;
    }
    return true;
}

// Make the last op of a the fold of the one word left into the destination of the op before it (the words but
// those retired by the folds before and that destination); false if not one word is left.
inline bool fix_last(arx::Arx& a) {
    const int n = static_cast<int>(a.size());
    if (n < 2) return true;
    std::array<bool, kWords> gone{};
    for (int t = 1; t < n - 1; ++t)
        if (a[t].d == a[t - 1].d) gone[a[t].s] = true;
    const int d = a[n - 2].d;
    gone[d] = true;
    int left = -1, nleft = 0;
    for (int w = 0; w < kWords; ++w)
        if (!gone[w]) left = w, ++nleft;
    if (nleft != 1) return false;
    a[n - 1].d = d;
    a[n - 1].s = left;
    return true;
}

// Apply a random move to a among the ops lo..hi-1, keeping their kinds (rng() gives uniform 64-bit numbers):
//   35%: a new rotation amount of an R op;
//   15%: A <-> S of an additive op (if sub, else nothing);
//   35%: a new link or fold, at random, for 1 to 3 consecutive ops;
//   15%: two words exchanged in the ops from one on (a relabeling of the rest of the chain);
// the last op then recomputed by fix_last. The result may not be chained: the caller checks it by chained (false if
// the move failed already).
template <class Rng>
bool mutate(arx::Arx& a, int lo, int hi, Rng& rng, bool sub) {
    const int n = static_cast<int>(a.size());
    const int k = static_cast<int>(rng() % 100);
    if (k < 50) {
        std::vector<int> ops;
        for (int t = lo; t < hi; ++t)
            if ((a[t].t == arx::kRot) == (k < 35)) ops.push_back(t);
        if (ops.empty() || (k >= 35 && !sub)) return false;
        arx::Op& o = a[ops[rng() % ops.size()]];
        if (k < 35)
            o.r = static_cast<int>(1 + rng() % 31);
        else
            o.t = o.t == arx::kAdd ? arx::kSub : arx::kAdd;
        return true;
    }
    const int top = hi < n - 1 ? hi : n - 1;  // the last op is recomputed
    if (top <= lo) return false;
    const int t = lo + static_cast<int>(rng() % static_cast<uint64_t>(top - lo));
    if (k < 85) {
        const int w = 1 + static_cast<int>(rng() % 3);
        for (int u = t; u < top && u < t + w; ++u) {
            const int x = static_cast<int>(rng() % kWords);
            if (u == 0) {
                a[u].d = x;
                a[u].s = static_cast<int>(rng() % kWords);
            } else if (rng() % 2) {
                a[u].d = x;  // a link
                a[u].s = a[u - 1].d;
            } else {
                a[u].d = a[u - 1].d;  // a fold
                a[u].s = x;
            }
        }
    } else {
        const int x = static_cast<int>(rng() % kWords), y = static_cast<int>(rng() % kWords);
        const auto swap = [x, y](int& w) { w = w == x ? y : w == y ? x : w; };
        for (int u = t; u < top; ++u) {
            swap(a[u].d);
            swap(a[u].s);
        }
    }
    return fix_last(a);
}

}  // namespace melty2::search::chain

#endif  // MELTY2_SEARCH_CHAIN_H_
