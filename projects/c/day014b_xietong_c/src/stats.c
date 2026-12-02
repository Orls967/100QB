#include "stats.h"
#include "registry.h"

#include <math.h>
#include <string.h>

XtPairedStats xt_stats_paired(const double *diffs, int n) {
    XtPairedStats ps;
    memset(&ps, 0, sizeof(ps));
    if (n <= 0) { ps.is_hampa = true; return ps; }

    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += diffs[i];
    ps.mean = sum / (double)n;

    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double dv = diffs[i] - ps.mean;
        ss += dv * dv;
    }
    ps.sd = (n > 1) ? sqrt(ss / (double)(n - 1)) : 0.0;
    ps.se = ps.sd / sqrt((double)n);
    ps.ci95 = 1.96 * ps.se;
    ps.t_stat = (ps.se >= XT_SE_FLOOR) ? (ps.mean / ps.se) : 0.0;
    ps.cohen_d = (ps.sd >= XT_SE_FLOOR) ? (ps.mean / ps.sd) : 0.0;
    ps.is_hampa = (ps.se < XT_SE_FLOOR) || (fabs(ps.t_stat) > 1000.0) || (fabs(ps.cohen_d) > 50.0);
    return ps;
}

static void xt_ranks(const double *v, double *r, int n) {
    for (int i = 0; i < n; ++i) {
        int less = 0, eq = 0;
        for (int j = 0; j < n; ++j) {
            if (v[j] < v[i]) less++;
            else if (v[j] == v[i]) eq++;
        }
        r[i] = (double)less + 0.5 * (double)(eq + 1);
    }
}

double xt_stats_spearman_rho(const double *x, const double *y, int n) {
    if (n <= 1 || n > 64) return 0.0;
    double rx[64], ry[64];
    xt_ranks(x, rx, n);
    xt_ranks(y, ry, n);
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < n; ++i) { mx += rx[i]; my += ry[i]; }
    mx /= (double)n; my /= (double)n;
    double num = 0.0, dx2 = 0.0, dy2 = 0.0;
    for (int i = 0; i < n; ++i) {
        double a = rx[i] - mx, b = ry[i] - my;
        num += a * b; dx2 += a * a; dy2 += b * b;
    }
    double den = sqrt(dx2 * dy2);
    return (den > 1e-12) ? (num / den) : 0.0;
}
