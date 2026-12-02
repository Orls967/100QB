#include "clearance_queue.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ShClearanceQueueReport sh_build_clearance_queue_report(const ShScenarioResult *results, uint32_t n_jobs,
                                                       const ShRegistry *reg, const ShPairTable *pt) {
    ShClearanceQueueReport cq;
    memset(&cq, 0, sizeof(cq));

    int pol_cnt[SH_NUM_POLICIES] = {0};
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        uint8_t c = r->cap_id;
        uint8_t p = r->pol_id;
        if (c < SH_NUM_CAPACITIES) {
            cq.cap_tier_offered[c] += r->ledger.units_offered;
            cq.cap_tier_licensed[c] += r->ledger.units_licensed;
            cq.cap_tier_sublicensed[c] += r->ledger.units_sublicensed;
            cq.cap_tier_queued[c] += r->ledger.units_queued;
        }
        if (p < SH_NUM_POLICIES) {
            cq.pol_queue_ratio[p] += r->queued_ratio;
            pol_cnt[p]++;
        }
    }

    for (int c = 0; c < SH_NUM_CAPACITIES; ++c) {
        if (cq.cap_tier_offered[c] > 0) {
            cq.cap_tier_queue_ratio[c] = (double)cq.cap_tier_queued[c] / (double)cq.cap_tier_offered[c];
        }
    }
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        if (pol_cnt[p] > 0) {
            cq.pol_queue_ratio[p] /= (double)pol_cnt[p];
        }
    }

    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (bm) {
        ShLicenseLedger eco_l[SH_NUM_ECOSYSTEMS];
        int64_t eco_cs[SH_NUM_ECOSYSTEMS];
        int64_t eco_cnt[SH_NUM_ECOSYSTEMS];
        sh_evaluate_scenario_pairs(reg, pt, bm, 0, 0, 6, 4, 2, 0, 1, 0, eco_l, eco_cs, eco_cnt);
        free(bm);

        double sum_q = 0.0;
        double sum_clr = 0.0;
        uint32_t cong = 0;
        for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
            double off = (eco_l[e].units_offered > 0) ? (double)eco_l[e].units_offered : 1.0;
            double qp = (double)eco_l[e].units_queued / off;
            double clr = (double)(eco_l[e].units_licensed + eco_l[e].units_sublicensed) / off;
            cq.eco_queue_pressure[e] = qp;
            sum_q += qp;
            sum_clr += clr;
            if (qp > 0.15) cong++;
        }
        cq.mean_queue_wait_steps = (sum_q / (double)SH_NUM_ECOSYSTEMS) * (double)SH_NUM_STEPS * 0.25;
        cq.backlog_clearing_rate = sum_clr / (double)SH_NUM_ECOSYSTEMS;
        cq.congested_ecosystems = cong;
    }

    bool ok = true;
    for (int c = 0; c < SH_NUM_CAPACITIES; ++c) {
        if (cq.cap_tier_offered[c] > 0) {
            if (cq.cap_tier_queue_ratio[c] < 0.0 || cq.cap_tier_queue_ratio[c] > 1.0) ok = false;
        }
    }
    cq.queue_invariants_ok = ok && isfinite(cq.mean_queue_wait_steps) && isfinite(cq.backlog_clearing_rate);
    return cq;
}

bool sh_verify_clearance_queue_invariants(const ShClearanceQueueReport *cq) {
    if (!cq->queue_invariants_ok) return false;
    if (!isfinite(cq->mean_queue_wait_steps) || cq->mean_queue_wait_steps < 0.0) return false;
    if (!isfinite(cq->backlog_clearing_rate) || cq->backlog_clearing_rate < 0.0 ||
        cq->backlog_clearing_rate > 1.0) {
        return false;
    }
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(cq->eco_queue_pressure[e]) || cq->eco_queue_pressure[e] < 0.0 ||
            cq->eco_queue_pressure[e] > 1.0) {
            return false;
        }
    }
    return true;
}

bool sh_write_clearance_queue_json(const char *out_dir, const ShClearanceQueueReport *cq) {
    char path[512];
    snprintf(path, sizeof(path), "%s/clearance_queue.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"mean_queue_wait_steps\": %.4f,\n", cq->mean_queue_wait_steps);
    fprintf(fp, "  \"backlog_clearing_rate\": %.6f,\n", cq->backlog_clearing_rate);
    fprintf(fp, "  \"congested_ecosystems\": %u,\n", cq->congested_ecosystems);
    fprintf(fp, "  \"cap_tier_queue_ratios\": [");
    for (int c = 0; c < SH_NUM_CAPACITIES; ++c) {
        fprintf(fp, "%.6f%s", cq->cap_tier_queue_ratio[c], (c == SH_NUM_CAPACITIES - 1) ? "" : ", ");
    }
    fprintf(fp, "],\n");
    fprintf(fp, "  \"policy_queue_ratios\": [");
    for (int p = 0; p < SH_NUM_POLICIES; ++p) {
        fprintf(fp, "%.6f%s", cq->pol_queue_ratio[p], (p == SH_NUM_POLICIES - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return true;
}
