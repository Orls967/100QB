#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace catasto {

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

double Xoshiro256PP::uniform_range(double lo, double hi) {
    return lo + (hi - lo) * uniform_u01();
}

double Xoshiro256PP::normal01() {
    double u1 = uniform_u01();
    if (u1 < 1e-12) u1 = 1e-12;
    double u2 = uniform_u01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 6.28318530717958647692 * u2;
    return r * std::cos(theta);
}

double Xoshiro256PP::lognormal(double mu, double sigma) {
    return std::exp(mu + sigma * normal01());
}

double Xoshiro256PP::exponential(double rate) {
    double u = uniform_u01();
    if (u < 1e-12) u = 1e-12;
    return -std::log(u) / rate;
}

double Xoshiro256PP::gamma(double shape, double scale) {
    if (shape < 1.0) {
        double u = uniform_u01();
        if (u < 1e-12) u = 1e-12;
        return gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (int iter = 0; iter < 1000; ++iter) {
        double x = 0.0;
        double v = 0.0;
        do {
            x = normal01();
            v = 1.0 + c * x;
        } while (v <= 0.0);
        v = v * v * v;
        double u = uniform_u01();
        if (u < 1.0 - 0.0331 * x * x * x * x) {
            return d * v * scale;
        }
        if (std::log(u < 1e-12 ? 1e-12 : u) < 0.5 * x * x + d * (1.0 - v + std::log(v))) {
            return d * v * scale;
        }
    }
    return d * scale;
}

double Xoshiro256PP::beta(double alpha, double beta_p) {
    const double x = gamma(alpha, 1.0);
    const double y = gamma(beta_p, 1.0);
    const double sum = x + y;
    if (sum <= 0.0) return 0.5;
    return x / sum;
}

double Xoshiro256PP::weibull(double shape, double scale) {
    double u = uniform_u01();
    if (u < 1e-12) u = 1e-12;
    return scale * std::pow(-std::log(u), 1.0 / shape);
}

double Xoshiro256PP::lomax(double alpha, double scale) {
    double u = uniform_u01();
    if (u < 1e-12) u = 1e-12;
    return scale * (std::pow(u, -1.0 / alpha) - 1.0);
}

int Xoshiro256PP::poisson(double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        double val = lambda + std::sqrt(lambda) * normal01();
        return val < 0.0 ? 0 : static_cast<int>(std::llround(val));
    }
    const double l = std::exp(-lambda);
    int k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= uniform_u01();
    } while (p > l && k < 200);
    return k - 1;
}

int Xoshiro256PP::categorical(const double* probs, int n) {
    double u = uniform_u01();
    double acc = 0.0;
    for (int i = 0; i < n; ++i) {
        acc += probs[i];
        if (u <= acc) return i;
    }
    return n - 1;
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

uint64_t hash_pair_u64(uint32_t i, uint32_t j, uint32_t scenario_id) {
    uint64_t z = (static_cast<uint64_t>(i) << 42) ^
                 (static_cast<uint64_t>(j) << 21) ^
                 static_cast<uint64_t>(scenario_id);
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

double pair_hash_noise(uint32_t i, uint32_t j, uint32_t scenario_id) {
    const uint64_t h = hash_pair_u64(i, j, scenario_id);
    const double u = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
    return (u - 0.5) * 0.2;
}

#if defined(__clang__) || defined(__GNUC__)
__attribute__((noinline))
#endif
double mul_no_fma(double a, double b, double c) {
    volatile double prod = a * b;
    return prod + c;
}

std::string fmt_fixed(double v, int decimals) {
    if (!std::isfinite(v)) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
    std::string out(buf);
    if (out == "-0" || out == "-0.0" || out == "-0.00" || out == "-0.0000" || out == "-0.000000") {
        if (decimals == 0) return "0";
        out.erase(0, 1);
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

}  // namespace catasto
