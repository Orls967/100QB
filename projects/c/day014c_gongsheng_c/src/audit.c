#include "audit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

GsAuditSummary gs_audit_all_scenarios(const GsScenarioResult *results, uint32_t n_jobs) {
    GsAuditSummary sum;
    memset(&sum, 0, sizeof(sum));
    sum.total_scenarios = n_jobs;

    double mins[21], maxs[21];
    for (int c = 0; c < 21; ++c) { mins[c] = 1e30; maxs[c] = -1e30; }

    double s_occ = 0.0, s_sub = 0.0, s_rej = 0.0, s_los = 0.0, s_sto = 0.0;

    for (uint32_t i = 0; i < n_jobs; ++i) {
        const GsScenarioResult *r = &results[i];
        if (r->observed_pairs != GS_EXPECTED_PAIRS || r->missing_pairs != 0 || r->self_pairs != 0) {
            sum.pair_mismatch_count++;
        }
        sum.total_missing_pairs += r->missing_pairs;
        sum.total_self_pairs += r->self_pairs;
        if (!r->ledger_balanced) sum.ledger_unbalanced_count++;

        double vals[21] = {
            (double)r->dis_id, (double)r->hab_id, (double)r->cost_id,
            (double)r->cap_id, (double)r->con_id, (double)r->pol_id,
            (double)r->ledger.units_offered, (double)r->ledger.units_occupied,
            (double)r->ledger.units_sublet, (double)r->ledger.units_rejected,
            (double)r->ledger.units_lost, (double)r->ledger.units_stored,
            r->occupied_ratio, r->sublet_ratio, r->rejection_ratio,
            r->loss_ratio, r->stored_ratio, r->habitability_reject_ratio,
            r->arrears_idx, r->eviction_risk_idx, r->housing_gini
        };

        for (int c = 0; c < 21; ++c) {
            if (!isfinite(vals[c])) sum.non_finite_count++;
            else {
                if (vals[c] < mins[c]) mins[c] = vals[c];
                if (vals[c] > maxs[c]) maxs[c] = vals[c];
            }
        }
        if (r->occupied_ratio < 0.0 || r->occupied_ratio > 1.0 ||
            r->sublet_ratio < 0.0 || r->sublet_ratio > 1.0 ||
            r->rejection_ratio < 0.0 || r->rejection_ratio > 1.0 ||
            r->loss_ratio < 0.0 || r->loss_ratio > 1.0 ||
            r->stored_ratio < 0.0 || r->stored_ratio > 1.0 ||
            r->housing_gini < 0.0 || r->housing_gini > 1.0) {
            sum.out_of_bounds_count++;
        }
        s_occ += r->occupied_ratio; s_sub += r->sublet_ratio;
        s_rej += r->rejection_ratio; s_los += r->loss_ratio; s_sto += r->stored_ratio;
    }

    if (n_jobs > 1) {
        for (int c = 0; c < 21; ++c) {
            if (fabs(maxs[c] - mins[c]) < 1e-12) sum.constant_columns_count++;
        }
    }

    double d = (n_jobs > 0) ? (double)n_jobs : 1.0;
    sum.mean_occupied_ratio = s_occ / d;
    sum.mean_sublet_ratio = s_sub / d;
    sum.mean_rejection_ratio = s_rej / d;
    sum.mean_loss_ratio = s_los / d;
    sum.mean_stored_ratio = s_sto / d;
    return sum;
}

bool gs_write_audits_json(const char *out_dir, const GsAuditSummary *sum) {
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
    fprintf(fp, "  \"mean_occupied_ratio\": %.6f,\n", sum->mean_occupied_ratio);
    fprintf(fp, "  \"mean_sublet_ratio\": %.6f,\n", sum->mean_sublet_ratio);
    fprintf(fp, "  \"mean_rejection_ratio\": %.6f,\n", sum->mean_rejection_ratio);
    fprintf(fp, "  \"mean_loss_ratio\": %.6f,\n", sum->mean_loss_ratio);
    fprintf(fp, "  \"mean_stored_ratio\": %.6f\n", sum->mean_stored_ratio);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}
