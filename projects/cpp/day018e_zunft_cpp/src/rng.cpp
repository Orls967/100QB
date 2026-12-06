#include "rng.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace zunft {

namespace {
constexpr double PI = 3.14159265358979323846;

inline std::uint64_t rotl(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}
} // namespace

std::uint64_t splitmix64_hash(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

std::uint64_t hash_bytes(const void* data, std::size_t len) {
    Fnv1a h;
    h.write_bytes(data, len);
    return h.finish();
}

void Fnv1a::write_bytes(const void* data, std::size_t len) {
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        state_ ^= static_cast<std::uint64_t>(bytes[i]);
        state_ *= 1099511628211ULL;
    }
}

void Fnv1a::write_str(const std::string& s) {
    write_bytes(s.data(), s.size());
}

std::uint64_t Fnv1a::finish() const {
    return state_;
}

std::string Fnv1a::hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(state_));
    return std::string(buf);
}

Xoshiro256Pp::Xoshiro256Pp(std::uint64_t seed) {
    std::uint64_t z = seed;
    for (int i = 0; i < 4; ++i) {
        z = splitmix64_hash(z);
        s_[i] = z;
    }
}

std::uint64_t Xoshiro256Pp::next_u64() {
    const std::uint64_t res = rotl(s_[0] + s_[3], 23) + s_[0];
    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return res;
}

double Xoshiro256Pp::next_f64() {
    const std::uint64_t v = next_u64() >> 11;
    return static_cast<double>(v) * (1.0 / 9007199254740992.0);
}

double Xoshiro256Pp::next_normal() {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    const double u1 = std::max(1e-12, next_f64());
    const double u2 = next_f64();
    const double mag = std::sqrt(-2.0 * std::log(u1));
    spare_ = mag * std::sin(2.0 * PI * u2);
    has_spare_ = true;
    return mag * std::cos(2.0 * PI * u2);
}

double Xoshiro256Pp::next_gamma(double shape, double scale) {
    if (shape <= 0.0 || scale <= 0.0) {
        return 0.0;
    }
    if (shape < 1.0) {
        const double u = std::max(1e-12, next_f64());
        return next_gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    while (true) {
        const double x = next_normal();
        const double v = 1.0 + c * x;
        if (v <= 0.0) continue;
        const double v3 = v * v * v;
        const double u = next_f64();
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) {
            return d * v3 * scale;
        }
        if (std::log(std::max(1e-12, u)) < 0.5 * x * x + d * (1.0 - v3 + std::log(v3))) {
            return d * v3 * scale;
        }
    }
}

double Xoshiro256Pp::next_beta(double alpha, double beta) {
    const double x = next_gamma(alpha, 1.0);
    const double y = next_gamma(beta, 1.0);
    const double sum = x + y;
    return sum > 1e-15 ? x / sum : 0.5;
}

double Xoshiro256Pp::next_weibull(double shape, double scale) {
    if (shape <= 0.0 || scale <= 0.0) {
        return 0.0;
    }
    const double u = std::max(1e-12, 1.0 - next_f64());
    return scale * std::pow(-std::log(u), 1.0 / shape);
}

std::uint64_t Xoshiro256Pp::next_poisson(double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        const double approx = lambda + std::sqrt(lambda) * next_normal();
        return static_cast<std::uint64_t>(std::max(0.0, std::llround(approx) * 1.0));
    }
    const double l = std::exp(-lambda);
    std::uint64_t k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= next_f64();
    } while (p > l);
    return k - 1;
}

std::size_t Xoshiro256Pp::next_categorical(const std::vector<double>& probs) {
    double total = 0.0;
    for (double p : probs) total += std::max(0.0, p);
    if (total <= 0.0) return 0;
    const double target = next_f64() * total;
    double accum = 0.0;
    for (std::size_t i = 0; i < probs.size(); ++i) {
        accum += std::max(0.0, probs[i]);
        if (target <= accum) return i;
    }
    return probs.empty() ? 0 : probs.size() - 1;
}

double pair_noise(std::size_t i, std::size_t j, std::size_t scenario_id) {
    const std::uint64_t h = splitmix64_hash(
        (static_cast<std::uint64_t>(i) * 0x9E3779B97F4A7C15ULL) ^
        (static_cast<std::uint64_t>(j) * 0xBF58476D1CE4E5B9ULL) ^
        (static_cast<std::uint64_t>(scenario_id) * 0x94D049BB133111EBULL));
    return static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
}

} // namespace zunft
