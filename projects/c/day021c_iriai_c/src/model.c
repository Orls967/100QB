#include "model.h"
#include "forest.h"
#include "patrol.h"
#include "quotas.h"
#include "replant.h"
#include "rng.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

static int cmp_i64(const void* a, const void* b) {
    int64_t x = *(const int64_t*)a;
    int64_t y = *(const int64_t*)b;
    return (x > y) - (x < y);
}

IriaiScenarioResult iriai_run_scenario(
    const IriaiRegistry* reg,
    IriaiWorkerScratch* ws,
    const IriaiScenarioSpec* sc,
    IriaiTraceRecord* trace_buf,
    int* trace_len,
    int max_traces
) {
    IriaiXoshiro prng;
    iriai_rng_seed(&prng, sc->base_seed);
    int placebo = sc->is_placebo;
    uint8_t pol = sc->policy;

    IriaiCapProfile cp = iriai_cap_profile(sc->capacity, pol, placebo);
    int64_t init_wood = cp.init_wood_unit;
    int64_t wood_stock = init_wood;

    IriaiForestState fs;
    memset(&fs, 0, sizeof(fs));
    for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
        double b = iriai_rng_beta(&prng, 3.2, 2.5);
        fs.cluster_stock[c] = ((double)wood_stock / IRIAI_NUM_CLUSTERS) * (0.85 + 0.30 * b);
    }

    IriaiQuotaState qs = {26, 20, 0, 0};
    int64_t init_unmet = qs.hearth_unmet + qs.commercial_unmet;

    int64_t init_free_slots = cp.base_ranger_slot / 2;
    int64_t free_slots = init_free_slots;

    int64_t regrown_tot = 0, harvested_tot = 0, poached_tot = 0;
    int64_t req_tot = 0, sup_tot = 0, def_tot = 0;
    int64_t open_tot = 0, used_tot = 0, idle_tot = 0, no_show_tot = 0, off_idle_tot = 0;
    int64_t pat_wait_accum = 0;
    double depl_peak = 0.0, ws_risk_sum = 0.0, gap_sum = 0.0;

    int64_t rec_ticks[32];
    int rec_cnt = 0;
    memset(rec_ticks, 0, sizeof(rec_ticks));

    int weibull_tick = (int)llround(iriai_rng_weibull(&prng, 2.1, 180.0));

    for (int t = 0; t < IRIAI_NUM_TICKS; ++t) {
        double noise_u = iriai_rng_double(&prng);
        double weather_shock = iriai_rng_normal(&prng);
        int poisson_ord = iriai_rng_poisson(&prng, 30.0 + (double)sc->fuel_regime * 3.0);
        double gamma_proc = iriai_rng_gamma(&prng, 3.0, 0.34);
        double beta_surv = iriai_rng_beta(&prng, 4.0, 1.5);

        if (t == weibull_tick && sc->disruption == 0) poisson_ord += 3;
        if (sc->fuel_regime == 5 && noise_u > 0.78) poisson_ord += 6;
        if (sc->fuel_regime == 6 && (t % 7 >= 5)) poisson_ord += 3;

        int cyc = t % IRIAI_CYCLE_TICKS;
        int is_peak = cyc < IRIAI_PEAK_TICKS;

        IriaiPatrolOut pat_pre = iriai_patrol_and_replant_plots(&(IriaiPatrolIn){
            t, sc->disruption, sc->capacity, pol, placebo, is_peak, free_slots, 0
        }, &fs);

        int64_t avail_rot = free_slots + pat_pre.opened_slots - pat_pre.no_show_idle_lost - pat_pre.offseason_idle_lost;
        if (avail_rot < 0) avail_rot = 0;

        IriaiQuotaOut q_out = iriai_allocate_fuelwood_quotas(&(IriaiQuotaIn){
            t, sc->disruption, sc->fuel_regime, sc->capacity, sc->rule, pol, placebo,
            poisson_ord, gamma_proc, is_peak, avail_rot
        }, &qs, &fs);

        int64_t rep_boost = iriai_replant_sapling_boost(t, sc->disruption, pol, placebo, beta_surv, pat_pre.patrol_used);

        IriaiForestOut f_out = iriai_regenerate_and_harvest_wood(&(IriaiForestIn){
            t, sc->disruption, sc->fuel_regime, sc->regen_regime, sc->capacity, pol, placebo,
            wood_stock, cp.max_wood_cap, q_out.supplied_fuel, rep_boost, weather_shock, noise_u
        }, &fs);

        IriaiPatrolOut pat_out = iriai_patrol_and_replant_plots(&(IriaiPatrolIn){
            t, sc->disruption, sc->capacity, pol, placebo, is_peak, free_slots, f_out.poached_lost_wood
        }, &fs);

        wood_stock = f_out.new_standing_wood;
        regrown_tot += f_out.regrown_wood;
        harvested_tot += f_out.harvested_wood;
        poached_tot += f_out.poached_lost_wood;
        if (f_out.canopy_depletion > depl_peak) depl_peak = f_out.canopy_depletion;
        ws_risk_sum += f_out.watershed_risk;

        req_tot += q_out.requested_fuel;
        sup_tot += q_out.supplied_fuel;
        def_tot += q_out.deferred_fuel;
        gap_sum += q_out.access_gap_ratio;

        int64_t max_usable = free_slots + pat_out.opened_slots - pat_out.no_show_idle_lost - pat_out.offseason_idle_lost;
        int64_t tick_used = pat_out.patrol_used < max_usable ? pat_out.patrol_used : max_usable;
        if (tick_used < 0) tick_used = 0;
        int64_t tick_idle = pat_out.no_show_idle_lost + pat_out.offseason_idle_lost;
        int64_t new_free = free_slots + pat_out.opened_slots - tick_used - tick_idle;
        if (new_free > cp.base_ranger_slot) {
            int64_t ex = new_free - cp.base_ranger_slot;
            tick_idle += ex;
            if (!is_peak) pat_out.offseason_idle_lost += ex;
            new_free = cp.base_ranger_slot;
        }
        free_slots = new_free;

        open_tot += pat_out.opened_slots;
        used_tot += tick_used;
        idle_tot += tick_idle;
        no_show_tot += pat_out.no_show_idle_lost;
        off_idle_tot += pat_out.offseason_idle_lost;
        pat_wait_accum += pat_out.patrol_wait_inc;

        if (pat_out.recovery_score > 0 && rec_cnt < 32) rec_ticks[rec_cnt++] = pat_out.recovery_score;

        if (trace_buf && trace_len && *trace_len < max_traces && (t % 20 == 0 || t == IRIAI_NUM_TICKS - 1)) {
            int src = (t * 17) % IRIAI_NUM_ENTITIES;
            int dst = (src + 35) % IRIAI_NUM_ENTITIES;
            trace_buf[*trace_len] = (IriaiTraceRecord){
                sc->id, t, src, dst, reg->route_matrix[src * IRIAI_NUM_ENTITIES + dst],
                f_out.harvested_wood, f_out.poached_lost_wood, q_out.supplied_fuel, q_out.deferred_fuel
            };
            (*trace_len)++;
        }
    }

    double med_rec = 0.0;
    if (rec_cnt > 0) {
        qsort(rec_ticks, (size_t)rec_cnt, sizeof(int64_t), cmp_i64);
        med_rec = (double)rec_ticks[rec_cnt / 2];
    }

    IriaiPairAudit pa = iriai_evaluate_all_pairs(reg, ws, (uint64_t)sc->id, depl_peak, -1, -1);
    int64_t final_unmet = qs.hearth_unmet + qs.commercial_unmet;

    IriaiScenarioResult r;
    memset(&r, 0, sizeof(r));
    r.spec = *sc;
    r.init_standing_wood_unit = init_wood;
    r.regrown_wood_unit = regrown_tot;
    r.harvested_wood_unit = harvested_tot;
    r.poached_lost_wood_unit = poached_tot;
    r.final_standing_wood_unit = wood_stock;

    r.init_unmet_fuel_unit = init_unmet;
    r.requested_fuel_unit = req_tot;
    r.supplied_fuel_unit = sup_tot;
    r.deferred_fuel_unit = def_tot;
    r.final_unmet_fuel_unit = final_unmet;

    r.init_free_slot_unit = init_free_slots;
    r.opened_slot_unit = open_tot;
    r.used_slot_unit = used_tot;
    r.idle_lost_slot_unit = idle_tot;
    r.final_free_slot_unit = free_slots;

    r.canopy_depletion_peak_ratio = depl_peak;
    r.permit_wait_tick = (double)qs.permit_wait_accum / (double)IRIAI_NUM_TICKS;
    r.hearth_wait_tick = (double)qs.hearth_wait_accum / (double)IRIAI_NUM_TICKS;
    r.patrol_wait_tick = (double)pat_wait_accum / (double)IRIAI_NUM_TICKS;
    r.no_show_idle_slot_unit = no_show_tot;
    r.offseason_idle_slot_unit = off_idle_tot;
    r.watershed_risk_ratio = ws_risk_sum / (double)IRIAI_NUM_TICKS;
    r.fuel_access_gap_ratio = gap_sum / (double)IRIAI_NUM_TICKS;
    r.median_recovery_tick = med_rec;
    r.pair_coupling_score = pa.coupling_score;

    r.expected_pairs = pa.expected_pairs;
    r.observed_pairs = pa.observed_pairs;
    r.missing_pairs = pa.missing_pairs;
    r.self_pairs = pa.self_pairs;
    r.wood_ledger_ok = ((init_wood + regrown_tot) == (harvested_tot + poached_tot + wood_stock));
    r.fuel_ledger_ok = ((init_unmet + req_tot) == (sup_tot + def_tot + final_unmet));
    r.slot_ledger_ok = ((init_free_slots + open_tot) == (used_tot + idle_tot + free_slots));
    return r;
}

typedef struct {
    const IriaiRegistry* reg;
    const IriaiScenarioSpec* specs;
    IriaiScenarioResult* results;
    int start;
    int end;
} IriaiThreadArg;

static void* iriai_worker_fn(void* p) {
    IriaiThreadArg* arg = (IriaiThreadArg*)p;
    IriaiWorkerScratch* ws = (IriaiWorkerScratch*)calloc(1, sizeof(IriaiWorkerScratch));
    for (int i = arg->start; i < arg->end; ++i) {
        arg->results[i] = iriai_run_scenario(arg->reg, ws, &arg->specs[i], NULL, NULL, 0);
    }
    free(ws);
    return NULL;
}

void iriai_run_parallel(
    const IriaiRegistry* reg,
    const IriaiScenarioSpec* specs,
    IriaiScenarioResult* results,
    int n_specs,
    int workers
) {
    if (workers < 1) workers = 1;
    if (workers == 1 || n_specs < workers) {
        IriaiWorkerScratch* ws = (IriaiWorkerScratch*)calloc(1, sizeof(IriaiWorkerScratch));
        for (int i = 0; i < n_specs; ++i) {
            results[i] = iriai_run_scenario(reg, ws, &specs[i], NULL, NULL, 0);
        }
        free(ws);
        return;
    }
    if (workers > 16) workers = 16;
    pthread_t th[16];
    IriaiThreadArg args[16];
    for (int w = 0; w < workers; ++w) {
        args[w] = (IriaiThreadArg){
            reg, specs, results, (n_specs * w) / workers, (n_specs * (w + 1)) / workers
        };
        pthread_create(&th[w], NULL, iriai_worker_fn, &args[w]);
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(th[w], NULL);
    }
}
