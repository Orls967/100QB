#include "rng.hpp"
#include <cstdio>

namespace stoa {

namespace {

inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

} // namespace

uint64_t SplitMix64::next_u64() {
    uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Xoshiro256pp::Xoshiro256pp(uint64_t seed) {
    SplitMix64 sm(seed);
    for (int i = 0; i < 4; ++i) {
        s_[static_cast<size_t>(i)] = sm.next_u64();
    }
}

uint64_t Xoshiro256pp::next_u64() {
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

double Xoshiro256pp::uniform_01() {
    constexpr double inv_53 = 1.0 / 9007199254740992.0;
    uint64_t v = next_u64() >> 11;
    return static_cast<double>(v) * inv_53;
}

double Xoshiro256pp::uniform_range(double lo, double hi) {
    return lo + (hi - lo) * uniform_01();
}

double Xoshiro256pp::exp_sample(double rate) {
    if (rate <= 0.0) return 0.0;
    double u = uniform_01();
    if (u < 1e-12) u = 1e-12;
    return -det_log(u) / rate;
}

double Xoshiro256pp::normal_sample() {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    // Marsaglia polar method using deterministic det_log and det_sqrt
    double u = 0.0;
    double v = 0.0;
    double s = 0.0;
    for (int iter = 0; iter < 64; ++iter) {
        u = 2.0 * uniform_01() - 1.0;
        v = 2.0 * uniform_01() - 1.0;
        s = u * u + v * v;
        if (s > 1e-12 && s < 1.0) break;
    }
    if (s <= 1e-12 || s >= 1.0) {
        return 0.0;
    }
    double mul = det_sqrt(-2.0 * det_log(s) / s);
    spare_ = v * mul;
    has_spare_ = true;
    return u * mul;
}

int32_t Xoshiro256pp::next_int(int32_t lo, int32_t hi) {
    if (hi <= lo) return lo;
    uint64_t span = static_cast<uint64_t>(hi - lo) + 1ULL;
    return lo + static_cast<int32_t>(next_u64() % span);
}

void ZipfSampler::init(int32_t n_tiers, double alpha) {
    n_tiers_ = (n_tiers > 16) ? 16 : (n_tiers < 1 ? 1 : n_tiers);
    double sum = 0.0;
    for (int32_t k = 0; k < n_tiers_; ++k) {
        double w = 1.0 / det_pow(static_cast<double>(k + 1), alpha);
        pmf_[static_cast<size_t>(k)] = w;
        sum += w;
    }
    double acc = 0.0;
    for (int32_t k = 0; k < n_tiers_; ++k) {
        pmf_[static_cast<size_t>(k)] /= sum;
        acc += pmf_[static_cast<size_t>(k)];
        cdf_[static_cast<size_t>(k)] = acc;
    }
    cdf_[static_cast<size_t>(n_tiers_ - 1)] = 1.0;
}

int32_t ZipfSampler::sample_title(Xoshiro256pp& rng) const {
    double u = rng.uniform_01();
    for (int32_t k = 0; k < n_tiers_; ++k) {
        if (u <= cdf_[static_cast<size_t>(k)]) {
            return k;
        }
    }
    return n_tiers_ - 1;
}

double ZipfSampler::weight(int32_t tier) const {
    if (tier < 0 || tier >= n_tiers_) return 0.0;
    return pmf_[static_cast<size_t>(tier)];
}

double det_exp(double x) {
    if (x < -40.0) return 0.0;
    if (x > 40.0) x = 40.0;
    // Range reduction: x = k * ln2 + r, |r| <= ln2/2
    constexpr double LN2 = 0.69314718055994530942;
    constexpr double INV_LN2 = 1.44269504088896340736;
    int k = static_cast<int>(x * INV_LN2 + (x >= 0.0 ? 0.5 : -0.5));
    double r = x - static_cast<double>(k) * LN2;

    double term = 1.0;
    double sum = 1.0;
    for (int i = 1; i <= 14; ++i) {
        term *= r / static_cast<double>(i);
        sum += term;
    }
    if (k > 0) {
        for (int i = 0; i < k; ++i) sum *= 2.0;
    } else if (k < 0) {
        for (int i = 0; i < -k; ++i) sum *= 0.5;
    }
    return sum;
}

double det_log(double x) {
    if (x <= 0.0) return -1e9;
    constexpr double LN2 = 0.69314718055994530942;
    int k = 0;
    double m = x;
    while (m >= 2.0) {
        m *= 0.5;
        ++k;
    }
    while (m < 1.0) {
        m *= 2.0;
        --k;
    }
    // Transform m in [1, 2) via y = (m - 1) / (m + 1)
    double y = (m - 1.0) / (m + 1.0);
    double y2 = y * y;
    double term = y;
    double sum = 0.0;
    for (int i = 1; i <= 19; i += 2) {
        sum += term / static_cast<double>(i);
        term *= y2;
    }
    return 2.0 * sum + static_cast<double>(k) * LN2;
}

double det_sqrt(double x) {
    if (x <= 0.0) return 0.0;
    double g = (x >= 1.0) ? x * 0.5 : 1.0;
    for (int i = 0; i < 24; ++i) {
        g = 0.5 * (g + x / g);
    }
    return g;
}

double det_pow(double base, double exp_val) {
    if (base <= 0.0) return 0.0;
    if (exp_val == 0.0) return 1.0;
    return det_exp(exp_val * det_log(base));
}

uint64_t pair_mix_hash(int32_t i, int32_t j, int32_t scenario_id) {
    uint64_t z = (static_cast<uint64_t>(static_cast<uint32_t>(i)) << 42) ^
                 (static_cast<uint64_t>(static_cast<uint32_t>(j)) << 21) ^
                 static_cast<uint64_t>(static_cast<uint32_t>(scenario_id));
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

uint64_t fnv1a_bytes(const void* data, size_t len, uint64_t seed) {
    const auto* p = static_cast<const uint8_t*>(data);
    uint64_t h = seed;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(p[i]);
        h *= FNV1A_PRIME;
    }
    return h;
}

uint64_t fnv1a_str(std::string_view sv, uint64_t seed) {
    return fnv1a_bytes(sv.data(), sv.size(), seed);
}

std::string hex_u64(uint64_t v) {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(v));
    return std::string(buf);
}

} // namespace stoa
