#include "rng.hpp"

#include <cmath>
#include <cstdio>

namespace annona::rng {

namespace {
inline uint64_t rotl64(uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}
constexpr double kTwoPi = 6.28318530717958647692;
} // namespace

void FNV1a::write_bytes(const char* data, std::size_t len) noexcept {
    uint64_t h = state_;
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint8_t>(data[i]);
        h *= kFNV1aPrime;
    }
    state_ = h;
}

void FNV1a::write_string(const std::string& s) noexcept {
    write_bytes(s.data(), s.size());
}

std::string FNV1a::hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(state_));
    return std::string(buf, 16);
}

uint64_t hash_bytes(const char* data, std::size_t len) noexcept {
    FNV1a h;
    h.write_bytes(data, len);
    return h.sum64();
}

uint64_t splitmix64_step(uint64_t& state) noexcept {
    state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

uint64_t splitmix64_hash(uint64_t x) noexcept {
    uint64_t s = x;
    return splitmix64_step(s);
}

double pair_noise(uint64_t i, uint64_t j, uint64_t scenario) noexcept {
    uint64_t key = ((i + 1ULL) * 0x9e3779b97f4a7c15ULL) ^
                   ((j + 1ULL) * 0xbf58476d1ce4e5b9ULL) ^
                   ((scenario + 1ULL) * 0x94d049bb133111ebULL);
    uint64_t h = splitmix64_hash(key);
    double u = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
    return u * 2.0 - 1.0;
}

Xoshiro256pp::Xoshiro256pp(uint64_t seed) noexcept {
    uint64_t sm = seed ^ 0x517cc1b727220a95ULL;
    for (int i = 0; i < 4; ++i) {
        s_[i] = splitmix64_step(sm);
    }
}

uint64_t Xoshiro256pp::next_u64() noexcept {
    const uint64_t res = rotl64(s_[0] + s_[3], 23) + s_[0];
    const uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl64(s_[3], 45);
    return res;
}

double Xoshiro256pp::next_double() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
}

double Xoshiro256pp::next_normal() noexcept {
    double u1 = next_double();
    if (u1 < 1e-12) {
        u1 = 1e-12;
    }
    double u2 = next_double();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(kTwoPi * u2);
}

int Xoshiro256pp::poisson(double lambda) noexcept {
    if (lambda <= 0.0) {
        return 0;
    }
    if (lambda < 30.0) {
        double l = std::exp(-lambda);
        int k = 0;
        double p = 1.0;
        for (;;) {
            ++k;
            p *= next_double();
            if (p <= l) {
                return k - 1;
            }
        }
    }
    double val = lambda + std::sqrt(lambda) * next_normal() + 0.5;
    if (val < 0.0) {
        return 0;
    }
    return static_cast<int>(val);
}

double Xoshiro256pp::gamma(double shape, double scale) noexcept {
    if (shape <= 0.0 || scale <= 0.0) {
        return 0.0;
    }
    if (shape < 1.0) {
        double u = next_double();
        if (u < 1e-12) {
            u = 1e-12;
        }
        return gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    double d = shape - 1.0 / 3.0;
    double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        double x = next_normal();
        double v = 1.0 + c * x;
        if (v <= 0.0) {
            continue;
        }
        v = v * v * v;
        double u = next_double();
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) {
            return d * v * scale;
        }
        if (std::log(u) < 0.5 * x * x + d * (1.0 - v + std::log(v))) {
            return d * v * scale;
        }
    }
}

double Xoshiro256pp::beta(double alpha, double beta_p) noexcept {
    double x = gamma(alpha, 1.0);
    double y = gamma(beta_p, 1.0);
    if (x + y <= 0.0) {
        return 0.5;
    }
    return x / (x + y);
}

double Xoshiro256pp::weibull(double shape, double scale) noexcept {
    double u = next_double();
    if (u < 1e-12) {
        u = 1e-12;
    }
    return scale * std::pow(-std::log(u), 1.0 / shape);
}

double Xoshiro256pp::lognormal(double mu, double sigma) noexcept {
    return std::exp(mu + sigma * next_normal());
}

int Xoshiro256pp::categorical(const double* weights, int count) noexcept {
    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) {
            sum += weights[i];
        }
    }
    if (sum <= 0.0) {
        return 0;
    }
    double u = next_double() * sum;
    double acc = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) {
            acc += weights[i];
            if (u <= acc) {
                return i;
            }
        }
    }
    return count - 1;
}

} // namespace annona::rng
