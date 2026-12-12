#pragma once

namespace bojagi {

inline constexpr double kPi = 3.141592653589793238462643383279502884;
inline constexpr double kSqrt2 = 1.414213562373095048801688724209698079;
inline constexpr double kInvSqrt2 = 0.707106781186547524400844362104849039;
inline constexpr double kInvSqrt2Pi = 0.398942280401432677939946059934381868;
inline constexpr double kSqrt2Pi = 2.506628274631000502415765284811045253;

// Standard normal CDF Phi(x) = 0.5 * erfc(-x / sqrt(2)).
double norm_cdf(double x) noexcept;

// Standard normal PDF phi(x) = exp(-0.5*x*x) / sqrt(2*pi).
double norm_pdf(double x) noexcept;

// Inverse standard normal CDF Phi^{-1}(p) for p in (0, 1), Acklam + Halley refinement.
double inv_norm_cdf(double p) noexcept;

// Non-FMA isolated multiplication and multiply-add (CPP-05 / arm64 FMADDD guard).
[[gnu::noinline]] double mul_only(double a, double b) noexcept;
[[gnu::noinline]] double mul_no_fma(double a, double b, double c) noexcept;

}  // namespace bojagi
