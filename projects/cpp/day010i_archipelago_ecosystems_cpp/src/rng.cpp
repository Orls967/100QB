#include "rng.hpp"
#include <bit>

namespace nawasagara {

uint64_t splitmix64(uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

Xoshiro256pp::Xoshiro256pp(uint64_t seed) {
    uint64_t st = seed;
    for (int i = 0; i < 4; ++i) {
        st += 0x9E3779B97F4A7C15ULL;
        s[i] = splitmix64(st);
    }
}

uint64_t Xoshiro256pp::next_u64() {
    uint64_t res = std::rotl(s[0] + s[3], 23) + s[0];
    uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return res;
}

int64_t Xoshiro256pp::next_bp() {
    return static_cast<int64_t>((next_u64() >> 11) % 10000ULL);
}

int64_t Xoshiro256pp::next_range(int64_t lo, int64_t hi) {
    if (hi <= lo) return lo;
    uint64_t span = static_cast<uint64_t>(hi - lo + 1);
    return lo + static_cast<int64_t>((next_u64() >> 11) % span);
}

uint64_t fnv1a_bytes(const uint8_t* data, size_t len, uint64_t h) {
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(data[i]);
        h *= FNV_PRIME;
    }
    return h;
}

uint64_t fnv1a_str(const char* s, size_t len, uint64_t h) {
    return fnv1a_bytes(reinterpret_cast<const uint8_t*>(s), len, h);
}

uint64_t fnv1a_u32pair(uint32_t a, uint32_t b) {
    uint8_t buf[8]{
        static_cast<uint8_t>(a), static_cast<uint8_t>(a >> 8),
        static_cast<uint8_t>(a >> 16), static_cast<uint8_t>(a >> 24),
        static_cast<uint8_t>(b), static_cast<uint8_t>(b >> 8),
        static_cast<uint8_t>(b >> 16), static_cast<uint8_t>(b >> 24),
    };
    return fnv1a_bytes(buf, 8, FNV_OFFSET);
}

CRNShock sample_crn_shock(int sentinel_id, int rep) {
    uint64_t seed = splitmix64(MASTER_SEED ^ fnv1a_u32pair(static_cast<uint32_t>(sentinel_id), static_cast<uint32_t>(rep)));
    Xoshiro256pp rng(seed);
    int64_t dist_mult = 8000 + rng.next_range(0, 4000);
    int64_t env_shift = -1500 + rng.next_range(0, 3000);
    int64_t inflow_mult = 8500 + rng.next_range(0, 3000);
    return CRNShock{dist_mult, env_shift, inflow_mult, seed};
}

} // namespace nawasagara
