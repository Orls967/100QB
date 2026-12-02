#include "stats.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static double norm_cdf(double z) {
    return 0.5 * erfc(-z * 0.7071067811865475);
}

void ph_stat_eval_paired(const double *a, const double *b, int n, double threshold,
                         int direction, PhStatResult *out) {
    memset(out, 0, sizeof(*out));
    out->n = n;
    if (n < 2) {
        snprintf(out->status, sizeof(out->status), "belum diketahui");
        return;
    }

    double sum = 0.0;
    for (int i = 0; i < n; ++i) {
        sum += (a[i] - b[i]);
    }
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = (a[i] - b[i]) - mean;
        ss += d * d;
    }
    double sd = sqrt(ss / (double)(n - 1));
    double se = sd / sqrt((double)n);
    double scale = fabs(mean) > 1.0 ? fabs(mean) : 1.0;

    out->mean = mean;
    out->sd = sd;
    out->se = se;
    out->ci95_half = 1.96 * se;

    if (!isfinite(se) || se <= PH_SE_FLOOR_REL * scale) {
        out->t_stat = 0.0;
        out->effect_size = 0.0;
        out->power_est = 0.0;
        snprintf(out->status, sizeof(out->status), "hampa");
        return;
    }

    out->t_stat = mean / se;
    out->effect_size = (sd > 1e-12) ? (mean / sd) : 0.0;
    double abs_t = fabs(out->t_stat);
    out->power_est = ph_clamp_f64(norm_cdf(abs_t - 1.96) + norm_cdf(-abs_t - 1.96), 0.0, 1.0);

    int ok = 0;
    if (direction < 0) {
        ok = (mean < threshold && out->t_stat <= -3.0);
    } else if (direction > 0) {
        ok = (mean > threshold && out->t_stat >= 3.0);
    } else {
        /* Negative control: must NOT show a large significant drop below -threshold */
        ok = !(mean <= -fabs(threshold) && out->t_stat <= -3.0);
    }
    snprintf(out->status, sizeof(out->status), "%s", ok ? "tercapai" : "belum tercapai");
}

void ph_stat_eval_one_sample(const double *x, int n, double mu0, PhStatResult *out) {
    memset(out, 0, sizeof(*out));
    out->n = n;
    if (n < 2) {
        snprintf(out->status, sizeof(out->status), "belum diketahui");
        return;
    }
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += x[i];
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = x[i] - mean;
        ss += d * d;
    }
    double sd = sqrt(ss / (double)(n - 1));
    double se = sd / sqrt((double)n);
    double scale = fabs(mean) > 1.0 ? fabs(mean) : 1.0;

    out->mean = mean;
    out->sd = sd;
    out->se = se;
    out->ci95_half = 1.96 * se;
    if (!isfinite(se) || se <= PH_SE_FLOOR_REL * scale) {
        snprintf(out->status, sizeof(out->status), "hampa");
        return;
    }
    out->t_stat = (mean - mu0) / se;
    out->effect_size = (sd > 1e-12) ? ((mean - mu0) / sd) : 0.0;
    out->power_est = ph_clamp_f64(norm_cdf(fabs(out->t_stat) - 1.96), 0.0, 1.0);
    snprintf(out->status, sizeof(out->status), "%s", (fabs(out->t_stat) >= 3.0) ? "tercapai" : "belum tercapai");
}

double ph_stat_spearman_rank(const double *x, const double *y, int n) {
    if (n < 2) return 0.0;
    double rx[128], ry[128];
    if (n > 128) n = 128;
    for (int i = 0; i < n; ++i) {
        double cx = 1.0, cy = 1.0;
        for (int j = 0; j < n; ++j) {
            if (x[j] < x[i]) cx += 1.0;
            if (y[j] < y[i]) cy += 1.0;
        }
        rx[i] = cx;
        ry[i] = cy;
    }
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < n; ++i) {
        mx += rx[i];
        my += ry[i];
    }
    mx /= (double)n;
    my /= (double)n;
    double num = 0.0, dx2 = 0.0, dy2 = 0.0;
    for (int i = 0; i < n; ++i) {
        double dx = rx[i] - mx;
        double dy = ry[i] - my;
        num += dx * dy;
        dx2 += dx * dx;
        dy2 += dy * dy;
    }
    double den = sqrt(dx2 * dy2);
    return (den > 1e-12) ? (num / den) : 0.0;
}
