#include "pairs.h"
#include "eco_rules.h"
#include <math.h>
#include <string.h>

void kl_bitmap_clear(kl_pair_bitmap_t *bm) {
    memset(bm->words, 0, sizeof(bm->words));
}

void kl_bitmap_set(kl_pair_bitmap_t *bm, int i, int j) {
    size_t idx = (size_t)i * (size_t)KL_NUM_ENTITIES + (size_t)j;
    bm->words[idx >> 6] |= (1ULL << (idx & 63u));
}

int kl_bitmap_get(const kl_pair_bitmap_t *bm, int i, int j) {
    size_t idx = (size_t)i * (size_t)KL_NUM_ENTITIES + (size_t)j;
    return (int)((bm->words[idx >> 6] >> (idx & 63u)) & 1ULL);
}

void kl_bitmap_count(const kl_pair_bitmap_t *bm, uint64_t *observed,
                     uint64_t *missing, uint64_t *self_cnt) {
    uint64_t obs = 0;
    uint64_t miss = 0;
    uint64_t self_c = 0;
    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        for (int j = 0; j < KL_NUM_ENTITIES; j++) {
            int bit = kl_bitmap_get(bm, i, j);
            if (i == j) {
                if (bit) self_c++;
            } else {
                if (bit) obs++;
                else miss++;
            }
        }
    }
    *observed = obs;
    *missing = miss;
    *self_cnt = self_c;
}

void kl_run_all_pairs_audit(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                            kl_pair_bitmap_t *bm, kl_scenario_res_t *res,
                            kl_trace_entry_t *trace_buf, int trace_cap, int *trace_len) {
    kl_bitmap_clear(bm);
    uint64_t obs_loop = 0;
    int64_t cand_cnt = 0;
    kl_disturbance_t dis;
    kl_get_disturbance(cfg->dis_idx, &dis);

    kl_rng_t rng;
    kl_rng_seed(&rng, kl_derive_seed(cfg->seed, 0x50414952ULL, (uint64_t)cfg->scenario_id, 0ULL));

    int tlen = 0;
    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        const kl_entity_t *si = &reg->entities[i];
        int step_i = i % KL_STEPS;
        double dis_amp = kl_disturbance_effect(&dis, step_i, si->cluster_id);
        for (int j = 0; j < KL_NUM_ENTITIES; j++) {
            if (i == j) continue;
            kl_bitmap_set(bm, i, j);
            obs_loop++;

            const kl_entity_t *rj = &reg->entities[j];
            if (si->side == KL_BIPARTITE_SOURCE && rj->side == KL_BIPARTITE_RECIPIENT) {
                int cdiff = (si->syn_class > rj->syn_class)
                                ? (si->syn_class - rj->syn_class)
                                : (rj->syn_class - si->syn_class);
                if (cdiff <= 1) {
                    cand_cnt++;
                    if (trace_buf && tlen < trace_cap && ((i + j) % 1009 == 0)) {
                        kl_pair_eval_t ev;
                        kl_eval_pair(reg, cfg, i, j, step_i, 1.5, dis_amp, 0.85, &rng, &ev);
                        trace_buf[tlen].step = step_i;
                        trace_buf[tlen].src_id = i;
                        trace_buf[tlen].rcv_id = j;
                        trace_buf[tlen].match_score = ev.match_score;
                        trace_buf[tlen].wait_hr = ev.wait_hr;
                        trace_buf[tlen].transit_hr = ev.transit_hr;
                        trace_buf[tlen].ischemia_limit_hr = ev.ischemia_limit_hr;
                        trace_buf[tlen].dist_su = ev.dist_su;
                        trace_buf[tlen].reason = ev.reason;
                        tlen++;
                    }
                }
            }
        }
    }

    uint64_t obs_bm = 0, miss_bm = 0, self_bm = 0;
    kl_bitmap_count(bm, &obs_bm, &miss_bm, &self_bm);
    res->observed_pairs = (obs_loop == obs_bm) ? obs_bm : 0;
    res->missing_pairs = miss_bm;
    res->self_pairs = self_bm;
    res->candidate_pairs = cand_cnt;
    if (trace_len) *trace_len = tlen;
}

int kl_test_hole_negative_control(const kl_registry_t *reg) {
    (void)reg;
    static kl_pair_bitmap_t bm;
    kl_bitmap_clear(&bm);
    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        for (int j = 0; j < KL_NUM_ENTITIES; j++) {
            if (i == j) continue;
            if (i == 42 && j == 99) continue; /* Punch one hole */
            kl_bitmap_set(&bm, i, j);
        }
    }
    uint64_t obs = 0, miss = 0, self_c = 0;
    kl_bitmap_count(&bm, &obs, &miss, &self_c);
    return (miss == 1 && obs == KL_EXPECTED_PAIRS - 1 && self_c == 0) ? 1 : 0;
}

int kl_test_pair_sensitivity(const kl_registry_t *reg) {
    int src = -1, rcv = -1;
    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        if (src < 0 && reg->entities[i].side == KL_BIPARTITE_SOURCE && reg->entities[i].syn_class == 1) {
            src = i;
        }
        if (rcv < 0 && reg->entities[i].side == KL_BIPARTITE_RECIPIENT && reg->entities[i].syn_class == 1) {
            rcv = i;
        }
        if (src >= 0 && rcv >= 0) break;
    }
    if (src < 0 || rcv < 0) return 0;

    kl_scenario_cfg_t cfg0 = {0, 0, 4, 2, 1, 0, 0, 77777ULL};
    kl_scenario_cfg_t cfg1 = {0, 0, 4, 2, 1, 0, 1, 77777ULL};
    kl_pair_eval_t ev0, ev1;
    kl_eval_pair(reg, &cfg0, src, rcv, 20, 1.5, 0.0, 1.0, NULL, &ev0);
    kl_eval_pair(reg, &cfg1, src, rcv, 20, 1.5, 0.0, 1.0, NULL, &ev1);

    /* Changing policy or wait time must change evaluation outcome or weight */
    kl_pair_eval_t ev2;
    kl_eval_pair(reg, &cfg0, src, rcv, 20, 50.0, 0.0, 1.0, NULL, &ev2);
    return (ev0.reason != ev2.reason || fabs(ev0.lottery_weight - ev1.lottery_weight) > 1e-9 ||
            ev0.reason != ev1.reason)
               ? 1
               : 0;
}
