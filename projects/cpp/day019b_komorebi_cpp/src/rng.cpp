#include "rng.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace komorebi {

uint64_t SplitMix64::NextU64() {
    state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Xoshiro256Pp::Xoshiro256Pp(uint64_t seed) {
    SplitMix64 sm(seed ^ 0x4b4f4d4f52454249ULL);
    s[0] = sm.NextU64();
    s[1] = sm.NextU64();
    s[2] = sm.NextU64();
    s[3] = sm.NextU64();
}

static inline uint64_t Rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t Xoshiro256Pp::NextU64() {
    const uint64_t result = Rotl64(s[0] + s[3], 23) + s[0];
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = Rotl64(s[3], 45);
    return result;
}

double Xoshiro256Pp::NextF64() {
    const uint64_t v = NextU64() >> 11;
    return static_cast<double>(v) * (1.0 / 9007199254740992.0);
}

double Xoshiro256Pp::NextNormal() {
    const double u1 = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
    const double u2 = NextF64();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 6.28318530717958647692 * u2;
    return r * std::cos(theta);
}

uint32_t Xoshiro256Pp::SamplePoisson(double lambda) {
    if (lambda <= 0.0) {
        return 0;
    }
    if (lambda < 25.0) {
        const double l = std::exp(-lambda);
        uint32_t k = 0;
        double p = 1.0;
        for (;;) {
            ++k;
            p *= std::max(NextF64(), 1e-15);
            if (p <= l) {
                return k - 1;
            }
        }
    }
    const double z = NextNormal();
    const double val = std::floor(lambda + std::sqrt(lambda) * z + 0.5);
    return val < 0.0 ? 0U : static_cast<uint32_t>(val);
}

double Xoshiro256Pp::SampleGamma(double shape, double scale) {
    if (shape <= 0.0 || scale <= 0.0) {
        return 0.0;
    }
    if (shape < 1.0) {
        const double u = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
        return SampleGamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        const double x = NextNormal();
        const double v_base = 1.0 + c * x;
        if (v_base <= 0.0) {
            continue;
        }
        const double v = v_base * v_base * v_base;
        const double u = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
        const double x2 = x * x;
        if (u < 1.0 - 0.0331 * x2 * x2) {
            return d * v * scale;
        }
        if (std::log(u) < 0.5 * x2 + d * (1.0 - v + std::log(v))) {
            return d * v * scale;
        }
    }
}

double Xoshiro256Pp::SampleBeta(double alpha, double beta) {
    const double ga = SampleGamma(alpha, 1.0);
    const double gb = SampleGamma(beta, 1.0);
    const double sum = ga + gb;
    if (sum <= 0.0) {
        return 0.5;
    }
    return std::clamp(ga / sum, 0.0, 1.0);
}

double Xoshiro256Pp::SampleWeibull(double shape, double scale) {
    const double u = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
    return scale * std::pow(-std::log(u), 1.0 / std::max(shape, 0.1));
}

size_t Xoshiro256Pp::SampleCategorical(const std::vector<double>& weights) {
    double total = 0.0;
    for (double w : weights) {
        total += w;
    }
    if (total <= 0.0 || weights.empty()) {
        return 0;
    }
    double r = NextF64() * total;
    for (size_t i = 0; i < weights.size(); ++i) {
        if (r <= weights[i]) {
            return i;
        }
        r -= weights[i];
    }
    return weights.size() - 1;
}

uint64_t Fnv1a64(const void* data, size_t len) {
    const auto* ptr = static_cast<const uint8_t*>(data);
    uint64_t h = 0xcbf29ce484222325ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(ptr[i]);
        h *= 0x0100000001b3ULL;
    }
    return h;
}

std::string Fnv1aHex(const std::string& data) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(Fnv1a64(data.data(), data.size())));
    return std::string(buf);
}

uint64_t HashPairNoise(uint32_t i, uint32_t j, uint32_t scenario_id) {
    uint64_t x = (static_cast<uint64_t>(i) << 32) ^ static_cast<uint64_t>(j);
    x ^= static_cast<uint64_t>(scenario_id) * 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

std::string FmtF64_6(double v) {
    const double clean = (std::abs(v) < 5e-7) ? 0.0 : v;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6f", clean);
    return std::string(buf);
}

std::string FmtF64_4(double v) {
    const double clean = (std::abs(v) < 5e-5) ? 0.0 : v;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4f", clean);
    return std::string(buf);
}

}  // namespace komorebi
