#include "audit.h"
#include "pairs.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

void kl_audit_scenarios(const kl_scenario_res_t *results, int n_jobs,
                        kl_audit_summary_t *out) {
    memset(out, 0, sizeof(*out));
    out->total_checked = n_jobs;

    double min_v[8], max_v[8];
    for (int k = 0; k < 8; k++) {
        min_v[k] = 1e30;
        max_v[k] = -1e30;
    }

    for (int i = 0; i < n_jobs; i++) {
        const kl_scenario_res_t *r = &results[i];
        if (r->observed_pairs != KL_EXPECTED_PAIRS || r->missing_pairs != 0 || r->self_pairs != 0) {
            out->pair_failures++;
        }
        if (!r->ledger_balanced) {
            out->ledger_failures++;
        }
        double vals[8] = {
            r->demand_fulfillment_pct,
            r->expired_per_1000,
            r->median_wait_hours,
            r->mean_route_dist_su,
            r->throughput_per_step,
            r->cluster_disparity_idx,
            r->low_match_alloc_ratio,
            r->far_cluster_fulfill_pct
        };
        for (int k = 0; k < 8; k++) {
            if (!isfinite(vals[k])) {
                out->non_finite_count++;
            } else {
                if (vals[k] < min_v[k]) min_v[k] = vals[k];
                if (vals[k] > max_v[k]) max_v[k] = vals[k];
            }
        }
        if (r->demand_fulfillment_pct < 0.0 || r->demand_fulfillment_pct > 100.0 ||
            r->far_cluster_fulfill_pct < 0.0 || r->far_cluster_fulfill_pct > 100.0 ||
            r->low_match_alloc_ratio < 0.0 || r->low_match_alloc_ratio > 1.0 ||
            r->cluster_disparity_idx < 0.0 || r->cluster_disparity_idx > 1.0) {
            out->oob_count++;
        }
    }

    for (int k = 0; k < 8; k++) {
        if (fabs(max_v[k] - min_v[k]) < 1e-12) {
            out->constant_columns++;
            out->vacuous_count++;
        }
    }
    if (out->vacuous_count == 0) {
        snprintf(out->vacuous_notes, sizeof(out->vacuous_notes), "none");
    } else {
        snprintf(out->vacuous_notes, sizeof(out->vacuous_notes),
                 "constant_cols=%d", out->vacuous_count);
    }
}

void kl_audit_policy_conservation(const kl_scenario_res_t *results, int n_jobs,
                                  kl_policy_audit_row_t *rows) {
    for (int p = 0; p < KL_NUM_POL; p++) {
        rows[p].pol_idx = p;
        rows[p].count = 0;
        rows[p].unbalanced = 0;
        rows[p].mean_fulfill_pct = 0.0;
        rows[p].mean_expired_per_1000 = 0.0;
        rows[p].mean_wait_hr = 0.0;
        rows[p].mean_dist_su = 0.0;
    }
    for (int i = 0; i < n_jobs; i++) {
        int p = results[i].pol_idx;
        if (p < 0 || p >= KL_NUM_POL) continue;
        rows[p].count++;
        if (!results[i].ledger_balanced) rows[p].unbalanced++;
        rows[p].mean_fulfill_pct += results[i].demand_fulfillment_pct;
        rows[p].mean_expired_per_1000 += results[i].expired_per_1000;
        rows[p].mean_wait_hr += results[i].median_wait_hours;
        rows[p].mean_dist_su += results[i].mean_route_dist_su;
    }
    for (int p = 0; p < KL_NUM_POL; p++) {
        if (rows[p].count > 0) {
            double c = (double)rows[p].count;
            rows[p].mean_fulfill_pct /= c;
            rows[p].mean_expired_per_1000 /= c;
            rows[p].mean_wait_hr /= c;
            rows[p].mean_dist_su /= c;
        }
    }
}
