#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static void compute_mean_sd(const double *x, int n, double *out_mean, double *out_sd) {
    if (n <= 0) {
        *out_mean = 0.0;
        *out_sd = 0.0;
        return;
    }
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += x[i];
    double mean = sum / (double)n;
    double sq = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = x[i] - mean;
        sq += d * d;
    }
    double sd = (n > 1) ? sqrt(sq / (double)(n - 1)) : 0.0;
    *out_mean = mean;
    *out_sd = sd;
}

static double normal_cdf(double z) {
    return 0.5 * (1.0 + erf(z * 0.70710678118654752440));
}

double ng_stats_student_t_pvalue_two_sided(double t_abs, double df) {
    if (!isfinite(t_abs) || df <= 0.0) return 1.0;
    if (t_abs < 0.0) t_abs = -t_abs;
    if (t_abs < 1e-12) return 1.0;
    /* Wallace approximation for Student-t to standard normal z */
    double z = sqrt(df * log1p((t_abs * t_abs) / df));
    double corr = 1.0 - 1.0 / (4.0 * df);
    if (corr < 0.5) corr = 0.5;
    double p = 2.0 * (1.0 - normal_cdf(z * corr));
    if (p < 0.0) p = 0.0;
    if (p > 1.0) p = 1.0;
    return p;
}

double ng_stats_statistical_power(double effect_size, int n, double alpha) {
    if (n <= 1 || !isfinite(effect_size)) return 0.0;
    double z_crit = (alpha <= 0.01) ? 2.5758 : 1.95996;
    double ncp = fabs(effect_size) * sqrt((double)n);
    double pwr = 1.0 - normal_cdf(z_crit - ncp) + normal_cdf(-z_crit - ncp);
    if (pwr < 0.0) pwr = 0.0;
    if (pwr > 1.0) pwr = 1.0;
    return pwr;
}

NgStatResult ng_stats_eval_one_sample(const double *samples, int n, double h0, int direction) {
    NgStatResult res;
    res.n = n;
    double mean = 0.0, sd = 0.0;
    compute_mean_sd(samples, n, &mean, &sd);
    double se = (n > 0) ? (sd / sqrt((double)n)) : 0.0;
    res.mean = mean;
    res.sd = sd;
    res.se = se;

    double se_floor = NG_SE_FLOOR_REL * (fabs(mean) + 1e-12);
    if (n < 2 || se < se_floor || !isfinite(se)) {
        res.t_stat = 0.0;
        res.effect_size = 0.0;
        res.ci95_low = mean;
        res.ci95_high = mean;
        res.status = NG_STAT_HAMPA;
        return res;
    }

    res.t_stat = (mean - h0) / se;
    res.effect_size = (sd > 0.0) ? ((mean - h0) / sd) : 0.0;
    res.ci95_low = mean - 1.96 * se;
    res.ci95_high = mean + 1.96 * se;

    if (direction > 0) {
        res.status = (mean > h0 && res.t_stat > 2.5 && res.effect_size > 0.5) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    } else if (direction < 0) {
        res.status = (mean < h0 && res.t_stat < -2.5 && res.effect_size < -0.5) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    } else {
        res.status = (fabs(mean - h0) < 0.015) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    }
    return res;
}

NgStatResult ng_stats_eval_paired_diff(const double *a, const double *b, int n, double min_diff, int direction) {
    double diffs[128];
    int m = (n > 128) ? 128 : n;
    for (int i = 0; i < m; ++i) diffs[i] = a[i] - b[i];
    return ng_stats_eval_one_sample(diffs, m, min_diff, direction);
}

NgStatResult ng_stats_eval_welch_two_sample(const double *a, int na, const double *b, int nb,
                                            double min_diff, int direction) {
    NgStatResult res;
    res.n = (na < nb) ? na : nb;
    double ma = 0.0, sda = 0.0, mb = 0.0, sdb = 0.0;
    compute_mean_sd(a, na, &ma, &sda);
    compute_mean_sd(b, nb, &mb, &sdb);

    double diff = ma - mb;
    double va = (na > 0) ? ((sda * sda) / (double)na) : 0.0;
    double vb = (nb > 0) ? ((sdb * sdb) / (double)nb) : 0.0;
    double se = sqrt(va + vb);
    double pooled_sd = sqrt(0.5 * (sda * sda + sdb * sdb));

    res.mean = diff;
    res.sd = pooled_sd;
    res.se = se;

    double se_floor = NG_SE_FLOOR_REL * (fabs(diff) + 1e-12);
    if (na < 2 || nb < 2 || se < se_floor || !isfinite(se)) {
        res.t_stat = 0.0;
        res.effect_size = 0.0;
        res.ci95_low = diff;
        res.ci95_high = diff;
        res.status = NG_STAT_HAMPA;
        return res;
    }

    res.t_stat = (diff - min_diff) / se;
    res.effect_size = (pooled_sd > 1e-15) ? ((diff - min_diff) / pooled_sd) : 0.0;
    res.ci95_low = diff - 1.96 * se;
    res.ci95_high = diff + 1.96 * se;

    if (direction > 0) {
        res.status = (diff > min_diff && res.t_stat > 2.5 && res.effect_size > 0.5) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    } else if (direction < 0) {
        res.status = (diff < min_diff && res.t_stat < -2.5 && res.effect_size < -0.5) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    } else {
        res.status = (fabs(diff - min_diff) < 0.015) ? NG_STAT_TERCAPAI : NG_STAT_GAGAL;
    }
    return res;
}

const char *ng_stat_status_str(NgStatStatus s) {
    switch (s) {
        case NG_STAT_TERCAPAI: return "tercapai";
        case NG_STAT_GAGAL: return "gagal";
        case NG_STAT_HAMPA: return "hampa";
        default: return "gagal";
    }
}

double ng_stats_pearson(const double *x, const double *y, int n) {
    if (n < 2) return 0.0;
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < n; ++i) {
        mx += x[i];
        my += y[i];
    }
    mx /= (double)n;
    my /= (double)n;
    double num = 0.0, dx2 = 0.0, dy2 = 0.0;
    for (int i = 0; i < n; ++i) {
        double dx = x[i] - mx;
        double dy = y[i] - my;
        num += dx * dy;
        dx2 += dx * dx;
        dy2 += dy * dy;
    }
    double den = sqrt(dx2 * dy2);
    return (den > 1e-15) ? (num / den) : 0.0;
}

static void compute_ranks(const double *v, int n, double *ranks) {
    for (int i = 0; i < n; ++i) {
        int less = 0;
        int equal = 0;
        for (int j = 0; j < n; ++j) {
            if (v[j] < v[i]) less++;
            else if (v[j] == v[i]) equal++;
        }
        ranks[i] = (double)less + 0.5 * (double)(equal + 1);
    }
}

double ng_stats_spearman(const double *x, const double *y, int n) {
    if (n < 2 || n > 512) return 0.0;
    double rx[512];
    double ry[512];
    compute_ranks(x, n, rx);
    compute_ranks(y, n, ry);
    return ng_stats_pearson(rx, ry, n);
}

double ng_stats_convergence_drift_pct(const double *samples, int n_small, int n_full) {
    if (n_small <= 0 || n_full <= 0 || n_small > n_full) return 100.0;
    double m1 = 0.0, s1 = 0.0, m2 = 0.0, s2 = 0.0;
    compute_mean_sd(samples, n_small, &m1, &s1);
    compute_mean_sd(samples, n_full, &m2, &s2);
    double denom = fabs(m2) + 1e-12;
    return (fabs(m1 - m2) / denom) * 100.0;
}

static int cmp_boot_asc(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

void ng_stats_bootstrap_ci95(const double *x, int n, uint64_t seed, int resamples,
                             double *out_low, double *out_high) {
    if (!x || n <= 0 || resamples <= 0) {
        if (out_low) *out_low = 0.0;
        if (out_high) *out_high = 0.0;
        return;
    }
    int m = (resamples > 2000) ? 2000 : resamples;
    double *means = (double *)malloc((size_t)m * sizeof(double));
    if (!means) return;

    NgXoshiro256 rng;
    ng_rng_seed(&rng, seed);
    for (int b = 0; b < m; ++b) {
        double sum = 0.0;
        for (int i = 0; i < n; ++i) {
            uint64_t idx = ng_rng_next(&rng) % (uint64_t)n;
            sum += x[idx];
        }
        means[b] = sum / (double)n;
    }
    qsort(means, (size_t)m, sizeof(double), cmp_boot_asc);
    if (out_low) *out_low = means[(int)(0.025 * (double)(m - 1))];
    if (out_high) *out_high = means[(int)(0.975 * (double)(m - 1))];
    free(means);
}
