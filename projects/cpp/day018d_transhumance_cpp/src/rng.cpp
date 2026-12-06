#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace transhumance {

void Fnv1a::write_bytes(const void* data, std::size_t len) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    std::uint64_t h = state_;
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<std::uint64_t>(p[i]);
        h *= FNV1A_PRIME;
    }
    state_ = h;
}

void Fnv1a::write_str(const std::string& s) {
    write_bytes(s.data(), s.size());
}

std::string Fnv1a::hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(state_));
    return std::string(buf);
}

std::uint64_t hash_bytes(const void* data, std::size_t len) {
    Fnv1a h;
    h.write_bytes(data, len);
    return h.finish();
}

std::uint64_t splitmix64_step(std::uint64_t& state) {
    state += 0x9e3779b97f4a7c15ULL;
    std::uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

std::uint64_t splitmix64_hash(std::uint64_t x) {
    std::uint64_t s = x;
    return splitmix64_step(s);
}

double pair_noise(std::size_t i, std::size_t j, std::size_t scenario) {
    std::uint64_t key = (static_cast<std::uint64_t>(i) + 1ULL) * 0x9e3779b97f4a7c15ULL
                      ^ (static_cast<std::uint64_t>(j) + 1ULL) * 0xbf58476d1ce4e5b9ULL
                      ^ (static_cast<std::uint64_t>(scenario) + 1ULL) * 0x94d049bb133111ebULL;
    std::uint64_t h = splitmix64_hash(key);
    double u = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
    return (u * 2.0) - 1.0;
}

static inline std::uint64_t rotl64(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

Xoshiro256Pp::Xoshiro256Pp(std::uint64_t seed) {
    std::uint64_t sm = seed ^ 0x243f6a8885a308d3ULL;
    for (int i = 0; i < 4; ++i) {
        s_[i] = splitmix64_step(sm);
    }
    if ((s_[0] | s_[1] | s_[2] | s_[3]) == 0ULL) {
        s_[0] = 0x9e3779b97f4a7c15ULL;
    }
}

std::uint64_t Xoshiro256Pp::next_u64() {
    std::uint64_t res = rotl64(s_[0] + s_[3], 23) + s_[0];
    std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl64(s_[3], 45);
    return res;
}

double Xoshiro256Pp::next_f64() {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
}

double Xoshiro256Pp::next_normal() {
    double u1 = next_f64();
    if (u1 < 1e-12) u1 = 1e-12;
    double u2 = next_f64();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * 3.14159265358979323846 * u2);
}

double Xoshiro256Pp::next_gamma(double alpha) {
    if (alpha <= 0.0) return 0.0;
    if (alpha < 1.0) {
        double u = next_f64();
        if (u < 1e-12) u = 1e-12;
        return next_gamma(alpha + 1.0) * std::pow(u, 1.0 / alpha);
    }
    double d = alpha - (1.0 / 3.0);
    double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        double x = next_normal();
        double v_base = 1.0 + c * x;
        if (v_base <= 0.0) continue;
        double v = v_base * v_base * v_base;
        double u = next_f64();
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) return d * v;
        if (std::log(u) < 0.5 * x * x + d * (1.0 - v + std::log(v))) return d * v;
    }
}

double Xoshiro256Pp::next_beta(double alpha, double beta) {
    double x = next_gamma(alpha);
    double y = next_gamma(beta);
    if (x + y <= 0.0) return 0.5;
    return x / (x + y);
}

std::int64_t Xoshiro256Pp::next_poisson(double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        double z = next_normal();
        double v = std::round(lambda + std::sqrt(lambda) * z);
        return v < 0.0 ? 0 : static_cast<std::int64_t>(v);
    }
    double limit = std::exp(-lambda);
    std::int64_t k = 0;
    double p = 1.0;
    while (p > limit) {
        ++k;
        p *= next_f64();
    }
    return k - 1;
}

std::size_t Xoshiro256Pp::next_categorical(const double* probs, std::size_t n) {
    double u = next_f64();
    double cum = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        cum += probs[i];
        if (u <= cum) return i;
    }
    return n > 0 ? n - 1 : 0;
}

} // namespace transhumance
