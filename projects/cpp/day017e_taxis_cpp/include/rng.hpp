#pragma once

#include <cstdint>
#include <string>

namespace taxis {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t s = 0) : state(s) {}
    uint64_t next();
};

struct Xoshiro256PP {
    uint64_t s[4]{};
    explicit Xoshiro256PP(uint64_t seed = 0);
    uint64_t next();
    double uniform01();
    int intn(int n);
    double normal();
    int64_t poisson(double lambda);
    double log_normal(double mu, double sigma);
    double beta(double alpha, double beta_p);
    int categorical(const double* weights, int count);

private:
    double gamma_simple(double shape);
};

uint64_t pair_hash(uint32_t sc_id, uint16_t i, uint16_t j);
uint64_t fnv1a_update(uint64_t h, const char* data, size_t len);
std::string fnv1a_hex(uint64_t h);
void append_fixed(std::string& out, double val, int decimals);
void append_i64(std::string& out, int64_t val);

} // namespace taxis
