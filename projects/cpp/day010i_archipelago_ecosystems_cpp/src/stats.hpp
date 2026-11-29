#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace nawasagara {

inline constexpr int64_t FP_SCALE = 10000;

int64_t abs64(int64_t x);
int64_t clamp64(int64_t x, int64_t lo, int64_t hi);
int64_t min64(int64_t a, int64_t b);
int64_t max64(int64_t a, int64_t b);
int64_t fp_mul_div(int64_t a, int64_t b, int64_t denom);
int64_t fp_mul(int64_t a, int64_t b);
int64_t fp_div(int64_t a, int64_t b);
uint64_t isqrt_u64(uint64_t n);
std::string fmt_fp4(int64_t v);
std::string fmt_fp2(int64_t v);
int64_t mean_fp(const std::vector<int64_t>& xs);
void ci95_fp(const std::vector<int64_t>& xs, int64_t& mu, int64_t& lo, int64_t& hi);
std::pair<int64_t, int64_t> median_iqr_fp(const std::vector<int64_t>& xs);
int64_t jain_equity_fp(const std::vector<int64_t>& xs);
int64_t gini_coeff_fp(const std::vector<int64_t>& xs);

} // namespace nawasagara
