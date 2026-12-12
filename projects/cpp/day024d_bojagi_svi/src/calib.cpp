#include "calib.hpp"
#include "rng.hpp"
#include "svi_detect.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <limits>
#include <thread>

namespace bojagi {

namespace {

constexpr double kLnSigMin = -6.0;
constexpr double kLnSigMax = 2.0;  // Locked in SPEC.md: covers S_free max sigma = 4.0 (ln 4 = 1.3863).
constexpr double kXATol = 1e-13;
constexpr int kMaxNMEval = 3000;
constexpr int kQuoteN = 41;
constexpr int kRmseN = 401;
constexpr double kNoiseGrid[4] = {0.0025, 0.005, 0.01, 0.02};

// Pure IEEE-754 double-double (Dekker/Knuth two_sum + split two_prod; zero FMA,
// identical under -ffp-contract=off at -O0 and -O2) for high-precision inner 41x3 QR.
struct DD {
    double hi{0.0};
    double lo{0.0};
    constexpr DD(double h = 0.0, double l = 0.0) noexcept : hi(h), lo(l) {}
};

inline DD dd_two_sum(double a, double b) noexcept {
    const double s = a + b;
    const double v = s - a;
    const double e = (a - (s - v)) + (b - v);
    return DD{s, e};
}

inline void dd_split(double a, double& ah, double& al) noexcept {
    constexpr double kSplit = 134217729.0;  // 2^27 + 1
    const double t = kSplit * a;
    ah = t - (t - a);
    al = a - ah;
}

inline DD dd_two_prod(double a, double b) noexcept {
    const double p = a * b;
    double ah = 0.0, al = 0.0, bh = 0.0, bl = 0.0;
    dd_split(a, ah, al);
    dd_split(b, bh, bl);
    const double e = ((ah * bh - p) + ah * bl + al * bh) + al * bl;
    return DD{p, e};
}

inline DD dd_add(DD a, DD b) noexcept {
    DD s = dd_two_sum(a.hi, b.hi);
    const DD t = dd_two_sum(a.lo, b.lo);
    s.lo += t.hi;
    s = dd_two_sum(s.hi, s.lo);
    s.lo += t.lo;
    return dd_two_sum(s.hi, s.lo);
}

inline DD dd_sub(DD a, DD b) noexcept {
    return dd_add(a, DD{-b.hi, -b.lo});
}

inline DD dd_mul(DD a, DD b) noexcept {
    DD p = dd_two_prod(a.hi, b.hi);
    p.lo += a.hi * b.lo + a.lo * b.hi;
    return dd_two_sum(p.hi, p.lo);
}

inline DD dd_div(DD a, DD b) noexcept {
    const double q1 = a.hi / b.hi;
    DD r = dd_sub(a, dd_mul(b, DD{q1, 0.0}));
    const double q2 = r.hi / b.hi;
    r = dd_sub(r, dd_mul(b, DD{q2, 0.0}));
    const double q3 = r.hi / b.hi;
    const DD s = dd_two_sum(q1, q2);
    return dd_add(s, DD{q3, 0.0});
}

inline DD dd_sqrt(DD a) noexcept {
    if (a.hi <= 0.0) return DD{0.0, 0.0};
    const double x = std::sqrt(a.hi);
    const DD x2 = dd_two_prod(x, x);
    const DD r = dd_sub(a, x2);
    const double dx = r.hi / (2.0 * x);
    return dd_two_sum(x, dx);
}

// Solve 3x2 least squares min ||A x - b||_2 in double-double via Householder reflections.
bool solve_ls_3x2_dd(const DD A_in[3][2], const DD b_in[3], DD x_out[2]) noexcept {
    DD A[3][2] = {
        {A_in[0][0], A_in[0][1]},
        {A_in[1][0], A_in[1][1]},
        {A_in[2][0], A_in[2][1]}
    };
    DD b[3] = {b_in[0], b_in[1], b_in[2]};

    for (int col = 0; col < 2; ++col) {
        DD norm2{0.0, 0.0};
        for (int r = col; r < 3; ++r) norm2 = dd_add(norm2, dd_mul(A[r][col], A[r][col]));
        const DD norm = dd_sqrt(norm2);
        if (norm.hi < 1e-22) return false;
        const DD alpha = (A[col][col].hi >= 0.0) ? DD{-norm.hi, -norm.lo} : norm;
        DD v[3] = {DD{0.0, 0.0}, DD{0.0, 0.0}, DD{0.0, 0.0}};
        v[col] = dd_sub(A[col][col], alpha);
        for (int r = col + 1; r < 3; ++r) v[r] = A[r][col];
        DD vtv{0.0, 0.0};
        for (int r = col; r < 3; ++r) vtv = dd_add(vtv, dd_mul(v[r], v[r]));
        if (vtv.hi < 1e-44) continue;
        const DD beta = dd_div(DD{2.0, 0.0}, vtv);
        for (int j = col; j < 2; ++j) {
            DD dot{0.0, 0.0};
            for (int r = col; r < 3; ++r) dot = dd_add(dot, dd_mul(v[r], A[r][j]));
            const DD sc = dd_mul(beta, dot);
            for (int r = col; r < 3; ++r) A[r][j] = dd_sub(A[r][j], dd_mul(sc, v[r]));
        }
        DD dot_b{0.0, 0.0};
        for (int r = col; r < 3; ++r) dot_b = dd_add(dot_b, dd_mul(v[r], b[r]));
        const DD sc_b = dd_mul(beta, dot_b);
        for (int r = col; r < 3; ++r) b[r] = dd_sub(b[r], dd_mul(sc_b, v[r]));
    }
    if (std::fabs(A[0][0].hi) < 1e-22 || std::fabs(A[1][1].hi) < 1e-22) return false;
    x_out[1] = dd_div(b[1], A[1][1]);
    x_out[0] = dd_div(dd_sub(b[0], dd_mul(A[0][1], x_out[1])), A[0][0]);
    return std::isfinite(x_out[0].hi) && std::isfinite(x_out[1].hi);
}

bool solve_upper_3x3_dd(const DD R[3][3], const DD c[3], DD v[3]) noexcept {
    if (std::fabs(R[0][0].hi) < 1e-22 || std::fabs(R[1][1].hi) < 1e-22 || std::fabs(R[2][2].hi) < 1e-22) {
        return false;
    }
    v[2] = dd_div(c[2], R[2][2]);
    v[1] = dd_div(dd_sub(c[1], dd_mul(R[1][2], v[2])), R[1][1]);
    v[0] = dd_div(dd_sub(dd_sub(c[0], dd_mul(R[0][1], v[1])), dd_mul(R[0][2], v[2])), R[0][0]);
    return std::isfinite(v[0].hi) && std::isfinite(v[1].hi) && std::isfinite(v[2].hi);
}

double eval_r_sse_dd(const DD R[3][3], const DD c[3], const DD v[3], DD r_perp2) noexcept {
    const DD e0 = dd_sub(dd_add(dd_add(dd_mul(R[0][0], v[0]), dd_mul(R[0][1], v[1])), dd_mul(R[0][2], v[2])), c[0]);
    const DD e1 = dd_sub(dd_add(dd_mul(R[1][1], v[1]), dd_mul(R[1][2], v[2])), c[1]);
    const DD e2 = dd_sub(dd_mul(R[2][2], v[2]), c[2]);
    const DD tot = dd_add(dd_add(dd_add(dd_mul(e0, e0), dd_mul(e1, e1)), dd_mul(e2, e2)), r_perp2);
    return tot.hi;
}

QPInnerResult solve_inner_qp_qr_dd(
    const DD* y_dd,
    const double* w_obs,
    int n,
    double sigma,
    bool constrained) noexcept {
    QPInnerResult out{};
    if (n < 3 || n > 128 || sigma <= 0.0) return out;

    DD A[128][3];
    DD rhs[128];
    double w_max = 0.0;
    for (int i = 0; i < n; ++i) {
        const DD yi = y_dd[i];
        const DD s = dd_sqrt(dd_add(dd_mul(yi, yi), DD{1.0, 0.0}));
        DD phi_p{0.0, 0.0};
        DD phi_q{0.0, 0.0};
        if (yi.hi >= 0.0) {
            phi_p = dd_mul(DD{0.5, 0.0}, dd_add(s, yi));
            phi_q = dd_div(DD{0.25, 0.0}, phi_p);
        } else {
            phi_q = dd_mul(DD{0.5, 0.0}, dd_sub(s, yi));
            phi_p = dd_div(DD{0.25, 0.0}, phi_q);
        }
        A[i][0] = DD{1.0, 0.0};
        A[i][1] = phi_p;
        A[i][2] = phi_q;
        rhs[i] = DD{w_obs[i], 0.0};
        if (w_obs[i] > w_max) w_max = w_obs[i];
    }

    for (int col = 0; col < 3; ++col) {
        DD norm2{0.0, 0.0};
        for (int r = col; r < n; ++r) norm2 = dd_add(norm2, dd_mul(A[r][col], A[r][col]));
        const DD norm = dd_sqrt(norm2);
        if (norm.hi < 1e-22) continue;
        const DD alpha = (A[col][col].hi >= 0.0) ? DD{-norm.hi, -norm.lo} : norm;
        const DD v0 = dd_sub(A[col][col], alpha);
        DD vtv = dd_mul(v0, v0);
        for (int r = col + 1; r < n; ++r) vtv = dd_add(vtv, dd_mul(A[r][col], A[r][col]));
        if (vtv.hi < 1e-44) continue;
        const DD beta = dd_div(DD{2.0, 0.0}, vtv);

        A[col][col] = alpha;
        for (int j = col + 1; j < 3; ++j) {
            DD dot = dd_mul(v0, A[col][j]);
            for (int r = col + 1; r < n; ++r) dot = dd_add(dot, dd_mul(A[r][col], A[r][j]));
            const DD sc = dd_mul(beta, dot);
            A[col][j] = dd_sub(A[col][j], dd_mul(sc, v0));
            for (int r = col + 1; r < n; ++r) A[r][j] = dd_sub(A[r][j], dd_mul(sc, A[r][col]));
        }
        DD dot_b = dd_mul(v0, rhs[col]);
        for (int r = col + 1; r < n; ++r) dot_b = dd_add(dot_b, dd_mul(A[r][col], rhs[r]));
        const DD sc_b = dd_mul(beta, dot_b);
        rhs[col] = dd_sub(rhs[col], dd_mul(sc_b, v0));
        for (int r = col + 1; r < n; ++r) rhs[r] = dd_sub(rhs[r], dd_mul(sc_b, A[r][col]));
        for (int r = col + 1; r < n; ++r) A[r][col] = DD{0.0, 0.0};
    }

    const DD R[3][3] = {
        {A[0][0], A[0][1], A[0][2]},
        {DD{0.0}, A[1][1], A[1][2]},
        {DD{0.0}, DD{0.0}, A[2][2]}
    };
    const DD cvec[3] = {rhs[0], rhs[1], rhs[2]};
    DD r_perp2{0.0, 0.0};
    for (int r = 3; r < n; ++r) r_perp2 = dd_add(r_perp2, dd_mul(rhs[r], rhs[r]));

    if (!constrained) {
        DD v[3] = {DD{0.0}, DD{0.0}, DD{0.0}};
        if (!solve_upper_3x3_dd(R, cvec, v)) return out;
        out.a = v[0].hi;
        out.c = dd_mul(DD{0.5, 0.0}, dd_add(v[1], v[2])).hi;
        out.d = dd_mul(DD{0.5, 0.0}, dd_sub(v[1], v[2])).hi;
        out.sse = eval_r_sse_dd(R, cvec, v, r_perp2);
        out.ok = std::isfinite(out.sse);
        return out;
    }

    const double lo[3] = {0.0, 0.0, 0.0};
    const double hi[3] = {w_max, 2.0 * sigma, 2.0 * sigma};
    double best_sse = 1e300;
    DD best_v[3] = {DD{0.0}, DD{0.0}, DD{0.0}};
    bool found = false;

    for (int sa = 0; sa < 3; ++sa) {
        for (int sp = 0; sp < 3; ++sp) {
            for (int sq = 0; sq < 3; ++sq) {
                const int st[3] = {sa, sp, sq};
                DD v[3] = {DD{0.0}, DD{0.0}, DD{0.0}};
                int free_idx[3];
                int n_free = 0;
                for (int j = 0; j < 3; ++j) {
                    if (st[j] == 1) v[j] = DD{lo[j], 0.0};
                    else if (st[j] == 2) v[j] = DD{hi[j], 0.0};
                    else free_idx[n_free++] = j;
                }
                bool ok = true;
                if (n_free == 3) {
                    ok = solve_upper_3x3_dd(R, cvec, v);
                } else if (n_free == 2) {
                    const int i0 = free_idx[0];
                    const int i1 = free_idx[1];
                    const int kf = 3 - i0 - i1;
                    DD Asub[3][2];
                    DD bsub[3];
                    for (int r = 0; r < 3; ++r) {
                        Asub[r][0] = R[r][i0];
                        Asub[r][1] = R[r][i1];
                        bsub[r] = dd_sub(cvec[r], dd_mul(R[r][kf], v[kf]));
                    }
                    DD x2[2];
                    ok = solve_ls_3x2_dd(Asub, bsub, x2);
                    if (ok) {
                        v[i0] = x2[0];
                        v[i1] = x2[1];
                    }
                } else if (n_free == 1) {
                    const int i0 = free_idx[0];
                    DD num{0.0, 0.0};
                    DD den{0.0, 0.0};
                    for (int r = 0; r < 3; ++r) {
                        DD br = cvec[r];
                        for (int j = 0; j < 3; ++j) {
                            if (j != i0) br = dd_sub(br, dd_mul(R[r][j], v[j]));
                        }
                        num = dd_add(num, dd_mul(R[r][i0], br));
                        den = dd_add(den, dd_mul(R[r][i0], R[r][i0]));
                    }
                    if (den.hi > 1e-36) v[i0] = dd_div(num, den);
                    else ok = false;
                }
                if (!ok) continue;

                bool feas = true;
                for (int j = 0; j < 3; ++j) {
                    if (!std::isfinite(v[j].hi) || v[j].hi < lo[j] - 1e-12 || v[j].hi > hi[j] + 1e-12) {
                        feas = false;
                        break;
                    }
                    if (v[j].hi < lo[j]) v[j] = DD{lo[j], 0.0};
                    else if (v[j].hi > hi[j]) v[j] = DD{hi[j], 0.0};
                }
                if (!feas) continue;

                const double sse = eval_r_sse_dd(R, cvec, v, r_perp2);
                if (sse < best_sse) {
                    best_sse = sse;
                    best_v[0] = v[0];
                    best_v[1] = v[1];
                    best_v[2] = v[2];
                    found = true;
                }
            }
        }
    }

    if (found) {
        out.a = best_v[0].hi;
        out.c = dd_mul(DD{0.5, 0.0}, dd_add(best_v[1], best_v[2])).hi;
        out.d = dd_mul(DD{0.5, 0.0}, dd_sub(best_v[1], best_v[2])).hi;
        out.sse = best_sse;
        out.ok = true;
    }
    return out;
}

template <typename Fn>
void nelder_mead_2d(Fn&& f, double x0, double y0, double sx, double sy,
                    double& best_x, double& best_y, double& best_f) noexcept {
    double px[3] = {x0, x0 + sx, x0};
    double py[3] = {y0, y0, y0 + sy};
    double fv[3] = {f(px[0], py[0]), f(px[1], py[1]), f(px[2], py[2])};
    int neval = 3;

    auto sort3 = [&]() noexcept {
        if (fv[1] < fv[0]) { std::swap(fv[0], fv[1]); std::swap(px[0], px[1]); std::swap(py[0], py[1]); }
        if (fv[2] < fv[1]) { std::swap(fv[1], fv[2]); std::swap(px[1], px[2]); std::swap(py[1], py[2]); }
        if (fv[1] < fv[0]) { std::swap(fv[0], fv[1]); std::swap(px[0], px[1]); std::swap(py[0], py[1]); }
    };

    while (neval < kMaxNMEval) {
        sort3();
        const double span = std::max(
            std::max(std::fabs(px[1] - px[0]), std::fabs(px[2] - px[0])),
            std::max(std::fabs(py[1] - py[0]), std::fabs(py[2] - py[0])));
        if (span <= kXATol) break;

        const double cx = 0.5 * (px[0] + px[1]);
        const double cy = 0.5 * (py[0] + py[1]);
        const double rx = cx + (cx - px[2]);
        const double ry = cy + (cy - py[2]);
        const double fr = f(rx, ry);
        ++neval;

        if (fr < fv[0]) {
            const double ex = cx + 2.0 * (rx - cx);
            const double ey = cy + 2.0 * (ry - cy);
            const double fe = f(ex, ey);
            ++neval;
            if (fe < fr) { px[2] = ex; py[2] = ey; fv[2] = fe; }
            else { px[2] = rx; py[2] = ry; fv[2] = fr; }
        } else if (fr < fv[1]) {
            px[2] = rx; py[2] = ry; fv[2] = fr;
        } else {
            bool accepted = false;
            if (fr < fv[2]) {
                const double kx = cx + 0.5 * (rx - cx);
                const double ky = cy + 0.5 * (ry - cy);
                const double fk = f(kx, ky);
                ++neval;
                if (fk <= fr) { px[2] = kx; py[2] = ky; fv[2] = fk; accepted = true; }
            } else {
                const double kx = cx + 0.5 * (px[2] - cx);
                const double ky = cy + 0.5 * (py[2] - cy);
                const double fk = f(kx, ky);
                ++neval;
                if (fk < fv[2]) { px[2] = kx; py[2] = ky; fv[2] = fk; accepted = true; }
            }
            if (!accepted) {
                for (int i = 1; i <= 2; ++i) {
                    px[i] = px[0] + 0.5 * (px[i] - px[0]);
                    py[i] = py[0] + 0.5 * (py[i] - py[0]);
                    fv[i] = f(px[i], py[i]);
                    ++neval;
                }
            }
        }
    }
    sort3();
    best_x = px[0];
    best_y = py[0];
    best_f = fv[0];
}

double ols_slope_4(const double x[4], const double y[4]) noexcept {
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < 4; ++i) {
        if (!std::isfinite(y[i])) return std::numeric_limits<double>::quiet_NaN();
        mx += x[i];
        my += y[i];
    }
    mx *= 0.25;
    my *= 0.25;
    double num = 0.0, den = 0.0;
    for (int i = 0; i < 4; ++i) {
        const double dx = x[i] - mx;
        num += dx * (y[i] - my);
        den += dx * dx;
    }
    return (den > 0.0) ? (num / den) : std::numeric_limits<double>::quiet_NaN();
}

}  // namespace

QPInnerResult solve_inner_qp_qr(
    const double* y,
    const double* w_obs,
    int n,
    double sigma,
    bool constrained) noexcept {
    if (n < 3 || n > 128) return QPInnerResult{};
    DD y_dd[128];
    for (int i = 0; i < n; ++i) y_dd[i] = DD{y[i], 0.0};
    return solve_inner_qp_qr_dd(y_dd, w_obs, n, sigma, constrained);
}

CalibFitResult svi_quasi_explicit_calibrate(
    const double* ks,
    const double* w_obs,
    int n,
    bool constrained,
    double k_min_grid,
    double k_max_grid) noexcept {
    DD y_buf[128];

    auto outer_obj = [&](double mv, double lns) noexcept -> double {
        if (lns <= kLnSigMin || lns >= kLnSigMax) {
            const double viol = std::max(kLnSigMin - lns, lns - kLnSigMax);
            return 1e30 + 1e6 * viol * viol;
        }
        const double sv = std::exp(lns);
        const DD m_d{mv, 0.0};
        const DD s_d{sv, 0.0};
        for (int i = 0; i < n; ++i) y_buf[i] = dd_div(dd_sub(DD{ks[i], 0.0}, m_d), s_d);
        const QPInnerResult qr = solve_inner_qp_qr_dd(y_buf, w_obs, n, sv, constrained);
        return qr.ok ? qr.sse : 1e30;
    };

    const double m0_grid[3] = {0.3 * ks[0], 0.0, 0.3 * ks[n - 1]};
    const double s0_grid[2] = {0.1, 0.3};

    double best_m = 0.0;
    double best_lns = std::log(0.1);
    double best_sse = 1e300;

    for (int im = 0; im < 3; ++im) {
        for (int is = 0; is < 2; ++is) {
            double xm = 0.0, xlns = 0.0, xf = 1e300;
            nelder_mead_2d(outer_obj, m0_grid[im], std::log(s0_grid[is]), 0.05, 0.25, xm, xlns, xf);
            if (xf < best_sse) {
                best_sse = xf;
                best_m = xm;
                best_lns = xlns;
            }
        }
    }

    const double sig = std::exp(std::clamp(best_lns, kLnSigMin + 1e-12, kLnSigMax - 1e-12));
    const DD m_d{best_m, 0.0};
    const DD s_d{sig, 0.0};
    for (int i = 0; i < n; ++i) y_buf[i] = dd_div(dd_sub(DD{ks[i], 0.0}, m_d), s_d);
    const QPInnerResult qr = solve_inner_qp_qr_dd(y_buf, w_obs, n, sig, constrained);

    const double b = qr.c / sig;
    const double rho = (std::fabs(qr.c) > 1e-18) ? (qr.d / qr.c) : 0.0;
    const RawSVI fit{qr.a, b, rho, best_m, sig};

    CalibFitResult res{};
    res.params = fit;
    res.sse = qr.sse;
    res.lee_beta = fit.b * (1.0 + std::fabs(fit.rho));

    // Explicit degeneracy check BEFORE evaluating Durrleman g(k) (no NaN / division by zero).
    bool degen = false;
    if (!qr.ok || !std::isfinite(fit.a) || !std::isfinite(fit.b) || !std::isfinite(fit.rho) ||
        !std::isfinite(fit.m) || !std::isfinite(fit.sigma) ||
        fit.sigma <= 0.0 || fit.b < 0.0 || std::fabs(fit.rho) >= 1.0 - 1e-15) {
        degen = true;
    } else {
        const double w_min_ex = svi_w_min_exact(fit);
        if (!std::isfinite(w_min_ex) || w_min_ex <= 0.0) {
            degen = true;
        } else {
            for (int i = 0; i < n; ++i) {
                if (svi_eval_k(fit, ks[i]).w <= 0.0) {
                    degen = true;
                    break;
                }
            }
        }
    }

    res.degenerate = degen;
    if (degen) {
        res.det_neg_R = 1;
        res.det_gmin = -1.0;
    } else {
        const ButterflyDetectResult det = svi_butterfly_detect(fit, k_min_grid, k_max_grid);
        res.det_neg_R = det.det_neg_R;
        res.det_gmin = det.det_gmin;
    }
    return res;
}

CalibSuiteResult run_calibration_suite(
    const std::vector<SSVISliceSpec>& s64_or_small,
    const std::vector<SSVISliceSpec>& s12_or_small,
    uint64_t seed,
    int streams_per_noise,
    double k_min_grid,
    double k_max_grid,
    int workers) {
    init_detector_tables();
    const auto t0 = std::chrono::steady_clock::now();
    if (workers < 1) workers = 1;

    CalibSuiteResult out;

    // 1. Noiseless exact recovery (A8) on s64_or_small.
    const std::size_t n_nl = s64_or_small.size();
    out.noiseless.resize(n_nl);
    {
        std::atomic<std::size_t> next_i{0};
        const int n_th = std::min<int>(workers, static_cast<int>(n_nl > 0 ? n_nl : 1));
        std::vector<std::thread> ths;
        for (int w = 0; w < n_th; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    const std::size_t i = next_i.fetch_add(1, std::memory_order_relaxed);
                    if (i >= n_nl) break;
                    const auto& sp = s64_or_small[i];
                    const RawSVI truth = ssvi_to_raw(sp.theta, sp.phi, sp.rho);
                    const double k_half = 2.5 * std::sqrt(sp.theta);
                    double ks[kQuoteN];
                    double ws[kQuoteN];
                    for (int j = 0; j < kQuoteN; ++j) {
                        ks[j] = (static_cast<double>(j - 20) / 20.0) * k_half;
                        ws[j] = svi_eval_k(truth, ks[j]).w;
                    }
                    const CalibFitResult fit = svi_quasi_explicit_calibrate(ks, ws, kQuoteN, true, k_min_grid, k_max_grid);
                    const double perr = std::max({
                        std::fabs(fit.params.a - truth.a),
                        std::fabs(fit.params.b - truth.b),
                        std::fabs(fit.params.rho - truth.rho),
                        std::fabs(fit.params.m - truth.m),
                        std::fabs(fit.params.sigma - truth.sigma)
                    });
                    double mse = 0.0;
                    for (int j = 0; j < kRmseN; ++j) {
                        const double kj = ks[0] + (ks[kQuoteN - 1] - ks[0]) * (static_cast<double>(j) / static_cast<double>(kRmseN - 1));
                        const double wt = svi_eval_k(truth, kj).w;
                        const double wf = svi_eval_k(fit.params, kj).w;
                        const double diff = wf - wt;
                        mse += diff * diff;
                    }
                    const double rmse_w = std::sqrt(mse / static_cast<double>(kRmseN));
                    out.noiseless[i] = CalibRecord{
                        static_cast<int>(i), sp.slice_id, 0, 0.0, 0, 1,
                        truth, fit.params, perr, rmse_w, fit.lee_beta,
                        fit.degenerate ? 1 : 0, fit.det_neg_R, fit.det_gmin
                    };
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    // 2. Noisy calibration suite on s12_or_small: n_s12 x 4 noise x streams_per_noise x 2 methods.
    struct NoisyTask {
        int rec_id;
        int s12_idx;
        int noise_idx;
        int stream_idx;
        int constrained;
    };
    std::vector<NoisyTask> tasks;
    const std::size_t n_s12 = s12_or_small.size();
    tasks.reserve(n_s12 * 4 * static_cast<std::size_t>(streams_per_noise) * 2);
    int rid = static_cast<int>(n_nl);
    for (int si = 0; si < static_cast<int>(n_s12); ++si) {
        for (int ni = 0; ni < 4; ++ni) {
            for (int st = 0; st < streams_per_noise; ++st) {
                for (int con : {1, 0}) {
                    tasks.push_back(NoisyTask{rid++, si, ni, st, con});
                }
            }
        }
    }
    out.noisy.resize(tasks.size());
    {
        std::atomic<std::size_t> next_t{0};
        const int n_th = std::min<int>(workers, static_cast<int>(tasks.size() > 0 ? tasks.size() : 1));
        std::vector<std::thread> ths;
        for (int w = 0; w < n_th; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    const std::size_t ti = next_t.fetch_add(1, std::memory_order_relaxed);
                    if (ti >= tasks.size()) break;
                    const auto tk = tasks[ti];
                    const auto& sp = s12_or_small[static_cast<std::size_t>(tk.s12_idx)];
                    const RawSVI truth = ssvi_to_raw(sp.theta, sp.phi, sp.rho);
                    const double s_noise = kNoiseGrid[tk.noise_idx];
                    const double k_half = 2.5 * std::sqrt(sp.theta);
                    double ks[kQuoteN];
                    double w_obs[kQuoteN];

                    // Same noise draw for constrained and unconstrained on identical (slice, noise, stream).
                    const uint64_t n_seed = mix_stream_seed(
                        seed, 0xCA1BULL,
                        static_cast<uint64_t>(sp.slice_id),
                        static_cast<uint64_t>(tk.noise_idx),
                        static_cast<uint64_t>(tk.stream_idx));
                    Xoshiro256PP rng(n_seed);
                    for (int j = 0; j < kQuoteN; ++j) {
                        ks[j] = (static_cast<double>(j - 20) / 20.0) * k_half;
                        const double wt = svi_eval_k(truth, ks[j]).w;
                        const double eps = rng.norm_single();
                        const double sw_obs = std::max(1e-8, std::sqrt(wt) * (1.0 + s_noise * eps));
                        w_obs[j] = sw_obs * sw_obs;
                    }

                    const CalibFitResult fit = svi_quasi_explicit_calibrate(
                        ks, w_obs, kQuoteN, tk.constrained != 0, k_min_grid, k_max_grid);
                    const double perr = std::max({
                        std::fabs(fit.params.a - truth.a),
                        std::fabs(fit.params.b - truth.b),
                        std::fabs(fit.params.rho - truth.rho),
                        std::fabs(fit.params.m - truth.m),
                        std::fabs(fit.params.sigma - truth.sigma)
                    });
                    double mse = 0.0;
                    for (int j = 0; j < kRmseN; ++j) {
                        const double kj = ks[0] + (ks[kQuoteN - 1] - ks[0]) * (static_cast<double>(j) / static_cast<double>(kRmseN - 1));
                        const double wt = svi_eval_k(truth, kj).w;
                        const double wf = svi_eval_k(fit.params, kj).w;
                        const double diff = wf - wt;
                        mse += diff * diff;
                    }
                    const double rmse_w = std::sqrt(mse / static_cast<double>(kRmseN));
                    out.noisy[ti] = CalibRecord{
                        tk.rec_id, sp.slice_id, 1, s_noise, tk.stream_idx, tk.constrained,
                        truth, fit.params, perr, rmse_w, fit.lee_beta,
                        fit.degenerate ? 1 : 0, fit.det_neg_R, fit.det_gmin
                    };
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    // 3. Deterministic summary metrics (A8, H7, H8).
    for (const auto& r : out.noiseless) {
        if (!std::isfinite(r.max_param_err) || !std::isfinite(r.rmse_w)) ++out.non_finite_count;
        if (r.max_param_err > out.max_a8_param_err) out.max_a8_param_err = r.max_param_err;
    }

    const double ln_s[4] = {
        std::log(kNoiseGrid[0]), std::log(kNoiseGrid[1]),
        std::log(kNoiseGrid[2]), std::log(kNoiseGrid[3])
    };
    out.h7_total_count = static_cast<int>(n_s12);
    out.h8_groups_total = static_cast<int>(n_s12 * 4);

    for (std::size_t si = 0; si < n_s12; ++si) {
        double ln_rmse_con[4] = {};
        for (int ni = 0; ni < 4; ++ni) {
            double sum_sq_rmse_con = 0.0;
            int arb_con = 0;
            int arb_unc = 0;
            for (int st = 0; st < streams_per_noise; ++st) {
                const std::size_t base = ((si * 4 + static_cast<std::size_t>(ni)) * static_cast<std::size_t>(streams_per_noise) +
                                          static_cast<std::size_t>(st)) * 2;
                const auto& r_con = out.noisy[base];
                const auto& r_unc = out.noisy[base + 1];
                if (!std::isfinite(r_con.rmse_w) || !std::isfinite(r_unc.rmse_w) ||
                    !std::isfinite(r_con.lee_beta) || !std::isfinite(r_unc.lee_beta)) {
                    ++out.non_finite_count;
                }
                sum_sq_rmse_con += r_con.rmse_w * r_con.rmse_w;
                ++out.h8_constrained_total;
                if (r_con.lee_beta > 2.0 + 1e-12) ++out.h8_lee_violations;
                if (r_con.degenerate) ++out.constrained_degenerate_count;
                if (r_unc.degenerate) ++out.unconstrained_degenerate_count;
                if (r_con.det_neg_R) { ++arb_con; ++out.constrained_arb_count; }
                if (r_unc.det_neg_R) { ++arb_unc; ++out.unconstrained_arb_count; }
            }
            const double rms_con = std::sqrt(sum_sq_rmse_con / static_cast<double>(streams_per_noise));
            ln_rmse_con[ni] = std::log(std::max(rms_con, 1e-30));
            if (arb_con <= arb_unc) ++out.h8_groups_pass;
        }
        const double sl = ols_slope_4(ln_s, ln_rmse_con);
        if (sl < out.h7_slope_min) out.h7_slope_min = sl;
        if (sl > out.h7_slope_max) out.h7_slope_max = sl;
        if (sl >= 0.8 && sl <= 1.2) ++out.h7_pass_count;
    }

    out.elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return out;
}

}  // namespace bojagi
