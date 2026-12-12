#include "rng.hpp"

#include <cmath>

namespace bojagi {

static inline uint64_t rotl64(uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}

uint64_t SplitMix64::next() noexcept {
    uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Xoshiro256PP::Xoshiro256PP(uint64_t seed) noexcept {
    SplitMix64 sm(seed);
    s_[0] = sm.next();
    s_[1] = sm.next();
    s_[2] = sm.next();
    s_[3] = sm.next();
    has_spare_ = false;
    spare_ = 0.0;
}

uint64_t Xoshiro256PP::next() noexcept {
    const uint64_t result = rotl64(s_[0] + s_[3], 23) + s_[0];
    const uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl64(s_[3], 45);
    return result;
}

double Xoshiro256PP::uniform_open() noexcept {
    constexpr double kInv2Pow53 = 1.0 / 9007199254740992.0;
    const uint64_t bits = next() >> 11;
    return (static_cast<double>(bits) + 0.5) * kInv2Pow53;
}

std::pair<double, double> Xoshiro256PP::norm_pair() noexcept {
    while (true) {
        const double u = 2.0 * uniform_open() - 1.0;
        const double v = 2.0 * uniform_open() - 1.0;
        const double s = u * u + v * v;
        if (s > 0.0 && s < 1.0) {
            const double fac = std::sqrt(-2.0 * std::log(s) / s);
            return {u * fac, v * fac};
        }
    }
}

double Xoshiro256PP::norm_single() noexcept {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    auto [z0, z1] = norm_pair();
    spare_ = z1;
    has_spare_ = true;
    return z0;
}

uint64_t mix_stream_seed(uint64_t base_seed, uint64_t tag, uint64_t idx1, uint64_t idx2, uint64_t idx3) noexcept {
    SplitMix64 sm(base_seed ^ (tag * 0x9e3779b97f4a7c15ULL));
    uint64_t h = sm.next() ^ (idx1 * 0xbf58476d1ce4e5b9ULL);
    SplitMix64 sm2(h ^ (idx2 * 0x94d049bb133111ebULL));
    return sm2.next() ^ (idx3 * 0xd6e8feb86659fd93ULL);
}

}  // namespace bojagi
