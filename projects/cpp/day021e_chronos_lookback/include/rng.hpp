#ifndef CHRONOS_RNG_HPP
#define CHRONOS_RNG_HPP

#include <cstdint>

namespace chronos {

class SplitMix64 {
public:
    explicit SplitMix64(std::uint64_t seed) : state_(seed) {}
    std::uint64_t next();

private:
    std::uint64_t state_;
};

class Xoshiro256PP {
public:
    explicit Xoshiro256PP(std::uint64_t seed);
    std::uint64_t next_u64();
    double next_uniform();

private:
    std::uint64_t s_[4];
    static std::uint64_t rotl(std::uint64_t x, int k) {
        return (x << k) | (x >> (64 - k));
    }
};

double normal_cdf(double x);
double normal_pdf(double x);
double normal_inv_cdf(double p);

} // namespace chronos

#endif
