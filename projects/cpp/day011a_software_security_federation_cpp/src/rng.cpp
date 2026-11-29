#include "rng.hpp"
#include "config.hpp"
#include <algorithm>
#include <cstdio>

namespace fed {

uint64_t SplitMix64::next_u64() {
    uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

int64_t SplitMix64::next_fp_unit() {
    return static_cast<int64_t>(next_u64() % static_cast<uint64_t>(FP_SCALE + 1));
}

int64_t SplitMix64::next_fp_range(int64_t lo, int64_t hi) {
    if (hi <= lo) return lo;
    uint64_t span = static_cast<uint64_t>(hi - lo) + 1ULL;
    return lo + static_cast<int64_t>(next_u64() % span);
}

int SplitMix64::next_int(int lo, int hi) {
    if (hi <= lo) return lo;
    uint64_t span = static_cast<uint64_t>(hi - lo) + 1ULL;
    return lo + static_cast<int>(next_u64() % span);
}

uint64_t fnv1a_bytes(const void* data, size_t len, uint64_t seed) {
    const auto* p = static_cast<const uint8_t*>(data);
    uint64_t h = seed;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(p[i]);
        h *= FNV_PRIME;
    }
    return h;
}

uint64_t fnv1a_str(const std::string& s, uint64_t seed) {
    return fnv1a_bytes(s.data(), s.size(), seed);
}

std::string hex_u64(uint64_t v) {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(v));
    return std::string(buf);
}

int64_t fp_mul(int64_t a, int64_t b) {
    __int128 prod = static_cast<__int128>(a) * static_cast<__int128>(b);
    if (prod >= 0) {
        return static_cast<int64_t>((prod + FP_SCALE / 2) / FP_SCALE);
    }
    return static_cast<int64_t>((prod - FP_SCALE / 2) / FP_SCALE);
}

int64_t fp_div(int64_t a, int64_t b) {
    if (b == 0) return 0;
    __int128 num = static_cast<__int128>(a) * static_cast<__int128>(FP_SCALE);
    bool neg = (num < 0) ^ (b < 0);
    __int128 abs_num = num < 0 ? -num : num;
    __int128 abs_den = b < 0 ? -static_cast<__int128>(b) : static_cast<__int128>(b);
    __int128 q = (abs_num + abs_den / 2) / abs_den;
    return neg ? -static_cast<int64_t>(q) : static_cast<int64_t>(q);
}

int64_t fp_clamp(int64_t v, int64_t lo, int64_t hi) {
    return std::max(lo, std::min(hi, v));
}

std::string fmt_fp4(int64_t v) {
    bool neg = v < 0;
    uint64_t av = neg ? static_cast<uint64_t>(-v) : static_cast<uint64_t>(v);
    uint64_t whole = av / static_cast<uint64_t>(FP_SCALE);
    uint64_t frac = av % static_cast<uint64_t>(FP_SCALE);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%s%llu.%04llu",
                  neg ? "-" : "",
                  static_cast<unsigned long long>(whole),
                  static_cast<unsigned long long>(frac));
    return std::string(buf);
}

} // namespace fed
