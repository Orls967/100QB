#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace transhumance_unused {}

namespace zunft {

std::uint64_t splitmix64_hash(std::uint64_t x);
std::uint64_t hash_bytes(const void* data, std::size_t len);

class Fnv1a {
public:
    void write_bytes(const void* data, std::size_t len);
    void write_str(const std::string& s);
    std::uint64_t finish() const;
    std::string hex() const;

private:
    std::uint64_t state_ = 14695981039346656037ULL;
};

class Xoshiro256Pp {
public:
    explicit Xoshiro256Pp(std::uint64_t seed);

    std::uint64_t next_u64();
    double next_f64();
    double next_normal();
    double next_gamma(double shape, double scale);
    double next_beta(double alpha, double beta);
    double next_weibull(double shape, double scale);
    std::uint64_t next_poisson(double lambda);
    std::size_t next_categorical(const std::vector<double>& probs);

private:
    std::uint64_t s_[4]{};
    bool has_spare_ = false;
    double spare_ = 0.0;
};

double pair_noise(std::size_t i, std::size_t j, std::size_t scenario_id);

} // namespace zunft
