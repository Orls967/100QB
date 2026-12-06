#include "rng.hpp"

#include <cmath>
#include <cstring>

namespace gye {

namespace {

inline std::uint64_t rotl(std::uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}

inline std::uint64_t splitmix64_step(std::uint64_t& state) noexcept {
    state += 0x9e3779b97f4a7c15ULL;
    std::uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

} // namespace

std::uint64_t splitmix64_hash(std::uint64_t x) noexcept {
    std::uint64_t s = x + 0x9e3779b97f4a7c15ULL;
    s = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
    s = (s ^ (s >> 27)) * 0x94d049bb133111ebULL;
    return s ^ (s >> 31);
}

double pair_noise(std::size_t i, std::size_t j, std::size_t scenario_id) noexcept {
    const std::uint64_t key =
        (static_cast<std::uint64_t>(i) * 1000003ULL) ^
        (static_cast<std::uint64_t>(j) * 1000033ULL) ^
        (static_cast<std::uint64_t>(scenario_id) * 1000037ULL);
    const std::uint64_t h = splitmix64_hash(key);
    const double u = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
    return (u - 0.5) * 2.0;
}

Rng::Rng(std::uint64_t seed) noexcept {
    std::uint64_t sm = seed;
    s_[0] = splitmix64_step(sm);
    s_[1] = splitmix64_step(sm);
    s_[2] = splitmix64_step(sm);
    s_[3] = splitmix64_step(sm);
    if ((s_[0] | s_[1] | s_[2] | s_[3]) == 0ULL) {
        s_[0] = 0x123456789abcdef0ULL;
    }
}

std::uint64_t Rng::next_u64() noexcept {
    const std::uint64_t result = rotl(s_[0] + s_[3], 23) + s_[0];
    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return result;
}

double Rng::uniform01() noexcept {
    const std::uint64_t v = next_u64() >> 11;
    return static_cast<double>(v) * (1.0 / 9007199254740992.0);
}

double Rng::normal01() noexcept {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    double u1 = uniform01();
    if (u1 < 1e-12) u1 = 1e-12;
    const double u2 = uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 6.28318530717958647692 * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
}

double Rng::gamma(double shape, double scale) noexcept {
    if (shape <= 0.0 || scale <= 0.0) return 0.0;
    if (shape < 1.0) {
        double u = uniform01();
        if (u < 1e-12) u = 1e-12;
        return gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - (1.0 / 3.0);
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        const double x = normal01();
        const double v_base = 1.0 + c * x;
        if (v_base <= 0.0) continue;
        const double v = v_base * v_base * v_base;
        const double u = uniform01();
        const double x2 = x * x;
        if (u < 1.0 - 0.0331 * x2 * x2) return d * v * scale;
        if (std::log(u > 1e-15 ? u : 1e-15) < 0.5 * x2 + d * (1.0 - v + std::log(v))) {
            return d * v * scale;
        }
    }
}

double Rng::beta(double alpha, double beta_p) noexcept {
    const double x = gamma(alpha, 1.0);
    const double y = gamma(beta_p, 1.0);
    const double s = x + y;
    if (s <= 0.0) return 0.5;
    return x / s;
}

double Rng::lognormal(double mu, double sigma) noexcept {
    return std::exp(mu + sigma * normal01());
}

std::size_t Rng::poisson(double lambda) noexcept {
    if (lambda <= 0.0) return 0;
    if (lambda > 35.0) {
        const double approx = lambda + std::sqrt(lambda) * normal01();
        return approx > 0.0 ? static_cast<std::size_t>(approx + 0.5) : 0;
    }
    const double l = std::exp(-lambda);
    std::size_t k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= uniform01();
    } while (p > l && k < 256);
    return k - 1;
}

std::size_t Rng::categorical(const double* probs, std::size_t n) noexcept {
    if (n == 0) return 0;
    double total = 0.0;
    for (std::size_t i = 0; i < n; ++i) total += probs[i];
    if (total <= 0.0) return 0;
    const double u = uniform01() * total;
    double cum = 0.0;
    for (std::size_t i = 0; i + 1 < n; ++i) {
        cum += probs[i];
        if (u <= cum) return i;
    }
    return n - 1;
}

void Fnv1a::write_bytes(const void* data, std::size_t len) noexcept {
    const auto* p = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        h_ ^= static_cast<std::uint64_t>(p[i]);
        h_ *= kPrime;
    }
}

void Fnv1a::write_str(const char* s, std::size_t len) noexcept {
    write_bytes(s, len);
}

void Fnv1a::write_u64(std::uint64_t v) noexcept {
    write_bytes(&v, sizeof(v));
}

void Fnv1a::hex(char out[17]) const noexcept {
    static constexpr char kHex[] = "0123456789abcdef";
    for (int i = 0; i < 16; ++i) {
        const int shift = (15 - i) * 4;
        out[i] = kHex[(h_ >> shift) & 0xFULL];
    }
    out[16] = '\0';
}

} // namespace gye
