#include "rng.hpp"
#include <cmath>
#include <cstdio>

namespace allmend {

namespace {
constexpr double PI_VAL = 3.14159265358979323846;
} // namespace

void FNV1a::write_bytes(const char* data, size_t len) noexcept {
    uint64_t h = state;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint8_t>(data[i]);
        h *= FNV1A_PRIME;
    }
    state = h;
}

void FNV1a::write_str(const std::string& s) noexcept {
    write_bytes(s.data(), s.size());
}

std::string FNV1a::hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(state));
    return std::string(buf, 16);
}

uint64_t fnv1a_bytes(const char* data, size_t len) noexcept {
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
    return splitmix64_step(x);
}

double pair_noise(uint64_t i, uint64_t j, uint64_t scenario_id) noexcept {
    uint64_t key = (i + 1ULL) * 0x9e3779b97f4a7c15ULL
                 ^ (j + 1ULL) * 0xbf58476d1ce4e5b9ULL
                 ^ (scenario_id + 1ULL) * 0x94d049bb133111ebULL;
    uint64_t z = key + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    uint64_t h = z ^ (z >> 31);
    double u = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0);
    return u * 2.0 - 1.0;
}

Xoshiro256pp::Xoshiro256pp(uint64_t seed) noexcept {
    uint64_t sm = seed ^ 0x517cc1b727220a95ULL;
    for (int i = 0; i < 4; ++i) {
        s[i] = splitmix64_step(sm);
    }
}

static inline uint64_t rotl64(uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}

uint64_t Xoshiro256pp::next_u64() noexcept {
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

double Xoshiro256pp::next_double() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
}

double Xoshiro256pp::normal() noexcept {
    double u1 = next_double();
    if (u1 < 1e-12) u1 = 1e-12;
    double u2 = next_double();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * PI_VAL * u2);
}

int Xoshiro256pp::poisson(double lambda) noexcept {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        double v = lambda + std::sqrt(lambda) * normal();
        return v < 0.0 ? 0 : static_cast<int>(std::llround(v));
    }
    const double l = std::exp(-lambda);
    int k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= next_double();
    } while (p > l);
    return k - 1;
}

double Xoshiro256pp::gamma(double shape, double scale) noexcept {
    if (shape <= 0.0 || scale <= 0.0) return 0.0;
    if (shape < 1.0) {
        double u = next_double();
        if (u < 1e-12) u = 1e-12;
        return gamma(shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        const double x = normal();
        const double v = 1.0 + c * x;
        if (v <= 0.0) continue;
        const double v3 = v * v * v;
        const double u = next_double();
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) return d * v3 * scale;
        if (std::log(u) < 0.5 * x * x + d * (1.0 - v3 + std::log(v3))) return d * v3 * scale;
    }
}

double Xoshiro256pp::beta(double alpha, double beta_p) noexcept {
    double x = gamma(alpha, 1.0);
    double y = gamma(beta_p, 1.0);
    if (x + y <= 0.0) return 0.5;
    return x / (x + y);
}

double Xoshiro256pp::weibull(double shape, double scale) noexcept {
    double u = next_double();
    if (u < 1e-12) u = 1e-12;
    return scale * std::pow(-std::log(u), 1.0 / shape);
}

void append_i64(std::string& out, int64_t v) {
    if (v == 0) {
        out.push_back('0');
        return;
    }
    uint64_t uv = 0;
    if (v < 0) {
        out.push_back('-');
        uv = static_cast<uint64_t>(-(v + 1)) + 1ULL;
    } else {
        uv = static_cast<uint64_t>(v);
    }
    char tmp[24];
    int idx = 24;
    while (uv > 0) {
        tmp[--idx] = static_cast<char>('0' + (uv % 10ULL));
        uv /= 10ULL;
    }
    out.append(tmp + idx, static_cast<size_t>(24 - idx));
}

void append_fixed(std::string& out, double v, int decimals) {
    if (!std::isfinite(v)) {
        out.append("0.0");
        return;
    }
    if (v < 0.0) {
        out.push_back('-');
        v = -v;
    }
    double pow10 = 1.0;
    for (int i = 0; i < decimals; ++i) pow10 *= 10.0;
    int64_t scaled = static_cast<int64_t>(std::llround(v * pow10));
    int64_t int_part = scaled / static_cast<int64_t>(pow10);
    int64_t frac_part = scaled % static_cast<int64_t>(pow10);
    append_i64(out, int_part);
    if (decimals <= 0) return;
    out.push_back('.');
    char tmp[16];
    for (int i = decimals - 1; i >= 0; --i) {
        tmp[i] = static_cast<char>('0' + (frac_part % 10));
        frac_part /= 10;
    }
    out.append(tmp, static_cast<size_t>(decimals));
}

} // namespace allmend
