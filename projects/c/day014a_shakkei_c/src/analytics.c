#include "analytics.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

ShDeepAnalytics sh_compute_deep_analytics(const ShScenarioResult *results, uint32_t n_jobs,
                                          const ShRegistry *reg, const ShPairTable *pt) {
    ShDeepAnalytics da;
    memset(&da, 0, sizeof(da));

    int cnt_pd[SH_NUM_POLICIES][SH_NUM_DISRUPTIONS];
    int cnt_pq[SH_NUM_POLICIES][SH_NUM_QUALITIES];
    memset(cnt_pd, 0, sizeof(cnt_pd));
    memset(cnt_pq, 0, sizeof(cnt_pq));

    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        da.pol_dis_health[r->pol_id][r->dis_id] += r->federation_health_score;
        cnt_pd[r->pol_id][r->dis_id]++;
        da.pol_qual_lic[r->pol_id][r->qual_id] += r->licensed_ratio;
        cnt_pq[r->pol_id][r->qual_id]++;
    }

    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
            if (cnt_pd[p][d] > 0) da.pol_dis_health[p][d] /= (double)cnt_pd[p][d];
        }
        for (int q = 0; q < SH_NUM_QUALITIES; ++q) {
            if (cnt_pq[p][q] > 0) da.pol_qual_lic[p][q] /= (double)cnt_pq[p][q];
        }
    }

    /* Reference scenario step-bin & Theil/Atkinson inequality across 40 ecosystems */
    int64_t eco_roy[SH_NUM_ECOSYSTEMS] = {0};
    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        int bin = (int)(pt->step[k] / 75U);
        if (bin > 10) bin = 10;
        uint64_t noise = sh_pair_noise_u64(s, d, 0, 0);
        ShPairEvalResult pr = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], 0, 2, 2, 3, 0, 0, noise);
        da.step_bin_offered[bin] += pr.ledger.units_offered;
        da.step_bin_licensed[bin] += pr.ledger.units_licensed;
        eco_roy[reg->entities[d].eco_id] += pr.royalty_earned_k;
    }

    double sum = 0.0;
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        if (eco_roy[e] < 1) eco_roy[e] = 1;
        sum += (double)eco_roy[e];
    }
    double mean = sum / (double)SH_NUM_ECOSYSTEMS;
    double theil = 0.0;
    double geom_prod_log = 0.0;
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        double x = (double)eco_roy[e];
        double ratio = x / mean;
        if (ratio > 0.0) {
            theil += (ratio * log(ratio)) / (double)SH_NUM_ECOSYSTEMS;
        }
        geom_prod_log += log(x) / (double)SH_NUM_ECOSYSTEMS;
    }
    double geom_mean = exp(geom_prod_log);
    da.theil_index = (theil < 0.0) ? 0.0 : theil;
    da.atkinson_index = (mean > 0.0) ? (1.0 - geom_mean / mean) : 0.0;
    if (da.atkinson_index < 0.0) da.atkinson_index = 0.0;
    if (da.atkinson_index > 1.0) da.atkinson_index = 1.0;

    return da;
}

bool sh_verify_analytics_invariants(const ShDeepAnalytics *da) {
    if (!isfinite(da->theil_index) || da->theil_index < 0.0) return false;
    if (!isfinite(da->atkinson_index) || da->atkinson_index < 0.0 || da->atkinson_index > 1.0) return false;
    int64_t tot_off = 0;
    for (int b = 0; b < 11; ++b) {
        if (da->step_bin_offered[b] < 0 || da->step_bin_licensed[b] < 0) return false;
        if (da->step_bin_licensed[b] > da->step_bin_offered[b]) return false;
        tot_off += da->step_bin_offered[b];
    }
    return tot_off > 0;
}
