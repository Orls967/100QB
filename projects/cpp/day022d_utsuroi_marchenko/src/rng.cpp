#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace utsuroi {

static inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t SplitMix64::next() {
    uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Xoshiro256PP::Xoshiro256PP(uint64_t seed) {
    SplitMix64 sm(seed);
    s[0] = sm.next();
    s[1] = sm.next();
    s[2] = sm.next();
    s[3] = sm.next();
}

uint64_t Xoshiro256PP::next() {
    const uint64_t result = rotl64(s[0] + s[3], 23) + s[0];
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl64(s[3], 45);
    return result;
}

double Xoshiro256PP::uniform_u01() {
    const uint64_t v = next() >> 11;
    return static_cast<double>(v) * (1.0 / 9007199254740992.0);
}

uint64_t fnv1a64_init() {
    return 14695981039346656037ULL;
}

uint64_t fnv1a64_update(uint64_t h, const char* data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint8_t>(data[i]);
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t fnv1a64_update_str(uint64_t h, const std::string& s) {
    return fnv1a64_update(h, s.data(), s.size());
}

std::string fmt_fixed(double v, int decimals) {
    if (!std::isfinite(v)) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
    std::string out(buf);
    if (out.size() > 1 && out[0] == '-') {
        bool all_zero = true;
        for (std::size_t i = 1; i < out.size(); ++i) {
            if (out[i] != '0' && out[i] != '.') {
                all_zero = false;
                break;
            }
        }
        if (all_zero) out.erase(0, 1);
    }
    return out;
}

std::string fmt_sci(double v, int sig_digits) {
    if (!std::isfinite(v)) return "0.000000e+00";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*e", sig_digits, v);
    return std::string(buf);
}

std::string hex_u64(uint64_t v) {
    char buf[20];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(v));
    return std::string(buf);
}

}  // namespace utsuroi
