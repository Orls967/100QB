#include "stats.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static double sh_norm_cdf(double z) {
    return 0.5 * erfc(-z * 0.7071067811865475244);
}

ShPairedStats sh_stats_paired(const double *diffs, int n) {
    ShPairedStats ps;
    memset(&ps, 0, sizeof(ps));
    if (n <= 0) {
        ps.is_hampa = true;
        return ps;
    }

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
    ps.t_stat = (ps.se >= SH_SE_FLOOR) ? (ps.mean / ps.se) : 0.0;
    ps.cohen_d = (ps.sd >= SH_SE_FLOOR) ? (ps.mean / ps.sd) : 0.0;
    ps.is_hampa = (ps.se < SH_SE_FLOOR) || (fabs(ps.t_stat) > 1000.0) || (fabs(ps.cohen_d) > 50.0);

    if (!ps.is_hampa) {
        double ncp = fabs(ps.t_stat);
        ps.power_approx = sh_norm_cdf(ncp - 1.96);
    }
    return ps;
}

static void sh_compute_ranks(const double *vals, double *ranks, int n) {
    for (int i = 0; i < n; ++i) {
        int less = 0, eq = 0;
        for (int j = 0; j < n; ++j) {
            if (vals[j] < vals[i]) less++;
            else if (vals[j] == vals[i]) eq++;
        }
        ranks[i] = (double)less + 0.5 * (double)(eq + 1);
    }
}

double sh_stats_spearman_rho(const double *x, const double *y, int n) {
    if (n <= 1 || n > 64) return 0.0;
    double rx[64], ry[64];
    sh_compute_ranks(x, rx, n);
    sh_compute_ranks(y, ry, n);

    double mx = 0.0, my = 0.0;
    for (int i = 0; i < n; ++i) {
        mx += rx[i];
        my += ry[i];
    }
    mx /= (double)n;
    my /= (double)n;

    double num = 0.0, dx2 = 0.0, dy2 = 0.0;
    for (int i = 0; i < n; ++i) {
        double a = rx[i] - mx;
        double b = ry[i] - my;
        num += a * b;
        dx2 += a * a;
        dy2 += b * b;
    }
    double den = sqrt(dx2 * dy2);
    if (den <= 1e-12) return 0.0;
    double rho = num / den;
    if (rho < -1.0) rho = -1.0;
    if (rho > 1.0) rho = 1.0;
    return rho;
}

double sh_stats_replication_drift_pct(const double *vals, int n_full) {
    if (n_full < 4) return 0.0;
    int half = n_full / 2;
    double m_half = 0.0, m_full = 0.0;
    for (int i = 0; i < half; ++i) m_half += vals[i];
    for (int i = 0; i < n_full; ++i) m_full += vals[i];
    m_half /= (double)half;
    m_full /= (double)n_full;
    if (fabs(m_full) < 1e-12) return 0.0;
    return fabs(m_half - m_full) / fabs(m_full) * 100.0;
}

ShStatsReport sh_build_stats_report(const double eco_lic_ratios[SH_NUM_ECOSYSTEMS],
                                    const double crn_p8_vals[], int n_crn) {
    ShStatsReport sr;
    memset(&sr, 0, sizeof(sr));

    double meta_req[SH_NUM_ECOSYSTEMS];
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        meta_req[e] = (double)k_ecosystems[e].meta_req_bp;
    }

    sr.spearman_meta_vs_lic = sh_stats_spearman_rho(meta_req, eco_lic_ratios, SH_NUM_ECOSYSTEMS);
    if (crn_p8_vals && n_crn > 0) {
        sr.max_drift_24_48_pct = sh_stats_replication_drift_pct(crn_p8_vals, n_crn);
        ShPairedStats ps = sh_stats_paired(crn_p8_vals, n_crn);
        sr.crn_power_p8 = ps.power_approx;
    }

    sr.stats_invariants_ok = isfinite(sr.spearman_meta_vs_lic) &&
                             isfinite(sr.max_drift_24_48_pct) &&
                             isfinite(sr.crn_power_p8);
    return sr;
}

bool sh_verify_stats_invariants(const ShStatsReport *sr) {
    if (!sr->stats_invariants_ok) return false;
    if (sr->spearman_meta_vs_lic < -1.0 || sr->spearman_meta_vs_lic > 1.0) return false;
    if (sr->max_drift_24_48_pct < 0.0) return false;
    if (sr->crn_power_p8 < 0.0 || sr->crn_power_p8 > 1.0) return false;
    return true;
}

bool sh_write_stats_summary_json(const char *out_dir, const ShStatsReport *sr) {
    char path[512];
    snprintf(path, sizeof(path), "%s/stats_summary.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"spearman_meta_vs_lic\": %.6f,\n", sr->spearman_meta_vs_lic);
    fprintf(fp, "  \"max_drift_24_48_pct\": %.4f,\n", sr->max_drift_24_48_pct);
    fprintf(fp, "  \"crn_power_p8\": %.6f\n", sr->crn_power_p8);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}
