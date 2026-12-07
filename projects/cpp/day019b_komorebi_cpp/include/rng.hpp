#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace komorebi {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) : state(seed) {}
    uint64_t NextU64();
};

struct Xoshiro256Pp {
    uint64_t s[4]{};
    explicit Xoshiro256Pp(uint64_t seed);
    uint64_t NextU64();
    double NextF64();
    double NextNormal();
    uint32_t SamplePoisson(double lambda);
    double SampleGamma(double shape, double scale);
    double SampleBeta(double alpha, double beta);
    double SampleWeibull(double shape, double scale);
    size_t SampleCategorical(const std::vector<double>& weights);
};

uint64_t Fnv1a64(const void* data, size_t len);
std::string Fnv1aHex(const std::string& data);
uint64_t HashPairNoise(uint32_t i, uint32_t j, uint32_t scenario_id);
std::string FmtF64_6(double v);
std::string FmtF64_4(double v);

}  // namespace komorebi
