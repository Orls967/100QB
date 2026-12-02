#include "royalty_report.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void sh_sort_desc(double *arr, int n) {
    for (int i = 1; i < n; ++i) {
        double key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] < key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

ShRoyaltyReport sh_build_royalty_report(const ShScenarioResult *results, uint32_t n_jobs,
                                        const ShRegistry *reg, const ShPairTable *pt) {
    ShRoyaltyReport rr;
    memset(&rr, 0, sizeof(rr));
    rr.scenarios_aggregated = n_jobs;

    int cnt_pd[SH_NUM_POLICIES][SH_NUM_DISRUPTIONS];
    int cnt_pq[SH_NUM_POLICIES][SH_NUM_QUALITIES];
    memset(cnt_pd, 0, sizeof(cnt_pd));
    memset(cnt_pq, 0, sizeof(cnt_pq));

    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        uint8_t p = r->pol_id;
        uint8_t d = r->dis_id;
        uint8_t q = r->qual_id;
        if (p < SH_NUM_POLICIES && d < SH_NUM_DISRUPTIONS) {
            rr.pol_dis_royalty[p][d] += (double)r->royalty_earned_k / 1000.0;
            rr.pol_dis_dispute[p][d] += r->dispute_idx;
            cnt_pd[p][d]++;
        }
        if (p < SH_NUM_POLICIES && q < SH_NUM_QUALITIES) {
            rr.pol_qual_licensed[p][q] += r->licensed_ratio;
            rr.pol_qual_conflict[p][q] += r->rights_conflict_reject_ratio;
            cnt_pq[p][q]++;
        }
        rr.total_royalty_k += r->royalty_earned_k;
        rr.total_tx_cost_k += r->tx_cost_k;
    }

    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
            if (cnt_pd[p][d] > 0) {
                rr.pol_dis_royalty[p][d] /= (double)cnt_pd[p][d];
                rr.pol_dis_dispute[p][d] /= (double)cnt_pd[p][d];
            }
        }
        for (int q = 0; q < SH_NUM_QUALITIES; ++q) {
            if (cnt_pq[p][q] > 0) {
                rr.pol_qual_licensed[p][q] /= (double)cnt_pq[p][q];
                rr.pol_qual_conflict[p][q] /= (double)cnt_pq[p][q];
            }
        }
    }

    int64_t eco_roy[SH_NUM_ECOSYSTEMS] = {0};
    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint64_t noise = sh_pair_noise_u64(s, d, 0, 0);
        ShPairEvalResult pr = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], 0, 2, 2, 3, 0, 8, noise);
        eco_roy[reg->entities[d].eco_id] += pr.royalty_earned_k;
    }

    double sum = 0.0;
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        if (eco_roy[e] < 1) eco_roy[e] = 1;
        sum += (double)eco_roy[e];
    }

    double mean = sum / (double)SH_NUM_ECOSYSTEMS;
    double hhi = 0.0;
    double theil_t = 0.0;
    double theil_l = 0.0;
    double log_geom = 0.0;
    double shares[SH_NUM_ECOSYSTEMS];

    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        double x = (double)eco_roy[e];
        double sh = x / sum;
        double ratio = x / mean;
        rr.eco_royalty_share[e] = sh;
        shares[e] = sh;
        hhi += sh * sh;
        if (ratio > 0.0) {
            theil_t += (ratio * log(ratio)) / (double)SH_NUM_ECOSYSTEMS;
            theil_l += (-log(ratio)) / (double)SH_NUM_ECOSYSTEMS;
        }
        log_geom += log(x) / (double)SH_NUM_ECOSYSTEMS;
    }

    sh_sort_desc(shares, SH_NUM_ECOSYSTEMS);
    double top10 = 0.0;
    for (int i = 0; i < 4; ++i) {
        top10 += shares[i];
    }

    rr.hhi_index = hhi;
    rr.theil_t_index = (theil_t < 0.0) ? 0.0 : theil_t;
    rr.theil_l_index = (theil_l < 0.0) ? 0.0 : theil_l;
    rr.atkinson_index = (mean > 0.0) ? (1.0 - exp(log_geom) / mean) : 0.0;
    if (rr.atkinson_index < 0.0) rr.atkinson_index = 0.0;
    if (rr.atkinson_index > 1.0) rr.atkinson_index = 1.0;
    rr.top10_share = top10;

    return rr;
}

bool sh_verify_royalty_report_invariants(const ShRoyaltyReport *rr) {
    if (rr->scenarios_aggregated == 0) return false;
    if (!isfinite(rr->hhi_index) || rr->hhi_index <= 0.0 || rr->hhi_index > 1.0) return false;
    if (!isfinite(rr->theil_t_index) || rr->theil_t_index < 0.0) return false;
    if (!isfinite(rr->theil_l_index) || rr->theil_l_index < 0.0) return false;
    if (!isfinite(rr->atkinson_index) || rr->atkinson_index < 0.0 || rr->atkinson_index > 1.0) return false;
    if (!isfinite(rr->top10_share) || rr->top10_share <= 0.0 || rr->top10_share > 1.0) return false;

    double share_sum = 0.0;
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(rr->eco_royalty_share[e]) || rr->eco_royalty_share[e] < 0.0) return false;
        share_sum += rr->eco_royalty_share[e];
    }
    return fabs(share_sum - 1.0) < 1e-6;
}

bool sh_write_royalty_report_json(const char *out_dir, const ShRoyaltyReport *rr) {
    char path[512];
    snprintf(path, sizeof(path), "%s/royalty_report.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"scenarios_aggregated\": %u,\n", rr->scenarios_aggregated);
    fprintf(fp, "  \"hhi_index\": %.6f,\n", rr->hhi_index);
    fprintf(fp, "  \"theil_t_index\": %.6f,\n", rr->theil_t_index);
    fprintf(fp, "  \"theil_l_index\": %.6f,\n", rr->theil_l_index);
    fprintf(fp, "  \"atkinson_index\": %.6f,\n", rr->atkinson_index);
    fprintf(fp, "  \"top10_eco_share\": %.6f,\n", rr->top10_share);
    fprintf(fp, "  \"total_royalty_k\": %lld,\n", (long long)rr->total_royalty_k);
    fprintf(fp, "  \"total_tx_cost_k\": %lld,\n", (long long)rr->total_tx_cost_k);
    fprintf(fp, "  \"policy_calm_dispute\": [");
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        fprintf(fp, "%.6f%s", rr->pol_dis_dispute[p][0], (p == SH_NUM_POLICIES - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return true;
}
