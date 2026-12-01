#include "audit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static bool is_finite_d(double x) {
    return isfinite(x) != 0;
}

DjAuditSummary dj_audit_all_scenarios(const DjScenarioRow *rows, uint32_t n_rows) {
    DjAuditSummary s;
    memset(&s, 0, sizeof(s));
    s.checked_rows = n_rows;

    if (n_rows == 0U) return s;

    int64_t i_min[6], i_max[6];
    double d_min[12], d_max[12];
    for (int k = 0; k < 6; ++k) {
        i_min[k] = INT64_MAX;
        i_max[k] = INT64_MIN;
    }
    for (int k = 0; k < 12; ++k) {
        d_min[k] = 1e300;
        d_max[k] = -1e300;
    }

    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];

        if (r->observed_pairs != DJ_NUM_PAIRS) s.pair_mismatch++;
        if (r->missing_pairs != 0U) s.missing_pairs_total += r->missing_pairs;
        if (r->self_pairs != 0U) s.self_pairs_total += r->self_pairs;
        s.eco_unbalanced += r->unbalanced_eco_count;

        int64_t out_sum = r->vol_utilized_kl + r->vol_recycled_kl +
                          r->vol_rejected_kl + r->vol_lost_kl + r->vol_stored_kl;
        if (r->vol_offered_kl <= 0 || out_sum != r->vol_offered_kl) {
            s.unbalanced_ledger++;
        }

        int64_t ivals[6] = {
            r->vol_offered_kl, r->vol_utilized_kl, r->vol_recycled_kl,
            r->vol_rejected_kl, r->vol_lost_kl, r->vol_stored_kl
        };
        for (int k = 0; k < 6; ++k) {
            if (ivals[k] < i_min[k]) i_min[k] = ivals[k];
            if (ivals[k] > i_max[k]) i_max[k] = ivals[k];
        }

        double dvals[12] = {
            r->utilization_ratio, r->recycle_ratio, r->rejection_ratio,
            r->loss_ratio, r->storage_ratio, r->quality_compliance_ratio,
            r->salt_intrusion_idx, r->crop_failure_idx,
            r->upstream_downstream_conflict_idx, r->conveyance_cost_k,
            r->equity_gini, r->basin_resilience_score
        };
        for (int k = 0; k < 12; ++k) {
            if (!is_finite_d(dvals[k])) {
                s.non_finite++;
            } else {
                if (dvals[k] < d_min[k]) d_min[k] = dvals[k];
                if (dvals[k] > d_max[k]) d_max[k] = dvals[k];
            }
        }

        if (r->utilization_ratio < -1e-9 || r->utilization_ratio > 1.0 + 1e-9 ||
            r->equity_gini < -1e-9 || r->equity_gini > 1.0 + 1e-9 ||
            r->basin_resilience_score < -1e-9 || r->basin_resilience_score > 1.0 + 1e-9) {
            s.oob++;
        }
    }

    static const char *i_names[6] = {
        "vol_offered_kl", "vol_utilized_kl", "vol_recycled_kl",
        "vol_rejected_kl", "vol_lost_kl", "vol_stored_kl"
    };
    static const char *d_names[12] = {
        "utilization_ratio", "recycle_ratio", "rejection_ratio",
        "loss_ratio", "storage_ratio", "quality_compliance_ratio",
        "salt_intrusion_idx", "crop_failure_idx",
        "upstream_downstream_conflict_idx", "conveyance_cost_k",
        "equity_gini", "basin_resilience_score"
    };

    for (int k = 0; k < 6; ++k) {
        if (i_max[k] == i_min[k]) {
            s.constant_columns++;
            if (strlen(s.constant_col_names) + 32 < sizeof(s.constant_col_names)) {
                if (s.constant_col_names[0] != '\0') strcat(s.constant_col_names, ",");
                strcat(s.constant_col_names, i_names[k]);
            }
        }
    }
    for (int k = 0; k < 12; ++k) {
        if ((d_max[k] - d_min[k]) <= 1e-12) {
            s.constant_columns++;
            if (strlen(s.constant_col_names) + 40 < sizeof(s.constant_col_names)) {
                if (s.constant_col_names[0] != '\0') strcat(s.constant_col_names, ",");
                strcat(s.constant_col_names, d_names[k]);
            }
        }
    }

    if (n_rows >= DJ_SMALL_SCENARIOS) {
        if (d_max[11] - d_min[11] < 1e-4) {
            s.vacuous_flags++;
            strcat(s.vacuous_flag_names, "degenerate_resilience_score");
        }
    }

    return s;
}

DjAnalyticsSummary dj_compute_analytics(const DjRegistry *reg,
                                        const DjScenarioRow *rows,
                                        uint32_t n_rows,
                                        const DjEcoAgg *eco_agg) {
    DjAnalyticsSummary a;
    memset(&a, 0, sizeof(a));

    for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
        a.eco_metrics[eco] = dj_compute_ecosystem_metric(
            &reg->ecosystems[eco],
            &eco_agg->eco_ledger[eco],
            eco_agg->eco_qrej_kl[eco],
            eco_agg->eco_conflict[eco]);
    }

    /* Count substantively distinct ecosystems */
    for (uint32_t i = 0; i < DJ_NUM_ECOSYSTEMS; ++i) {
        bool unique = true;
        for (uint32_t j = 0; j < i; ++j) {
            double d1 = fabs(a.eco_metrics[i].utilization_ratio - a.eco_metrics[j].utilization_ratio);
            double d2 = fabs(a.eco_metrics[i].specific_metric_bp - a.eco_metrics[j].specific_metric_bp);
            if (d1 < 1e-5 && d2 < 0.5) {
                unique = false;
                break;
            }
        }
        if (unique) a.distinct_ecosystems++;
    }

    uint32_t pol_cnt[DJ_NUM_POLICIES] = {0};
    uint32_t dis_cnt[DJ_NUM_DISRUPTIONS] = {0};
    uint32_t qual_cnt[DJ_NUM_QUALITIES] = {0};

    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];
        a.policy_mean_resilience[r->pol_id] += r->basin_resilience_score;
        a.policy_mean_cost_k[r->pol_id] += r->conveyance_cost_k;
        pol_cnt[r->pol_id]++;

        a.dis_mean_resilience[r->dis_id] += r->basin_resilience_score;
        dis_cnt[r->dis_id]++;

        a.qual_mean_resilience[r->qual_id] += r->basin_resilience_score;
        qual_cnt[r->qual_id]++;
    }

    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        if (pol_cnt[p] > 0U) {
            a.policy_mean_resilience[p] /= (double)pol_cnt[p];
            a.policy_mean_cost_k[p] /= (double)pol_cnt[p];
        }
    }
    for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
        if (dis_cnt[d] > 0U) a.dis_mean_resilience[d] /= (double)dis_cnt[d];
    }
    for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
        if (qual_cnt[q] > 0U) a.qual_mean_resilience[q] /= (double)qual_cnt[q];
    }

    /* Pareto frontier on (min cost, max resilience) */
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        bool dominated = false;
        for (uint32_t q = 0; q < DJ_NUM_POLICIES; ++q) {
            if (p == q) continue;
            if (a.policy_mean_cost_k[q] <= a.policy_mean_cost_k[p] &&
                a.policy_mean_resilience[q] >= a.policy_mean_resilience[p] &&
                (a.policy_mean_cost_k[q] < a.policy_mean_cost_k[p] ||
                 a.policy_mean_resilience[q] > a.policy_mean_resilience[p])) {
                dominated = true;
                break;
            }
        }
        a.policy_pareto[p] = !dominated;
    }

    return a;
}
