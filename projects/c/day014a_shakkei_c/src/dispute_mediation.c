#include "dispute_mediation.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

ShDisputeMediationReport sh_build_dispute_mediation_report(const ShScenarioResult *results, uint32_t n_jobs,
                                                           const ShRegistry *reg, const ShPairTable *pt) {
    ShDisputeMediationReport dm;
    memset(&dm, 0, sizeof(dm));

    int pol_cnt[SH_NUM_POLICIES] = {0};
    int dis_cnt[SH_NUM_DISRUPTIONS] = {0};
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        if (r->pol_id < SH_NUM_POLICIES) {
            dm.pol_dispute_mean[r->pol_id] += r->dispute_idx;
            pol_cnt[r->pol_id]++;
        }
        if (r->dis_id < SH_NUM_DISRUPTIONS) {
            dm.dis_dispute_mean[r->dis_id] += r->dispute_idx;
            dis_cnt[r->dis_id]++;
        }
    }
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        if (pol_cnt[p] > 0) dm.pol_dispute_mean[p] /= (double)pol_cnt[p];
    }
    for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
        if (dis_cnt[d] > 0) dm.dis_dispute_mean[d] /= (double)dis_cnt[d];
    }

    int64_t fam_sum[SH_NUM_FAMILIES] = {0};
    int64_t fam_cnt[SH_NUM_FAMILIES] = {0};
    for (uint32_t k = 0; k < pt->count; k += 8U) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint8_t fam = reg->roles[reg->entities[s].role_id].family_id;
        uint64_t noise = sh_pair_noise_u64(s, d, 1, 0);
        ShPairEvalResult pr = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], 2, 5, 2, 2, 1, 0, noise);
        fam_sum[fam] += pr.owner_platform_conflict_bp;
        fam_cnt[fam]++;
    }

    dm.min_family_conflict = 1.0;
    dm.max_family_conflict = 0.0;
    for (int f = 0; f < SH_NUM_FAMILIES; ++f) {
        double v = (fam_cnt[f] > 0) ? ((double)fam_sum[f] / ((double)fam_cnt[f] * 10000.0)) : 0.0;
        dm.family_conflict_idx[f] = v;
        if (v < dm.min_family_conflict) dm.min_family_conflict = v;
        if (v > dm.max_family_conflict) dm.max_family_conflict = v;
    }

    dm.mediation_stress_reduction = dm.pol_dispute_mean[0] - dm.pol_dispute_mean[7];
    dm.mediation_invariants_ok = isfinite(dm.mediation_stress_reduction) &&
                                 isfinite(dm.min_family_conflict) &&
                                 isfinite(dm.max_family_conflict);
    return dm;
}

bool sh_verify_dispute_mediation_invariants(const ShDisputeMediationReport *dm) {
    if (!dm->mediation_invariants_ok) return false;
    for (int f = 0; f < SH_NUM_FAMILIES; ++f) {
        if (!isfinite(dm->family_conflict_idx[f]) || dm->family_conflict_idx[f] < 0.0 ||
            dm->family_conflict_idx[f] > 1.0) {
            return false;
        }
    }
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        if (!isfinite(dm->pol_dispute_mean[p]) || dm->pol_dispute_mean[p] < 0.0 ||
            dm->pol_dispute_mean[p] > 1.0) {
            return false;
        }
    }
    return true;
}

bool sh_write_dispute_mediation_json(const char *out_dir, const ShDisputeMediationReport *dm) {
    char path[512];
    snprintf(path, sizeof(path), "%s/dispute_mediation.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"mediation_stress_reduction\": %.6f,\n", dm->mediation_stress_reduction);
    fprintf(fp, "  \"min_family_conflict\": %.6f,\n", dm->min_family_conflict);
    fprintf(fp, "  \"max_family_conflict\": %.6f,\n", dm->max_family_conflict);
    fprintf(fp, "  \"pol_dispute_mean\": [");
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        fprintf(fp, "%.6f%s", dm->pol_dispute_mean[p], (p == SH_NUM_POLICIES - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return true;
}
