#pragma once
#include <cstdint>
#include <thread>
#include <vector>

namespace nawasagara {

inline constexpr uint64_t MASTER_SEED = 20261129ULL;
inline constexpr uint64_t FNV_OFFSET = 14695981039346656037ULL;
inline constexpr uint64_t FNV_PRIME = 1099511628211ULL;

uint64_t splitmix64(uint64_t z);

struct Xoshiro256pp {
    uint64_t s[4]{};
    explicit Xoshiro256pp(uint64_t seed = MASTER_SEED);
    uint64_t next_u64();
    int64_t next_bp();
    int64_t next_range(int64_t lo, int64_t hi);
};

uint64_t fnv1a_bytes(const uint8_t* data, size_t len, uint64_t h = FNV_OFFSET);
uint64_t fnv1a_str(const char* s, size_t len, uint64_t h = FNV_OFFSET);
uint64_t fnv1a_u32pair(uint32_t a, uint32_t b);

struct CRNShock {
    int64_t dist_mult_fp = 10000;
    int64_t env_shift_fp = 0;
    int64_t inflow_mult_fp = 10000;
    uint64_t seed = 0;
};

CRNShock sample_crn_shock(int sentinel_id, int rep);

template <typename T, typename Fn>
auto parallel_map(const std::vector<T>& items, int workers, Fn&& fn) -> std::vector<decltype(fn(items[0]))> {
    using R = decltype(fn(items[0]));
    size_t n = items.size();
    std::vector<R> out(n);
    if (n == 0) return out;
    int w = workers < 1 ? 1 : workers;
    if (static_cast<size_t>(w) > n) w = static_cast<int>(n);
    if (w == 1) {
        for (size_t i = 0; i < n; ++i) out[i] = fn(items[i]);
        return out;
    }
    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(w));
    for (int tid = 0; tid < w; ++tid) {
        size_t s = static_cast<size_t>(tid) * n / static_cast<size_t>(w);
        size_t e = static_cast<size_t>(tid + 1) * n / static_cast<size_t>(w);
        threads.emplace_back([&, s, e]() {
            for (size_t i = s; i < e; ++i) {
                out[i] = fn(items[i]);
            }
        });
    }
    for (auto& th : threads) th.join();
    return out;
}

} // namespace nawasagara
