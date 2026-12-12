#pragma once

namespace bojagi {

struct RawSVI {
    double a;
    double b;
    double rho;
    double m;
    double sigma;
};

struct SVIPoint {
    double w;
    double w1;
    double w2;
    double g;
};

// Construct raw SVI parameterized by minimum total variance w_min > 0.
RawSVI make_raw_svi_from_wmin(double w_min, double rho, double m, double sigma, double b) noexcept;

// Evaluate w(k), w'(k), w''(k), and Durrleman g(k) at log-moneyness k.
SVIPoint svi_eval_k(const RawSVI& p, double k) noexcept;

// Evaluate Durrleman g(k) directly at u-space coordinate k = m + sigma * sinh(u).
double svi_eval_g_u(const RawSVI& p, double u, double& k_out) noexcept;

// Exact closed-form wing limits lim_{k->-inf} g(k) and lim_{k->+inf} g(k).
void svi_wing_limits(const RawSVI& p, double& g_inf_minus, double& g_inf_plus) noexcept;

// Exact minimizer k* and minimum total variance w(k*) = a + b*sigma*sqrt(1-rho^2).
double svi_k_star(const RawSVI& p) noexcept;
double svi_w_min_exact(const RawSVI& p) noexcept;

// Normalized survival digital D(k) = Phi(d_-) - phi(d_-) * w'/(2*sqrt(w)) and density p(k) = -D'(k).
double svi_survival_D(const RawSVI& p, double k) noexcept;
double svi_density_p(const RawSVI& p, double k) noexcept;

// Independent complex-step derivatives w'(k) and w''(k) via std::complex<double>, h = 1e-30 (A3).
void svi_complex_derivs(const RawSVI& p, double k, double& w1_cs, double& w2_cs) noexcept;

}  // namespace bojagi
