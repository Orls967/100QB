#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace clepsydra {

void Fnv1a::update_bytes(const void* data, std::size_t len) {
    const auto* p = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        state ^= static_cast<std::uint64_t>(p[i]);
        state *= FNV1A_PRIME;
    }
}

void Fnv1a::update_str(const std::string& s) {
    update_bytes(s.data(), s.size());
}

void Fnv1a::update_u64(std::uint64_t v) {
    unsigned char buf[8];
    for (int i = 0; i < 8; ++i) {
        buf[i] = static_cast<unsigned char>((v >> (i * 8)) & 0xFFU);
    }
    update_bytes(buf, 8);
}

std::string Fnv1a::hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(state));
    return std::string(buf);
}

std::uint64_t SplitMix64::next_u64() {
    state += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline std::uint64_t rotl64(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

Xoshiro256Pp::Xoshiro256Pp(std::uint64_t seed) {
    SplitMix64 sm(seed ^ 0x434C455053594452ULL);
    s[0] = sm.next_u64();
    s[1] = sm.next_u64();
    s[2] = sm.next_u64();
    s[3] = sm.next_u64();
}

std::uint64_t Xoshiro256Pp::next_u64() {
    const std::uint64_t res = rotl64(s[0] + s[3], 23) + s[0];
    const std::uint64_t t = s[1] << 17;

    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];

    s[2] ^= t;
    s[3] = rotl64(s[3], 45);
    return res;
}

double Xoshiro256Pp::next_f64() {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
}

double Xoshiro256Pp::next_open01() {
    const double u = next_f64();
    if (u < 1e-12) return 1e-12;
    if (u > 1.0 - 1e-12) return 1.0 - 1e-12;
    return u;
}

double Xoshiro256Pp::normal(double mean, double std_dev) {
    if (has_spare) {
        has_spare = false;
        return mean + std_dev * spare;
    }
    const double u1 = next_open01();
    const double u2 = next_f64();
    const double mag = std::sqrt(-2.0 * std::log(u1));
    const double ang = 6.28318530717958647692 * u2;
    spare = mag * std::sin(ang);
    has_spare = true;
    return mean + std_dev * (mag * std::cos(ang));
}

double Xoshiro256Pp::lognormal(double mu, double sigma) {
    return std::exp(normal(mu, sigma));
}

double Xoshiro256Pp::gamma(double shape, double scale) {
    if (shape < 1.0) {
        const double u = next_open01();
        return gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - (1.0 / 3.0);
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (int it = 0; it < 64; ++it) {
        const double x = normal(0.0, 1.0);
        const double vb = 1.0 + c * x;
        if (vb <= 0.0) continue;
        const double v = vb * vb * vb;
        const double u = next_open01();
        const double x2 = x * x;
        if (u < 1.0 - 0.0331 * x2 * x2) return d * v * scale;
        if (std::log(u) < 0.5 * x2 + d * (1.0 - v + std::log(v))) return d * v * scale;
    }
    return d * scale;
}

double Xoshiro256Pp::beta(double alpha, double beta_p) {
    const double x = gamma(alpha, 1.0);
    const double y = gamma(beta_p, 1.0);
    const double sum = x + y;
    return sum > 0.0 ? (x / sum) : 0.5;
}

double Xoshiro256Pp::weibull(double shape, double scale) {
    const double u = next_open01();
    return scale * std::pow(-std::log(u), 1.0 / shape);
}

int Xoshiro256Pp::poisson(double lambda) {
    if (lambda <= 0.0) return 0;
    const double l = std::exp(-lambda);
    int k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= next_f64();
    } while (p > l && k < 2000);
    return k - 1;
}

std::size_t Xoshiro256Pp::categorical(const double* weights, std::size_t n) {
    double total = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (weights[i] > 0.0) total += weights[i];
    }
    if (total <= 0.0) return 0;
    double r = next_f64() * total;
    for (std::size_t i = 0; i < n; ++i) {
        if (weights[i] > 0.0) {
            if (r <= weights[i]) return i;
            r -= weights[i];
        }
    }
    return n > 0 ? (n - 1) : 0;
}

double pair_hash_noise(std::size_t i, std::size_t j, std::size_t scenario_id) {
    std::uint64_t x = static_cast<std::uint64_t>(i) * 0x9E3779B97F4A7C15ULL
                    ^ static_cast<std::uint64_t>(j) * 0xBF58476D1CE4E5B9ULL
                    ^ static_cast<std::uint64_t>(scenario_id) * 0x94D049BB133111EBULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x ^= (x >> 31);
    const double unit = static_cast<double>(x >> 11) * (1.0 / 9007199254740992.0);
    return (unit - 0.5) * 2.0;
}

void append_f64(std::string& out, double val, int decimals) {
    const double clean = (std::abs(val) < 0.5e-9) ? 0.0 : val;
    double scale = 1.0;
    for (int d = 0; d < decimals; ++d) scale *= 10.0;
    const double rounded = std::round(clean * scale);
    if (rounded == 0.0) {
        out.push_back('0');
        if (decimals > 0) {
            out.push_back('.');
            for (int d = 0; d < decimals; ++d) out.push_back('0');
        }
        return;
    }
    if (rounded < 0.0) out.push_back('-');
    const auto abs_scaled = static_cast<std::uint64_t>(std::abs(rounded));
    const auto int_scale = static_cast<std::uint64_t>(scale);
    const std::uint64_t ip = abs_scaled / int_scale;
    const std::uint64_t fp = abs_scaled % int_scale;
    char buf[32];
    const int n = std::snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(ip));
    out.append(buf, static_cast<std::size_t>(n));
    if (decimals > 0) {
        out.push_back('.');
        char fbuf[16];
        std::snprintf(fbuf, sizeof(fbuf), "%0*llu", decimals, static_cast<unsigned long long>(fp));
        out.append(fbuf, static_cast<std::size_t>(decimals));
    }
}

} // namespace clepsydra
