#include "rng.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace agora {

void Fnv1a::UpdateBytes(const char* data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        hash_ ^= static_cast<uint64_t>(static_cast<unsigned char>(data[i]));
        hash_ *= kFnvPrime;
    }
}

void Fnv1a::UpdateString(const std::string& s) {
    UpdateBytes(s.data(), s.size());
}

void Fnv1a::UpdateU64(uint64_t v) {
    char buf[8];
    for (int i = 0; i < 8; ++i) {
        buf[i] = static_cast<char>((v >> (i * 8)) & 0xffULL);
    }
    UpdateBytes(buf, 8);
}

std::string Fnv1a::Hex() const {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(hash_));
    return std::string(buf);
}

uint64_t SplitMix64::NextU64() {
    state_ += 0x9e3779b97f4a7c15ULL;
    uint64_t z = state_;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline uint64_t Rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

Xoshiro256Pp::Xoshiro256Pp(uint64_t seed) {
    SplitMix64 sm(seed ^ 0x4b1d9c3a7e820f13ULL);
    s_[0] = sm.NextU64();
    s_[1] = sm.NextU64();
    s_[2] = sm.NextU64();
    s_[3] = sm.NextU64();
}

uint64_t Xoshiro256Pp::NextU64() {
    const uint64_t res = Rotl64(s_[0] + s_[3], 23) + s_[0];
    const uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = Rotl64(s_[3], 45);
    return res;
}

double Xoshiro256Pp::NextF64() {
    const uint64_t v = NextU64() >> 11;
    return static_cast<double>(v) * (1.0 / static_cast<double>(1ULL << 53));
}

double Xoshiro256Pp::NextNormal() {
    const double u1 = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
    const double u2 = NextF64();
    const double r = std::sqrt(-2.0 * std::log(u1));
    return r * std::cos(2.0 * 3.14159265358979323846 * u2);
}

int64_t Xoshiro256Pp::SamplePoisson(double lambda) {
    if (lambda <= 0.0) {
        return 0;
    }
    if (lambda < 24.0) {
        const double l = std::exp(-lambda);
        int64_t k = 0;
        double p = 1.0;
        while (true) {
            ++k;
            p *= std::max(NextF64(), 1e-15);
            if (p <= l) {
                return k - 1;
            }
        }
    }
    const double z = NextNormal();
    return static_cast<int64_t>(std::max(0.0, std::round(lambda + std::sqrt(lambda) * z)));
}

double Xoshiro256Pp::SampleGammaApprox(double shape, double scale) {
    const double mean = shape * scale;
    const double sd = std::sqrt(shape) * scale;
    return std::max(0.1, mean + sd * NextNormal());
}

double Xoshiro256Pp::SampleBetaApprox(double alpha, double beta) {
    const double sum = alpha + beta;
    const double mean = alpha / sum;
    const double var = (alpha * beta) / (sum * sum * (sum + 1.0));
    return std::clamp(mean + std::sqrt(var) * NextNormal(), 0.01, 0.99);
}

double Xoshiro256Pp::SampleWeibull(double shape, double scale) {
    const double u = std::clamp(NextF64(), 1e-12, 1.0 - 1e-12);
    return scale * std::pow(-std::log(1.0 - u), 1.0 / shape);
}

int Xoshiro256Pp::SampleCategorical(double p0, double p1) {
    const double u = NextF64();
    if (u < p0) {
        return 0;
    }
    if (u < p0 + p1) {
        return 1;
    }
    return 2;
}

double PairHashNoise(std::size_t i, std::size_t j, std::size_t scenario_id) {
    uint64_t x = static_cast<uint64_t>(i) * 0x9e3779b97f4a7c15ULL
        ^ static_cast<uint64_t>(j) * 0xbf58476d1ce4e5b9ULL
        ^ static_cast<uint64_t>(scenario_id) * 0x94d049bb133111ebULL;
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    const double unit = static_cast<double>(x >> 11) * (1.0 / static_cast<double>(1ULL << 53));
    return unit * 2.0 - 1.0;
}

void FormatDouble(double val, int decimals, std::string& out) {
    const double clean = (std::abs(val) < 1e-12) ? 0.0 : val;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", decimals, clean);
    out.append(buf);
}

} // namespace agora
