#include "audit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static bool is_finite_d(double x) {
    return isfinite(x) != 0;
}

SyAuditSummary sy_audit_all_scenarios(const SyScenarioRow *rows, uint32_t n_rows) {
    SyAuditSummary s;
    memset(&s, 0, sizeof(s));
    s.checked_rows = n_rows;
    if (n_rows == 0U) return s;

    int64_t i_min[6], i_max[6];
    double d_min[9], d_max[9];
    for (int k = 0; k < 6; ++k) {
        i_min[k] = INT64_MAX;
        i_max[k] = INT64_MIN;
    }
    for (int k = 0; k < 9; ++k) {
        d_min[k] = 1e300;
        d_max[k] = -1e300;
    }

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];

        if (r->observed_pairs != SY_NUM_PAIRS) s.pair_mismatch++;
        if (r->missing_pairs != 0U) s.missing_pairs_total += r->missing_pairs;
        if (r->self_pairs != 0U) s.self_pairs_total += r->self_pairs;
        s.eco_unbalanced += r->unbalanced_eco_count;

        int64_t out_sum = r->quota_served + r->quota_diverted +
                          r->quota_rejected + r->quota_noshow + r->quota_waitlisted;
        if (r->quota_offered <= 0 || out_sum != r->quota_offered) {
            s.unbalanced_ledger++;
        }

        int64_t ivals[6] = {
            r->quota_offered, r->quota_served, r->quota_diverted,
            r->quota_rejected, r->quota_noshow, r->quota_waitlisted
        };
        for (int k = 0; k < 6; ++k) {
            if (ivals[k] < i_min[k]) i_min[k] = ivals[k];
            if (ivals[k] > i_max[k]) i_max[k] = ivals[k];
        }

        double dvals[9] = {
            r->served_ratio, r->diverted_ratio, r->overcrowding_idx,
            r->eco_damage_idx, r->resident_conflict_idx, r->experience_quality,
            r->service_cost_k, r->equity_gini, r->satoyama_resilience
        };
        for (int k = 0; k < 9; ++k) {
            if (!is_finite_d(dvals[k])) {
                s.non_finite++;
            } else {
                if (dvals[k] < d_min[k]) d_min[k] = dvals[k];
                if (dvals[k] > d_max[k]) d_max[k] = dvals[k];
            }
        }

        if (r->served_ratio < -1e-9 || r->served_ratio > 1.0 + 1e-9 ||
            r->equity_gini < -1e-9 || r->equity_gini > 1.0 + 1e-9 ||
            r->satoyama_resilience < -1e-9 || r->satoyama_resilience > 1.0 + 1e-9) {
            s.oob++;
        }
    }

    static const char *i_names[6] = {
        "quota_offered", "quota_served", "quota_diverted",
        "quota_rejected", "quota_noshow", "quota_waitlisted"
    };
    static const char *d_names[9] = {
        "served_ratio", "diverted_ratio", "overcrowding_idx",
        "eco_damage_idx", "resident_conflict_idx", "experience_quality",
        "service_cost_k", "equity_gini", "satoyama_resilience"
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
    for (int k = 0; k < 9; ++k) {
        if ((d_max[k] - d_min[k]) <= 1e-12) {
            s.constant_columns++;
            if (strlen(s.constant_col_names) + 36 < sizeof(s.constant_col_names)) {
                if (s.constant_col_names[0] != '\0') strcat(s.constant_col_names, ",");
                strcat(s.constant_col_names, d_names[k]);
            }
        }
    }

    if (n_rows >= SY_SMALL_SCENARIOS && (d_max[8] - d_min[8]) < 1e-4) {
        s.vacuous_flags++;
        strcat(s.vacuous_flag_names, "degenerate_resilience");
    }

    return s;
}

SyAnalyticsSummary sy_compute_analytics(const SyRegistry *reg,
                                        const SyScenarioRow *rows,
                                        uint32_t n_rows,
                                        const SyEcoAgg *eco_agg) {
    SyAnalyticsSummary a;
    memset(&a, 0, sizeof(a));

    for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
        a.eco_metrics[eco] = sy_compute_ecosystem_metric(
            &reg->ecosystems[eco],
            &eco_agg->eco_ledger[eco],
            eco_agg->eco_drej_ph[eco],
            eco_agg->eco_conflict[eco]);
    }

    for (uint32_t i = 0; i < SY_NUM_ECOSYSTEMS; ++i) {
        bool unique = true;
        for (uint32_t j = 0; j < i; ++j) {
            double d1 = fabs(a.eco_metrics[i].served_ratio - a.eco_metrics[j].served_ratio);
            double d2 = fabs(a.eco_metrics[i].specific_metric_bp - a.eco_metrics[j].specific_metric_bp);
            if (d1 < 1e-5 && d2 < 0.5) {
                unique = false;
                break;
            }
        }
        if (unique) a.distinct_ecosystems++;
    }

    uint32_t pol_cnt[SY_NUM_POLICIES] = {0};
    uint32_t dis_cnt[SY_NUM_DISRUPTIONS] = {0};
    uint32_t qual_cnt[SY_NUM_QUALITIES] = {0};

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        a.policy_mean_resilience[r->pol_id] += r->satoyama_resilience;
        a.policy_mean_cost_k[r->pol_id] += r->service_cost_k;
        pol_cnt[r->pol_id]++;

        a.dis_mean_resilience[r->dis_id] += r->satoyama_resilience;
        dis_cnt[r->dis_id]++;

        a.qual_mean_resilience[r->qual_id] += r->satoyama_resilience;
        qual_cnt[r->qual_id]++;
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (pol_cnt[p] > 0U) {
            a.policy_mean_resilience[p] /= (double)pol_cnt[p];
            a.policy_mean_cost_k[p] /= (double)pol_cnt[p];
        }
    }
    for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
        if (dis_cnt[d] > 0U) a.dis_mean_resilience[d] /= (double)dis_cnt[d];
    }
    for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
        if (qual_cnt[q] > 0U) a.qual_mean_resilience[q] /= (double)qual_cnt[q];
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        bool dominated = false;
        for (uint32_t q = 0; q < SY_NUM_POLICIES; ++q) {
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
