#pragma once

namespace bojagi {

// Normalized Black call c(k, w) = Phi(d_+) - exp(k) * Phi(d_-), where d_+- = -k/sqrt(w) +- 0.5*sqrt(w).
double black_call_norm(double k, double w) noexcept;

// Normalized Black put p(k, w) = exp(k) * Phi(-d_-) - Phi(-d_+).
double black_put_norm(double k, double w) noexcept;

// Independent Simpson quadrature of normalized lognormal call payoff E[(e^X - e^k)^+] (A10).
double black_call_quad_simpson(double k, double w, int n_intervals = 100000) noexcept;

}  // namespace bojagi
