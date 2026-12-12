#include "svi_detect.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>

namespace bojagi {

namespace {

constexpr int kNU = 601;
constexpr double kUMin = -12.0;
constexpr double kDU = 0.04;

alignas(64) double g_u_tab[kNU];
alignas(64) double g_sinh_u[kNU];
alignas(64) double g_cosh_u[kNU];
alignas(64) double g_tanh_u[kNU];
alignas(64) double g_inv_cosh3_u[kNU];
std::once_flag g_det_once;

inline double eval_g_u_fast(const RawSVI& p, double b_over_sig, double u) noexcept {
    const double e = std::exp(u);
    const double inv_e = 1.0 / e;
    const double sh = 0.5 * (e - inv_e);
    const double ch = 0.5 * (e + inv_e);
    const double th = sh / ch;
    const double x = p.sigma * sh;
    const double k = p.m + x;
    const double s = p.sigma * ch;
    const double w = p.a + p.b * (p.rho * x + s);
    const double inv_w = 1.0 / w;
    const double w1 = p.b * (p.rho + th);
    const double inv_ch = 1.0 / ch;
    const double w2 = b_over_sig * (inv_ch * inv_ch * inv_ch);
    const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
    const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
    return (t1 * t1 - t2) + 0.5 * w2;
}

double brent_min_u(const RawSVI& p, double b_over_sig, double ax, double bx, double cx, double& u_out) noexcept {
    constexpr double kCGold = 0.3819660112501051;
    constexpr double kTol = 1e-12;
    double a = ax;
    double b = cx;
    double x = bx;
    double w = bx;
    double v = bx;
    double fx = eval_g_u_fast(p, b_over_sig, x);
    double fw = fx;
    double fv = fx;
    double d = 0.0;
    double e = 0.0;

    for (int iter = 0; iter < 80; ++iter) {
        const double xm = 0.5 * (a + b);
        const double tol1 = kTol * std::fabs(x) + 1e-14;
        const double tol2 = 2.0 * tol1;
        if (std::fabs(x - xm) <= (tol2 - 0.5 * (b - a))) {
            break;
        }
        bool use_gold = true;
        if (std::fabs(e) > tol1) {
            const double r = (x - w) * (fx - fv);
            double q = (x - v) * (fx - fw);
            double pp = (x - v) * q - (x - w) * r;
            q = 2.0 * (q - r);
            if (q > 0.0) pp = -pp;
            q = std::fabs(q);
            const double etemp = e;
            e = d;
            if (std::fabs(pp) < std::fabs(0.5 * q * etemp) &&
                pp > q * (a - x) && pp < q * (b - x)) {
                d = pp / q;
                const double u_try = x + d;
                if ((u_try - a) < tol2 || (b - u_try) < tol2) {
                    d = (xm - x >= 0.0) ? tol1 : -tol1;
                }
                use_gold = false;
            }
        }
        if (use_gold) {
            e = (x >= xm) ? (a - x) : (b - x);
            d = kCGold * e;
        }
        const double u = (std::fabs(d) >= tol1) ? (x + d) : (x + (d >= 0.0 ? tol1 : -tol1));
        const double fu = eval_g_u_fast(p, b_over_sig, u);
        if (fu <= fx) {
            if (u >= x) a = x;
            else b = x;
            v = w; fv = fw;
            w = x; fw = fx;
            x = u; fx = fu;
        } else {
            if (u < x) a = u;
            else b = u;
            if (fu <= fw || w == x) {
                v = w; fv = fw;
                w = u; fw = fu;
            } else if (fu <= fv || v == x || v == w) {
                v = u; fv = fu;
            }
        }
    }
    u_out = x;
    return fx;
}

double brent_root_k_via_u(const RawSVI& p, double b_over_sig, double u1, double u2, double f1, double f2) noexcept {
    constexpr double kEps = 2.220446049250313e-16;
    constexpr double kKTol = 1e-14;
    double a = u1;
    double b = u2;
    double fa = f1;
    double fb = f2;
    if (fa == 0.0) return p.m + p.sigma * std::sinh(a);
    if (fb == 0.0) return p.m + p.sigma * std::sinh(b);

    double c = a;
    double fc = fa;
    double d = b - a;
    double e = d;

    for (int iter = 0; iter < 100; ++iter) {
        if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
            c = a;
            fc = fa;
            d = b - a;
            e = d;
        }
        if (std::fabs(fc) < std::fabs(fb)) {
            a = b; b = c; c = a;
            fa = fb; fb = fc; fc = fa;
        }
        const double scale_dk_du = p.sigma * std::cosh(b);
        const double u_tol_from_k = (scale_dk_du > 1.0) ? (kKTol / scale_dk_du) : kKTol;
        const double tol1 = 2.0 * kEps * std::fabs(b) + 0.5 * std::max(u_tol_from_k, 1e-15);
        const double xm = 0.5 * (c - b);
        if (std::fabs(xm) <= tol1 || fb == 0.0) {
            break;
        }
        if (std::fabs(e) >= tol1 && std::fabs(fa) > std::fabs(fb)) {
            const double s = fb / fa;
            double pp = 0.0;
            double q = 0.0;
            if (a == c) {
                pp = 2.0 * xm * s;
                q = 1.0 - s;
            } else {
                q = fa / fc;
                const double r = fb / fc;
                pp = s * (2.0 * xm * q * (q - r) - (b - a) * (r - 1.0));
                q = (q - 1.0) * (r - 1.0) * (s - 1.0);
            }
            if (pp > 0.0) q = -q;
            else pp = -pp;
            const double min1 = 3.0 * xm * q - std::fabs(tol1 * q);
            const double min2 = std::fabs(e * q);
            if (2.0 * pp < std::min(min1, min2)) {
                e = d;
                d = pp / q;
            } else {
                d = xm;
                e = d;
            }
        } else {
            d = xm;
            e = d;
        }
        a = b;
        fa = fb;
        if (std::fabs(d) > tol1) b += d;
        else b += (xm >= 0.0 ? tol1 : -tol1);
        fb = eval_g_u_fast(p, b_over_sig, b);
    }
    return p.m + p.sigma * std::sinh(b);
}

struct USample {
    double u;
    double g;
};

}  // namespace

void init_detector_tables() noexcept {
    std::call_once(g_det_once, []() {
        for (int i = 0; i < kNU; ++i) {
            const double u = kUMin + kDU * static_cast<double>(i);
            g_u_tab[i] = u;
            g_sinh_u[i] = std::sinh(u);
            g_cosh_u[i] = std::cosh(u);
            g_tanh_u[i] = std::tanh(u);
            const double ic = 1.0 / g_cosh_u[i];
            g_inv_cosh3_u[i] = ic * ic * ic;
        }
    });
}

ButterflyDetectResult svi_butterfly_detect(const RawSVI& p, double k_min_grid, double k_max_grid) noexcept {
    ButterflyDetectResult res{};
    double g_inf_minus = 0.0;
    double g_inf_plus = 0.0;
    svi_wing_limits(p, g_inf_minus, g_inf_plus);

    const double b_over_sig = p.b / p.sigma;
    const double half_b_over_sig = 0.5 * b_over_sig;

    double g_u[kNU];
    for (int i = 0; i < kNU; ++i) {
        const double x = p.sigma * g_sinh_u[i];
        const double k = p.m + x;
        const double s = p.sigma * g_cosh_u[i];
        const double w = p.a + p.b * (p.rho * x + s);
        const double inv_w = 1.0 / w;
        const double w1 = p.b * (p.rho + g_tanh_u[i]);
        const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
        const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
        g_u[i] = (t1 * t1 - t2) + half_b_over_sig * g_inv_cosh3_u[i];
    }

    double best_g = g_u[0];
    double best_k = p.m + p.sigma * g_sinh_u[0];
    if (g_u[kNU - 1] < best_g) {
        best_g = g_u[kNU - 1];
        best_k = p.m + p.sigma * g_sinh_u[kNU - 1];
    }

    // Refine local minima on stack without heap allocation.
    USample mins[64];
    int n_mins = 0;
    for (int i = 1; i < kNU - 1; ++i) {
        if (g_u[i] < best_g) {
            best_g = g_u[i];
            best_k = p.m + p.sigma * g_sinh_u[i];
        }
        if (g_u[i] <= g_u[i - 1] && g_u[i] <= g_u[i + 1] &&
            (g_u[i] < g_u[i - 1] || g_u[i] < g_u[i + 1])) {
            double u_opt = g_u_tab[i];
            const double g_opt = brent_min_u(p, b_over_sig, g_u_tab[i - 1], g_u_tab[i], g_u_tab[i + 1], u_opt);
            if (g_opt < best_g) {
                best_g = g_opt;
                best_k = p.m + p.sigma * std::sinh(u_opt);
            }
            if (n_mins < 64) {
                mins[n_mins++] = USample{u_opt, g_opt};
            }
        }
    }

    // Compare finite minimum against closed-form wing limits; keep det_k_gmin finite (+-1e12).
    if (g_inf_minus < best_g) {
        best_g = g_inf_minus;
        best_k = -1e12;
    }
    if (g_inf_plus < best_g) {
        best_g = g_inf_plus;
        best_k = 1e12;
    }
    res.det_gmin = best_g;
    res.det_k_gmin = best_k;

    // Fast path: if all scanned values, refined local minima, and wing limits are >= 0,
    // there are zero negative intervals on R.
    bool any_neg = (g_inf_minus < 0.0 || g_inf_plus < 0.0 || best_g < 0.0);
    if (!any_neg) {
        return res;
    }

    // Build merged sorted sample sequence (left extensions + 601 grid + refined minima + right extensions).
    USample seq[700];
    int m_seq = 0;

    // Left wing extension if g_inf_minus < 0 and g(-12) >= 0, or g(-12) < 0 and g_inf_minus >= 0.
    double left_ext_u[16];
    double left_ext_g[16];
    int n_left_ext = 0;
    if ((g_inf_minus < 0.0 && g_u[0] >= 0.0) || (g_inf_minus >= 0.0 && g_u[0] < 0.0)) {
        const bool want_neg = (g_inf_minus < 0.0);
        for (int step = 1; step <= 12; ++step) {
            const double ue = kUMin - 2.0 * static_cast<double>(step);
            const double ge = eval_g_u_fast(p, b_over_sig, ue);
            left_ext_u[n_left_ext] = ue;
            left_ext_g[n_left_ext] = ge;
            ++n_left_ext;
            if ((want_neg && ge < 0.0) || (!want_neg && ge >= 0.0)) break;
        }
    }
    for (int i = n_left_ext - 1; i >= 0; --i) {
        seq[m_seq++] = USample{left_ext_u[i], left_ext_g[i]};
    }

    int mi = 0;
    for (int i = 0; i < kNU; ++i) {
        while (mi < n_mins && mins[mi].u < g_u_tab[i]) {
            if (m_seq == 0 || mins[mi].u > seq[m_seq - 1].u + 1e-15) {
                seq[m_seq++] = mins[mi];
            } else if (mins[mi].g < seq[m_seq - 1].g) {
                seq[m_seq - 1] = mins[mi];
            }
            ++mi;
        }
        seq[m_seq++] = USample{g_u_tab[i], g_u[i]};
    }
    while (mi < n_mins) {
        if (m_seq == 0 || mins[mi].u > seq[m_seq - 1].u + 1e-15) {
            seq[m_seq++] = mins[mi];
        }
        ++mi;
    }

    // Right wing extension if needed.
    if ((g_inf_plus < 0.0 && g_u[kNU - 1] >= 0.0) || (g_inf_plus >= 0.0 && g_u[kNU - 1] < 0.0)) {
        const bool want_neg = (g_inf_plus < 0.0);
        for (int step = 1; step <= 12; ++step) {
            const double ue = -kUMin + 2.0 * static_cast<double>(step);
            const double ge = eval_g_u_fast(p, b_over_sig, ue);
            seq[m_seq++] = USample{ue, ge};
            if ((want_neg && ge < 0.0) || (!want_neg && ge >= 0.0)) break;
        }
    }

    // Extract exact negative intervals via Brent root-finding on sign changes.
    bool in_neg = false;
    double cur_left = -std::numeric_limits<double>::infinity();
    bool cur_open_left = false;

    if (g_inf_minus < 0.0) {
        in_neg = true;
        cur_left = -std::numeric_limits<double>::infinity();
        cur_open_left = true;
        res.det_wing = 1;
        if (seq[0].g >= 0.0) {
            // Left wing became negative further out than our max extension (unlikely, treat wing as open).
            if (res.interval_count < 32) {
                res.intervals[res.interval_count++] = NegInterval{
                    -std::numeric_limits<double>::infinity(),
                    p.m + p.sigma * std::sinh(seq[0].u),
                    true, false
                };
            }
            in_neg = false;
        }
    } else if (seq[0].g < 0.0) {
        in_neg = true;
        cur_left = p.m + p.sigma * std::sinh(seq[0].u);
        cur_open_left = false;
    }

    for (int i = 0; i + 1 < m_seq; ++i) {
        const double g0 = seq[i].g;
        const double g1 = seq[i + 1].g;
        if (!in_neg && g0 >= 0.0 && g1 < 0.0) {
            cur_left = brent_root_k_via_u(p, b_over_sig, seq[i].u, seq[i + 1].u, g0, g1);
            cur_open_left = false;
            in_neg = true;
        } else if (in_neg && g0 < 0.0 && g1 >= 0.0) {
            const double k_right = brent_root_k_via_u(p, b_over_sig, seq[i].u, seq[i + 1].u, g0, g1);
            if (res.interval_count < 32) {
                res.intervals[res.interval_count++] = NegInterval{cur_left, k_right, cur_open_left, false};
            }
            in_neg = false;
        }
    }

    if (in_neg) {
        const bool open_r = (g_inf_plus < 0.0);
        if (open_r) res.det_wing = 1;
        const double k_right = open_r
            ? std::numeric_limits<double>::infinity()
            : (p.m + p.sigma * std::sinh(seq[m_seq - 1].u));
        if (res.interval_count < 32) {
            res.intervals[res.interval_count++] = NegInterval{cur_left, k_right, cur_open_left, open_r};
        }
    } else if (g_inf_plus < 0.0) {
        res.det_wing = 1;
        if (res.interval_count < 32) {
            res.intervals[res.interval_count++] = NegInterval{
                p.m + p.sigma * std::sinh(seq[m_seq - 1].u),
                std::numeric_limits<double>::infinity(),
                false, true
            };
        }
    }

    res.det_intervals = res.interval_count;
    res.det_neg_R = (res.interval_count > 0 || res.det_gmin < 0.0) ? 1 : 0;

    int in_cnt = 0;
    for (int i = 0; i < res.interval_count; ++i) {
        const auto& iv = res.intervals[i];
        const double lo = iv.open_left ? k_min_grid : std::max(iv.k_left, k_min_grid);
        const double hi = iv.open_right ? k_max_grid : std::min(iv.k_right, k_max_grid);
        if (hi > lo) {
            ++in_cnt;
        } else if (hi == lo) {
            if (svi_eval_k(p, lo).g < 0.0) ++in_cnt;
        }
    }
    res.det_intervals_in = in_cnt;
    res.det_neg_in = (in_cnt > 0) ? 1 : 0;
    return res;
}

}  // namespace bojagi
