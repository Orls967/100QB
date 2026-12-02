#include "audit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void sh_track_col(double v, double *mn, double *mx) {
    if (v < *mn) *mn = v;
    if (v > *mx) *mx = v;
}

ShAuditSummary sh_audit_all_scenarios(const ShScenarioResult *results, uint32_t n_jobs) {
    ShAuditSummary sum;
    memset(&sum, 0, sizeof(sum));
    sum.total_scenarios = n_jobs;

    double mins[24], maxs[24];
    for (int c = 0; c < 24; ++c) {
        mins[c] = 1e30;
        maxs[c] = -1e30;
    }

    double s_lic = 0.0, s_sub = 0.0, s_rej = 0.0, s_los = 0.0, s_que = 0.0, s_hlth = 0.0;

    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        if (r->observed_pairs != SH_EXPECTED_PAIRS || r->missing_pairs != 0 || r->self_pairs != 0) {
            sum.pair_mismatch_count++;
        }
        sum.total_missing_pairs += r->missing_pairs;
        sum.total_self_pairs += r->self_pairs;
        if (!r->ledger_balanced) {
            sum.ledger_unbalanced_count++;
        }

        double vals[24] = {
            (double)r->dis_id, (double)r->qual_id, (double)r->cost_id,
            (double)r->cap_id, (double)r->con_id, (double)r->pol_id,
            (double)r->ledger.units_offered, (double)r->ledger.units_licensed,
            (double)r->ledger.units_sublicensed, (double)r->ledger.units_rejected,
            (double)r->ledger.units_lost, (double)r->ledger.units_queued,
            r->licensed_ratio, r->sublicense_ratio, r->rejection_ratio,
            r->loss_ratio, r->queued_ratio, r->rights_conflict_reject_ratio,
            r->royalty_leakage_idx, r->dispute_idx, r->owner_platform_conflict_idx,
            r->transaction_cost_k, r->royalty_gini, r->federation_health_score
        };

        for (int c = 0; c < 24; ++c) {
            if (!isfinite(vals[c])) {
                sum.non_finite_count++;
            } else {
                sh_track_col(vals[c], &mins[c], &maxs[c]);
            }
        }

        if (r->licensed_ratio < 0.0 || r->licensed_ratio > 1.0 ||
            r->sublicense_ratio < 0.0 || r->sublicense_ratio > 1.0 ||
            r->rejection_ratio < 0.0 || r->rejection_ratio > 1.0 ||
            r->loss_ratio < 0.0 || r->loss_ratio > 1.0 ||
            r->queued_ratio < 0.0 || r->queued_ratio > 1.0 ||
            r->royalty_gini < 0.0 || r->royalty_gini > 1.0 ||
            r->federation_health_score < 0.0 || r->federation_health_score > 1.0) {
            sum.out_of_bounds_count++;
        }

        s_lic += r->licensed_ratio;
        s_sub += r->sublicense_ratio;
        s_rej += r->rejection_ratio;
        s_los += r->loss_ratio;
        s_que += r->queued_ratio;
        s_hlth += r->federation_health_score;
    }

    if (n_jobs > 1) {
        for (int c = 0; c < 24; ++c) {
            if (fabs(maxs[c] - mins[c]) < 1e-12) {
                sum.constant_columns_count++;
            }
        }
    }

    double denom = (n_jobs > 0) ? (double)n_jobs : 1.0;
    sum.mean_licensed_ratio = s_lic / denom;
    sum.mean_sublicense_ratio = s_sub / denom;
    sum.mean_rejection_ratio = s_rej / denom;
    sum.mean_loss_ratio = s_los / denom;
    sum.mean_queued_ratio = s_que / denom;
    sum.mean_health_score = s_hlth / denom;
    return sum;
}

bool sh_write_audits_json(const char *out_dir, const ShAuditSummary *sum) {
    char path[512];
    snprintf(path, sizeof(path), "%s/audits.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;
    fprintf(fp, "{\n");
    fprintf(fp, "  \"total_scenarios\": %u,\n", sum->total_scenarios);
    fprintf(fp, "  \"pair_mismatch_count\": %u,\n", sum->pair_mismatch_count);
    fprintf(fp, "  \"total_missing_pairs\": %llu,\n", (unsigned long long)sum->total_missing_pairs);
    fprintf(fp, "  \"total_self_pairs\": %llu,\n", (unsigned long long)sum->total_self_pairs);
    fprintf(fp, "  \"ledger_unbalanced_count\": %u,\n", sum->ledger_unbalanced_count);
    fprintf(fp, "  \"non_finite_count\": %u,\n", sum->non_finite_count);
    fprintf(fp, "  \"out_of_bounds_count\": %u,\n", sum->out_of_bounds_count);
    fprintf(fp, "  \"constant_columns_count\": %u,\n", sum->constant_columns_count);
    fprintf(fp, "  \"vacuous_flags_count\": %u,\n", sum->vacuous_flags_count);
    fprintf(fp, "  \"mean_licensed_ratio\": %.6f,\n", sum->mean_licensed_ratio);
    fprintf(fp, "  \"mean_sublicense_ratio\": %.6f,\n", sum->mean_sublicense_ratio);
    fprintf(fp, "  \"mean_rejection_ratio\": %.6f,\n", sum->mean_rejection_ratio);
    fprintf(fp, "  \"mean_loss_ratio\": %.6f,\n", sum->mean_loss_ratio);
    fprintf(fp, "  \"mean_queued_ratio\": %.6f,\n", sum->mean_queued_ratio);
    fprintf(fp, "  \"mean_health_score\": %.6f\n", sum->mean_health_score);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}
