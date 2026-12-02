#include "scenarios.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* Fast inline pair evaluation used inside the 7.287M-pair hot loop (bit-shift fixed point) */
static inline void eval_pair_fast_hoisted(
    uint64_t src_id_hi, int32_t src_eco, int32_t src_cap, int32_t src_cost,
    int32_t src_em, uint8_t src_tier, uint8_t src_prof, int64_t src_base_sup,
    const PhEntity *dst, const PhScenarioCtx *ctx, PhPairOutcome *out) {
    uint64_t h = ph_mix64((src_id_hi | (uint32_t)dst->id) ^ ctx->scen_seed);
    int32_t noise_q14 = (int32_t)(h & 1023ULL) - 512; /* ~ +/- 3.1% */

    int64_t offered = 40 + ((src_base_sup * (16384 + noise_q14)) >> 14);
    if (offered < 20) offered = 20;

    int cross_eco = (src_eco != dst->eco_id);
    int32_t tier_diff = (int32_t)src_tier - (int32_t)dst->grid_tier;
    if (tier_diff < 0) tier_diff = -tier_diff;

    int32_t max_allowed_em = ctx->emission_cap_gco2 + (dst->quality_tol_bps >> 4);
    int em_fail = (src_em > max_allowed_em) & (ctx->emission_cap_gco2 < 650);

    int32_t tx_cost = 180 + tier_diff * 240 + (cross_eco ? 220 : 0);
    int32_t eff_cost = src_cost + tx_cost + ((src_prof == PROFILE_BASELOAD) ? (ctx->fuel_cost_bps >> 3) : 0);
    eff_cost -= (int32_t)(((int64_t)eff_cost * ctx->contract_hedge_bps) >> 15);
    int32_t cost_ceiling = dst->unit_cost + 4800 + (ctx->nodal_relief_bps >> 2);
    int cost_fail = (eff_cost > cost_ceiling);

    int64_t rej_rule = 0;
    int32_t reason = 0;
    if (em_fail) {
        rej_rule = (offered * (2950 + ctx->reject_strict_bps)) >> 14;
        reason = 1;
    } else if (cost_fail) {
        rej_rule = (offered * (2300 + ctx->reject_strict_bps)) >> 14;
        reason = 2;
    } else if (cross_eco && ((h >> 12) & 31ULL) == 0ULL) {
        rej_rule = (offered * (650 + (ctx->reject_strict_bps >> 1))) >> 14;
        reason = 1;
    }
    if (rej_rule > offered) rej_rule = offered;

    int64_t rem = offered - rej_rule;

    int32_t loss_q14 = 196 + tier_diff * 155 + (cross_eco ? 140 : 40);
    if (src_prof == PROFILE_VARIABLE) {
        int32_t curt_q14 = (ctx->variability_bps >> 2) - (ctx->storage_boost_bps >> 3);
        if (curt_q14 < 65) curt_q14 = 65;
        loss_q14 += curt_q14;
    }
    if (loss_q14 > 4500) loss_q14 = 4500;
    int64_t lost = (rem * loss_q14) >> 14;
    if (lost > rem) lost = rem;
    rem -= lost;

    int32_t min_cap = (src_cap < dst->capacity_mw) ? src_cap : dst->capacity_mw;
    int64_t line_cap = ((int64_t)min_cap * ctx->line_cap_mult_q10) >> 10;
    if (cross_eco && ctx->interconn_bps < 3000) {
        line_cap = (line_cap * 870) >> 10;
    }
    if (line_cap < 15) line_cap = 15;

    int64_t dst_need = (((int64_t)dst->capacity_mw * (int64_t)dst->demand_bias_bps) >> 10);
    dst_need = (dst_need * ctx->demand_mult_q10) >> 10;
    if (dst_need < 12) dst_need = 12;

    int64_t max_deliv = (line_cap < dst_need) ? line_cap : dst_need;
    int64_t delivered = (rem < max_deliv) ? rem : max_deliv;
    rem -= delivered;

    int64_t stor_headroom = (int64_t)(dst->storage_cap_mwh >> 3);
    if (dst->profile_type == PROFILE_STORAGE || src_prof == PROFILE_STORAGE) {
        stor_headroom += 28 + (ctx->storage_boost_bps >> 8);
    } else if (ctx->storage_boost_bps > 2000) {
        stor_headroom += 12;
    }
    int64_t stored = (rem < stor_headroom) ? rem : stor_headroom;
    rem -= stored;

    int64_t q_cap = (int64_t)(dst->queue_cap_mwh >> 1) + (ctx->queue_bonus_bps >> 5);
    if (q_cap < 4) q_cap = 4;
    int64_t queued = (rem < q_cap) ? rem : q_cap;
    rem -= queued;

    int64_t rej_cong = rem;
    if (rej_cong > 0 && reason == 0) reason = 3;

    out->offered = offered;
    out->delivered = delivered;
    out->stored = stored;
    out->rejected = rej_rule + rej_cong;
    out->lost = lost;
    out->queued = queued;
    out->rejection_reason = reason;
    out->emission_total_g = delivered * (int64_t)src_em;
    out->cost_total_cents = delivered * (int64_t)eff_cost;
}

static PhScenarioRow eval_scenario_core(const PhRegistry *reg, const PhModelTables *mt,
                                        int32_t scenario_id, uint64_t master_seed,
                                        double offer_scale, double cost_shift_bps, double cap_scale,
                                        uint64_t *worker_bitmap,
                                        PhEnergyLedger *ref_eco_ledgers,
                                        PhEnergyLedger *ref_total_ledger,
                                        int record_eco_totals) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, scenario_id, offer_scale, cost_shift_bps, cap_scale, &ctx);
    ctx.scen_seed ^= ph_mix64(master_seed);

    double peak_cong = 0.0, freq_dev = 0.0, peak_load_rat = 0.0, price_var = 0.0;
    double mean_cong = ph_model_simulate_1620_steps(mt, ctx.d, ctx.m, ctx.f, ctx.k, ctx.c, ctx.p,
                                                    &peak_cong, &freq_dev, &peak_load_rat, &price_var);

    memset(worker_bitmap, 0, (size_t)PH_BITMAP_WORDS * sizeof(uint64_t));

    PhEnergyLedger tot;
    ph_ledger_reset(&tot);
    int64_t tot_em_g = 0, tot_cost_c = 0;
    int64_t cross_off = 0, cross_rej = 0, within_off = 0, within_rej = 0;
    int64_t vre_curt_lost = 0, vre_off = 0;

    if (record_eco_totals && ref_eco_ledgers) {
        for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
            ph_ledger_reset(&ref_eco_ledgers[e]);
        }
    }

    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *src = &reg->entities[i];
        uint64_t row_base = (uint64_t)i * (uint64_t)PH_NUM_ENTITIES;
        uint64_t src_id_hi = (uint64_t)(uint32_t)src->id << 32;
        int32_t src_eco = src->eco_id;
        int32_t src_cap = src->capacity_mw;
        int32_t src_cost = src->unit_cost;
        int32_t src_em = src->emission_gco2_kwh;
        uint8_t src_tier = src->grid_tier;
        uint8_t src_prof = (uint8_t)src->profile_type;

        int64_t src_base_sup = ((int64_t)src_cap * (int64_t)src->supply_bias_bps) >> 10;
        if (src_prof == PROFILE_VARIABLE) {
            src_base_sup = (src_base_sup * ctx.vre_mult_q10) >> 10;
        } else if (src_eco == 4 || src_eco == 5) {
            src_base_sup = (src_base_sup * ctx.hydro_mult_q10) >> 10;
        } else if (src_prof == PROFILE_BASELOAD) {
            src_base_sup = (src_base_sup * (1024 + (ctx.reserve_bps >> 4))) >> 10;
        }

        for (int j = 0; j < PH_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            const PhEntity *dst = &reg->entities[j];
            PhPairOutcome po;
            eval_pair_fast_hoisted(src_id_hi, src_eco, src_cap, src_cost, src_em,
                                   src_tier, src_prof, src_base_sup, dst, &ctx, &po);

            uint64_t bit_idx = row_base + (uint64_t)j;
            worker_bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63ULL));

            tot.offered += po.offered;
            tot.delivered += po.delivered;
            tot.stored += po.stored;
            tot.rejected += po.rejected;
            tot.lost += po.lost;
            tot.queued += po.queued;
            tot_em_g += po.emission_total_g;
            tot_cost_c += po.cost_total_cents;

            if (src->eco_id != dst->eco_id) {
                cross_off += po.offered;
                cross_rej += po.rejected;
            } else {
                within_off += po.offered;
                within_rej += po.rejected;
            }
            if (src->profile_type == PROFILE_VARIABLE) {
                vre_off += po.offered;
                vre_curt_lost += po.lost;
            }

            if (record_eco_totals && ref_eco_ledgers) {
                ph_ledger_add_pair(&ref_eco_ledgers[src->eco_id], &po);
            }
        }
    }

    uint64_t obs_pairs = 0;
    for (uint64_t w = 0; w < PH_BITMAP_WORDS; ++w) {
        obs_pairs += ph_popcount64(worker_bitmap[w]);
    }
    uint64_t self_pairs = 0;
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        uint64_t bit_idx = (uint64_t)i * (uint64_t)PH_NUM_ENTITIES + (uint64_t)i;
        if ((worker_bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63ULL))) != 0ULL) self_pairs++;
    }
    uint64_t miss_pairs = (PH_NUM_PAIRS > obs_pairs) ? (PH_NUM_PAIRS - obs_pairs) : 0ULL;

    if (record_eco_totals && ref_total_ledger) {
        *ref_total_ledger = tot;
    }

    PhScenarioRow row;
    memset(&row, 0, sizeof(row));
    row.scenario_id = scenario_id;
    row.d = ctx.d;
    row.m = ctx.m;
    row.f = ctx.f;
    row.k = ctx.k;
    row.c = ctx.c;
    row.p = ctx.p;
    row.offered_mwh = tot.offered;
    row.delivered_mwh = tot.delivered;
    row.stored_mwh = tot.stored;
    row.rejected_mwh = tot.rejected;
    row.lost_mwh = tot.lost;
    row.queued_mwh = tot.queued;
    row.observed_pairs = obs_pairs;
    row.missing_pairs = miss_pairs;
    row.self_pairs = self_pairs;

    double denom = (tot.offered > 0) ? (double)tot.offered : 1.0;
    double deliv_d = (tot.delivered > 0) ? (double)tot.delivered : 1.0;
    row.delivered_ratio = (double)tot.delivered / denom;
    row.curtailment_ratio = (vre_off > 0) ? ((double)vre_curt_lost / (double)vre_off) : ((double)tot.lost / denom);
    row.unserved_ratio = (double)(tot.rejected + tot.queued) / denom;
    row.congestion_idx = ph_clamp_f64(mean_cong * 0.55 + (double)tot.queued / denom * 2.5, 0.0, 5.0);
    row.freq_dev_hz = freq_dev;
    row.peak_load_ratio = peak_load_rat;
    row.price_variance = price_var;
    row.emission_intensity = (double)tot_em_g / deliv_d;
    row.unit_dispatch_cost = ((double)tot_cost_c / deliv_d) / 100.0;
    row.stability_score = ph_clamp_f64(
        row.delivered_ratio * 0.55 + (1.0 - row.unserved_ratio) * 0.25 +
            (1.0 / (1.0 + row.congestion_idx)) * 0.20 - row.freq_dev_hz * 0.08,
        0.0, 1.0);
    row.cross_eco_reject_rate = (cross_off > 0) ? ((double)cross_rej / (double)cross_off) : 0.0;
    row.within_eco_reject_rate = (within_off > 0) ? ((double)within_rej / (double)within_off) : 0.0;
    return row;
}

double ph_eval_eco_aggregated_proxy(const PhRegistry *reg, const PhModelTables *mt,
                                    int32_t scenario_id, int64_t *out_delivered) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, scenario_id, 1.0, 0.0, 1.0, &ctx);
    int64_t tot_off = 0, tot_del = 0;
    for (int e1 = 0; e1 < PH_NUM_ECOSYSTEMS; ++e1) {
        const PhEcoRule *r1 = &reg->ecosystems[e1];
        int64_t eco_sup = (int64_t)(40 + r1->base_capacity_mw * 0.5 * r1->supply_scale);
        for (int e2 = 0; e2 < PH_NUM_ECOSYSTEMS; ++e2) {
            const PhEcoRule *r2 = &reg->ecosystems[e2];
            int64_t pairs_cnt = (e1 == e2) ? (36LL * 35LL) : (36LL * 36LL);
            int64_t cap = ((int64_t)((r1->base_capacity_mw < r2->base_capacity_mw ? r1->base_capacity_mw : r2->base_capacity_mw)) * ctx.line_cap_mult_q10) >> 10;
            int64_t del = (eco_sup < cap) ? eco_sup : cap;
            tot_off += eco_sup * pairs_cnt;
            tot_del += del * pairs_cnt;
        }
    }
    if (out_delivered) *out_delivered = tot_del;
    return (tot_off > 0) ? ((double)tot_del / (double)tot_off) : 0.0;
}

PhScenarioRow ph_eval_single_scenario_perturbed(const PhRegistry *reg, const PhModelTables *mt,
                                                int32_t scenario_id, uint64_t master_seed,
                                                double offer_scale, double cost_shift_bps,
                                                double cap_scale) {
    uint64_t *bm = (uint64_t *)malloc((size_t)PH_BITMAP_WORDS * sizeof(uint64_t));
    PhScenarioRow r = eval_scenario_core(reg, mt, scenario_id, master_seed, offer_scale,
                                         cost_shift_bps, cap_scale, bm, NULL, NULL, 0);
    free(bm);
    return r;
}

typedef struct {
    const PhRegistry *reg;
    const PhModelTables *mt;
    PhScenarioRow *rows;
    int32_t start_idx;
    int32_t end_idx;
    uint64_t master_seed;
    int64_t ledger_fail;
    int64_t pair_fail;
    int64_t nan_fail;
    double eco_deliv[PH_NUM_ECOSYSTEMS];
    double eco_off[PH_NUM_ECOSYSTEMS];
    PhEnergyLedger ref_eco[PH_NUM_ECOSYSTEMS];
    PhEnergyLedger ref_tot;
} WorkerArg;

static void *worker_fn(void *arg) {
    WorkerArg *wa = (WorkerArg *)arg;
    uint64_t *bitmap = (uint64_t *)malloc((size_t)PH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return NULL;

    for (int32_t s = wa->start_idx; s < wa->end_idx; ++s) {
        int is_ref = (s == 0);
        PhScenarioRow r = eval_scenario_core(wa->reg, wa->mt, s, wa->master_seed, 1.0, 0.0, 1.0,
                                             bitmap, is_ref ? wa->ref_eco : NULL,
                                             is_ref ? &wa->ref_tot : NULL, is_ref);
        wa->rows[s] = r;

        int64_t sum_rhs = r.delivered_mwh + r.stored_mwh + r.rejected_mwh + r.lost_mwh + r.queued_mwh;
        if (sum_rhs != r.offered_mwh) wa->ledger_fail++;
        if (r.observed_pairs != PH_NUM_PAIRS || r.missing_pairs != 0 || r.self_pairs != 0) {
            wa->pair_fail++;
        }
        if (!isfinite(r.delivered_ratio) || !isfinite(r.congestion_idx) ||
            !isfinite(r.emission_intensity) || !isfinite(r.stability_score)) {
            wa->nan_fail++;
        }
        if (is_ref) {
            for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
                wa->eco_deliv[e] = (double)wa->ref_eco[e].delivered;
                wa->eco_off[e] = (double)wa->ref_eco[e].offered;
            }
        }
    }

    free(bitmap);
    return NULL;
}

int ph_run_scenarios_parallel(const PhRegistry *reg, const PhModelTables *mt, int32_t limit,
                              int num_workers, uint64_t master_seed, PhScenarioBatch *out_batch) {
    memset(out_batch, 0, sizeof(*out_batch));
    if (limit <= 0 || limit > PH_NUM_SCENARIOS) limit = PH_NUM_SCENARIOS;
    if (num_workers < 1) num_workers = 1;
    if (num_workers > 32) num_workers = 32;
    if (num_workers > limit) num_workers = limit;

    out_batch->rows = (PhScenarioRow *)calloc((size_t)limit, sizeof(PhScenarioRow));
    if (!out_batch->rows) return 0;
    out_batch->count = limit;

    WorkerArg *wargs = (WorkerArg *)calloc((size_t)num_workers, sizeof(WorkerArg));
    pthread_t *tids = (pthread_t *)calloc((size_t)num_workers, sizeof(pthread_t));
    if (!wargs || !tids) {
        free(wargs);
        free(tids);
        free(out_batch->rows);
        return 0;
    }

    int32_t chunk = limit / num_workers;
    int32_t rem = limit % num_workers;
    int32_t cur = 0;
    for (int w = 0; w < num_workers; ++w) {
        int32_t sz = chunk + (w < rem ? 1 : 0);
        wargs[w].reg = reg;
        wargs[w].mt = mt;
        wargs[w].rows = out_batch->rows;
        wargs[w].start_idx = cur;
        wargs[w].end_idx = cur + sz;
        wargs[w].master_seed = master_seed;
        cur += sz;
        pthread_create(&tids[w], NULL, worker_fn, &wargs[w]);
    }

    for (int w = 0; w < num_workers; ++w) {
        pthread_join(tids[w], NULL);
        out_batch->ledger_failures += wargs[w].ledger_fail;
        out_batch->pair_failures += wargs[w].pair_fail;
        out_batch->nan_inf_failures += wargs[w].nan_fail;
        if (wargs[w].start_idx == 0) {
            memcpy(out_batch->eco_delivered, wargs[w].eco_deliv, sizeof(out_batch->eco_delivered));
            memcpy(out_batch->eco_offered, wargs[w].eco_off, sizeof(out_batch->eco_offered));
            memcpy(out_batch->ref_eco_ledgers, wargs[w].ref_eco, sizeof(out_batch->ref_eco_ledgers));
            out_batch->ref_total_ledger = wargs[w].ref_tot;
        }
    }

    int64_t proxy_del = 0;
    double proxy_rat = ph_eval_eco_aggregated_proxy(reg, mt, 0, &proxy_del);
    double true_rat = out_batch->rows[0].delivered_ratio;
    out_batch->nondeg_rel_diff = fabs(true_rat - proxy_rat) / (true_rat > 1e-6 ? true_rat : 1.0);

    free(wargs);
    free(tids);
    return 1;
}

void ph_scenario_batch_free(PhScenarioBatch *b) {
    free(b->rows);
    memset(b, 0, sizeof(*b));
}
