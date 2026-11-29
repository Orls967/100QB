#pragma once
#include <cstdint>
#include <string>

namespace fed {

inline constexpr uint64_t FNV_OFFSET = 14695981039346656037ULL;
inline constexpr uint64_t FNV_PRIME = 1099511628211ULL;

class SplitMix64 {
public:
    explicit SplitMix64(uint64_t seed) : state_(seed) {}
    uint64_t next_u64();
    int64_t next_fp_unit();       // [0, 10000]
    int64_t next_fp_range(int64_t lo, int64_t hi);
    int next_int(int lo, int hi); // inclusive
private:
    uint64_t state_;
};

uint64_t fnv1a_bytes(const void* data, size_t len, uint64_t seed = FNV_OFFSET);
uint64_t fnv1a_str(const std::string& s, uint64_t seed = FNV_OFFSET);
std::string hex_u64(uint64_t v);

int64_t fp_mul(int64_t a, int64_t b);
int64_t fp_div(int64_t a, int64_t b);
int64_t fp_clamp(int64_t v, int64_t lo, int64_t hi);
std::string fmt_fp4(int64_t v);

} // namespace fed
