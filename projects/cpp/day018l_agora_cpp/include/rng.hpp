#pragma once
#include <cstdint>
#include <string>

namespace agora {

inline constexpr uint64_t kFnvOffsetBasis = 14695981039346656037ULL;
inline constexpr uint64_t kFnvPrime = 1099511628211ULL;

class Fnv1a {
public:
    Fnv1a() : hash_(kFnvOffsetBasis) {}
    void UpdateBytes(const char* data, std::size_t len);
    void UpdateString(const std::string& s);
    void UpdateU64(uint64_t v);
    uint64_t Finish() const { return hash_; }
    std::string Hex() const;
private:
    uint64_t hash_;
};

class SplitMix64 {
public:
    explicit SplitMix64(uint64_t seed) : state_(seed) {}
    uint64_t NextU64();
private:
    uint64_t state_;
};

class Xoshiro256Pp {
public:
    explicit Xoshiro256Pp(uint64_t seed);
    uint64_t NextU64();
    double NextF64();
    double NextNormal();
    int64_t SamplePoisson(double lambda);
    double SampleGammaApprox(double shape, double scale);
    double SampleBetaApprox(double alpha, double beta);
    double SampleWeibull(double shape, double scale);
    int SampleCategorical(double p0, double p1);
private:
    uint64_t s_[4];
};

double PairHashNoise(std::size_t i, std::size_t j, std::size_t scenario_id);
void FormatDouble(double val, int decimals, std::string& out);

} // namespace agora
