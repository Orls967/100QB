#include "svi_raw.hpp"
#include "special.hpp"

#include <cmath>
#include <complex>

namespace bojagi {

RawSVI make_raw_svi_from_wmin(double w_min, double rho, double m, double sigma, double b) noexcept {
    const double sq = std::sqrt(1.0 - rho * rho);
    const double a = w_min - b * sigma * sq;
    return RawSVI{a, b, rho, m, sigma};
}

SVIPoint svi_eval_k(const RawSVI& p, double k) noexcept {
    const double x = k - p.m;
    const double s2 = p.sigma * p.sigma;
    const double s = std::sqrt(x * x + s2);
    const double inv_s = 1.0 / s;
    const double w = p.a + p.b * (p.rho * x + s);
    const double w1 = p.b * (p.rho + x * inv_s);
    const double w2 = (p.b * s2) * (inv_s * inv_s * inv_s);
    const double inv_w = 1.0 / w;
    const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
    const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
    const double g = (t1 * t1 - t2) + 0.5 * w2;
    return SVIPoint{w, w1, w2, g};
}

double svi_eval_g_u(const RawSVI& p, double u, double& k_out) noexcept {
    const double sh = std::sinh(u);
    const double ch = std::cosh(u);
    const double th = sh / ch;
    const double x = p.sigma * sh;
    const double k = p.m + x;
    k_out = k;
    const double s = p.sigma * ch;
    const double w = p.a + p.b * (p.rho * x + s);
    const double inv_w = 1.0 / w;
    const double w1 = p.b * (p.rho + th);
    const double inv_ch = 1.0 / ch;
    const double w2 = (p.b / p.sigma) * (inv_ch * inv_ch * inv_ch);
    const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
    const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
    return (t1 * t1 - t2) + 0.5 * w2;
}

void svi_wing_limits(const RawSVI& p, double& g_inf_minus, double& g_inf_plus) noexcept {
    const double bm = p.b * (1.0 - p.rho);
    const double bp = p.b * (1.0 + p.rho);
    g_inf_minus = (4.0 - bm * bm) * 0.0625;
    g_inf_plus = (4.0 - bp * bp) * 0.0625;
}

double svi_k_star(const RawSVI& p) noexcept {
    return p.m - (p.rho * p.sigma) / std::sqrt(1.0 - p.rho * p.rho);
}

double svi_w_min_exact(const RawSVI& p) noexcept {
    return p.a + p.b * p.sigma * std::sqrt(1.0 - p.rho * p.rho);
}

double svi_survival_D(const RawSVI& p, double k) noexcept {
    const SVIPoint pt = svi_eval_k(p, k);
    const double sw = std::sqrt(pt.w);
    const double dm = -k / sw - 0.5 * sw;
    return norm_cdf(dm) - norm_pdf(dm) * (pt.w1 / (2.0 * sw));
}

double svi_density_p(const RawSVI& p, double k) noexcept {
    const SVIPoint pt = svi_eval_k(p, k);
    const double sw = std::sqrt(pt.w);
    const double dm = -k / sw - 0.5 * sw;
    return pt.g * norm_pdf(dm) / sw;
}

void svi_complex_derivs(const RawSVI& p, double k, double& w1_cs, double& w2_cs) noexcept {
    constexpr double h = 1e-30;
    const std::complex<double> kc(k, h);
    const std::complex<double> xc = kc - p.m;
    const std::complex<double> sc = std::sqrt(xc * xc + p.sigma * p.sigma);
    const std::complex<double> wc = p.a + p.b * (p.rho * xc + sc);
    const std::complex<double> w1c = p.b * (p.rho + xc / sc);
    w1_cs = wc.imag() / h;
    w2_cs = w1c.imag() / h;
}

}  // namespace bojagi
