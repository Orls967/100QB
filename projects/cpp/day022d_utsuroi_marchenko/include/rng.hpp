#pragma once

#include <cstdint>
#include <string>

namespace utsuroi {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) : state(seed) {}
    uint64_t next();
};

struct Xoshiro256PP {
    uint64_t s[4];
    explicit Xoshiro256PP(uint64_t seed);
    uint64_t next();
    double uniform_u01();
};

uint64_t fnv1a64_init();
uint64_t fnv1a64_update(uint64_t h, const char* data, std::size_t len);
uint64_t fnv1a64_update_str(uint64_t h, const std::string& s);

std::string fmt_fixed(double v, int decimals);
std::string fmt_sci(double v, int sig_digits);
std::string hex_u64(uint64_t v);

}  // namespace utsuroi
