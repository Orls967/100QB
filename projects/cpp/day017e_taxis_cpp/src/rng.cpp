#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace taxis {

namespace {
constexpr double kPi = 3.14159265358979323846;

inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}
} // namespace

uint64_t SplitMix64::next() {
    state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = state;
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
    if ((s[0] | s[1] | s[2] | s[3]) == 0ULL) {
        s[0] = 0x9e3779b97f4a7c15ULL;
    }
}

uint64_t Xoshiro256PP::next() {
    const uint64_t res = rotl64(s[0] + s[3], 23) + s[0];
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl64(s[3], 45);
    return res;
}

double Xoshiro256PP::uniform01() {
    return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
}

int Xoshiro256PP::intn(int n) {
    if (n <= 1) return 0;
    return static_cast<int>(next() % static_cast<uint64_t>(n));
}

double Xoshiro256PP::normal() {
    double u1 = uniform01();
    if (u1 < 1e-12) u1 = 1e-12;
    const double u2 = uniform01();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * kPi * u2);
}

int64_t Xoshiro256PP::poisson(double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        const double v = lambda + std::sqrt(lambda) * normal();
        return v < 0.0 ? 0 : static_cast<int64_t>(std::llround(v));
    }
    const double l = std::exp(-lambda);
    int64_t k = 0;
    double p = 1.0;
    for (;;) {
        ++k;
        p *= uniform01();
        if (p <= l) return k - 1;
    }
}

double Xoshiro256PP::log_normal(double mu, double sigma) {
    return std::exp(mu + sigma * normal());
}

double Xoshiro256PP::gamma_simple(double shape) {
    if (shape < 1.0) {
        double u = uniform01();
        if (u < 1e-12) u = 1e-12;
        return gamma_simple(shape + 1.0) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        const double z = normal();
        double v = 1.0 + c * z;
        if (v <= 0.0) continue;
        v = v * v * v;
        const double u = uniform01();
        if (u < 1.0 - 0.0331 * z * z * z * z) return d * v;
        if (std::log(u) < 0.5 * z * z + d * (1.0 - v + std::log(v))) return d * v;
    }
}

double Xoshiro256PP::beta(double alpha, double beta_p) {
    const double g1 = gamma_simple(alpha);
    const double g2 = gamma_simple(beta_p);
    const double sum = g1 + g2;
    return sum > 0.0 ? (g1 / sum) : 0.5;
}

int Xoshiro256PP::categorical(const double* weights, int count) {
    double total = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) total += weights[i];
    }
    if (total <= 0.0) return 0;
    const double r = uniform01() * total;
    double acc = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) {
            acc += weights[i];
            if (r <= acc) return i;
        }
    }
    return count - 1;
}

uint64_t pair_hash(uint32_t sc_id, uint16_t i, uint16_t j) {
    uint64_t k = (static_cast<uint64_t>(sc_id) << 32) |
                 (static_cast<uint64_t>(i) << 16) |
                 static_cast<uint64_t>(j);
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdULL;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ULL;
    k ^= k >> 33;
    return k;
}

uint64_t fnv1a_update(uint64_t h, const char* data, size_t len) {
    constexpr uint64_t kPrime = 1099511628211ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint8_t>(data[i]);
        h *= kPrime;
    }
    return h;
}

std::string fnv1a_hex(uint64_t h) {
    char buf[20];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(h));
    return std::string(buf);
}

void append_fixed(std::string& out, double val, int decimals) {
    char fmt[16];
    std::snprintf(fmt, sizeof(fmt), "%%.%df", decimals);
    char buf[64];
    const int n = std::snprintf(buf, sizeof(buf), fmt, val);
    if (n > 0) out.append(buf, static_cast<size_t>(n));
}

void append_i64(std::string& out, int64_t val) {
    char buf[32];
    const int n = std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(val));
    if (n > 0) out.append(buf, static_cast<size_t>(n));
}

} // namespace taxis
