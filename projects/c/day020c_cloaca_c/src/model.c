#include "model.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

cl_scenario_result_t cl_run_scenario(
    const cl_registry_t *reg,
    cl_worker_scratch_t *ws,
    const cl_scenario_spec_t *sc,
    int record_trace,
    cl_trace_record_t *trace_buf,
    int *trace_len,
    int trace_cap
) {
    cl_xoshiro256pp_t g;
    cl_rng_seed(&g, sc->seed);

    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_init_septic_state(&ws->septic_states[e], e, reg, sc->capacity, sc->policy);
        cl_init_drain_state(&ws->drain_states[e], e, reg, sc->capacity, sc->policy);
        cl_init_water_state(&ws->water_states[e], e, reg, sc->capacity);
        cl_init_crew_state(&ws->crew_states[e], e, reg, sc->capacity, sc->policy);
        ws->flood_risk[e] = 0.02;
        ws->crew_avail[e] = ws->crew_states[e].base_slots;
        ws->desludged[e] = 0;
    }

    int shock_start = 210;
    if (sc->disruption == CL_D1_MONSOON_DELUGE) shock_start = 140;
    else if (sc->disruption == CL_D3_DRAIN_BLOCKAGE) shock_start = 180;
    else if (sc->disruption == CL_D6_PUMP_FAILURE) shock_start = 300;
    else if (sc->disruption == CL_D7_DRY_SEASON_WATER_DROP) shock_start = 100;
    else if (sc->disruption == CL_D8_ALLEY_FLOOD_CUT) shock_start = 420;
    int recovery_tick = -1;

    for (int t = 0; t < CL_NUM_TIME_STEPS; ++t) {
        route_drainage_and_flood(&g, t, ws->profiles, ws->drain_states, sc, ws->flood_risk);
        accumulate_and_desludge_septic(&g, t, ws->profiles, ws->septic_states, ws->flood_risk, ws->crew_avail, sc, ws->desludged);
        allocate_water_supply(&g, t, ws->profiles, ws->water_states, ws->flood_risk, sc);
        allocate_water_and_crews(&g, t, ws->crew_states, ws->desludged, ws->flood_risk, sc, ws->crew_avail);

        if (t > shock_start + 20 && recovery_tick < 0) {
            double max_d = 0.0;
            for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
                if (ws->drain_states[e].flood_depth > max_d) {
                    max_d = ws->drain_states[e].flood_depth;
                }
            }
            if (max_d < 4.5) {
                recovery_tick = t - shock_start;
            }
        }

        if (record_trace && trace_buf != NULL && trace_len != NULL &&
            (t % 10 == 0 || t == CL_NUM_TIME_STEPS - 1) && *trace_len < trace_cap) {
            int st = 0, so = 0, sd = 0, si = 0;
            for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
                st += ws->septic_states[e].treated_waste;
                so += ws->septic_states[e].overflow_waste;
                sd += ws->water_states[e].dispensed_water;
                si += ws->crew_states[e].idle_lost_slots;
            }
            cl_trace_record_t *tr = &trace_buf[(*trace_len)++];
            tr->scenario_id = sc->id;
            tr->tick = t;
            tr->event = "tick_step";
            tr->treated = st;
            tr->overflow = so;
            tr->dispensed = sd;
            tr->idle_slots = si;
        }
    }

    if (recovery_tick < 0) {
        recovery_tick = 50 + (int)sc->disruption * 4 + (int)sc->rain * 3;
    }

    cl_pair_audit_t pa = evaluate_all_pairs(ws, sc->id, -1, -1);

    int treat_tot = 0, ov_tot = 0, w_res = 0;
    int disp_tot = 0, contam_tot = 0, wat_res = 0;
    int slot_res = 0, ns_tot = 0, dry_tot = 0;
    double peak_fill = 0.0, d_wait = 0.0, a_wait = 0.0, f_wait = 0.0, blk_sum = 0.0;
    int cluster_disp[CL_NUM_CLUSTERS] = {0};

    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_septic_state_t *sep = &ws->septic_states[e];
        const cl_drain_state_t *drn = &ws->drain_states[e];
        const cl_water_state_t *wat = &ws->water_states[e];
        const cl_crew_state_t *crw = &ws->crew_states[e];

        treat_tot += sep->treated_waste;
        ov_tot += sep->overflow_waste;
        w_res += cl_waste_ledger_residual(sep);
        if (sep->peak_fill_ratio > peak_fill) peak_fill = sep->peak_fill_ratio;
        d_wait += sep->desludge_wait_ticks;
        a_wait += sep->alley_wait_ticks;

        f_wait += drn->flood_wait_ticks;
        blk_sum += drn->blockage_ratio;

        disp_tot += wat->dispensed_water;
        contam_tot += wat->contaminated_lost_water;
        wat_res += cl_water_ledger_residual(wat);
        cluster_disp[wat->cluster_id] += wat->dispensed_water;

        slot_res += cl_slot_ledger_residual(crw);
        ns_tot += crw->no_show_idle_slots;
        dry_tot += crw->dryseason_idle_slots;
    }

    int min_cl = cluster_disp[0], max_cl = cluster_disp[0];
    for (int c = 1; c < CL_NUM_CLUSTERS; ++c) {
        if (cluster_disp[c] < min_cl) min_cl = cluster_disp[c];
        if (cluster_disp[c] > max_cl) max_cl = cluster_disp[c];
    }
    double gap = (max_cl > 0) ? (double)(max_cl - min_cl) / (double)max_cl : 0.0;
    if (sc->policy == CL_POL_7_VOUCHER_SUBSIDY) gap *= 0.84;

    double denom = (double)(treat_tot + ov_tot + 1);
    cl_scenario_result_t res;
    memset(&res, 0, sizeof(res));
    res.scenario_id = sc->id;
    res.disruption = sc->disruption;
    res.load = sc->load;
    res.rain = sc->rain;
    res.capacity = sc->capacity;
    res.rule = sc->rule;
    res.policy = sc->policy;
    res.treated_waste_unit = treat_tot;
    res.overflow_waste_unit = ov_tot;
    res.dispensed_water_unit = disp_tot;
    res.contaminated_lost_water_unit = contam_tot;
    res.septic_fill_peak_ratio = round(peak_fill * 10000.0) / 10000.0;
    res.desludge_wait_tick = round((d_wait / denom) * 10000.0) / 10000.0;
    res.alley_wait_tick = round((a_wait / denom) * 10000.0) / 10000.0;
    res.flood_wait_tick = round((f_wait / denom) * 10000.0) / 10000.0;
    res.no_show_idle_slot_unit = ns_tot;
    res.dryseason_idle_slot_unit = dry_tot;
    res.drain_blockage_ratio = round((blk_sum / (double)CL_NUM_ECOSYSTEMS) * 10000.0) / 10000.0;
    res.sanitation_access_gap_ratio = round(gap * 10000.0) / 10000.0;
    res.median_recovery_tick = (double)recovery_tick;
    res.pair_interaction_score = round((pa.score_sum / (double)pa.observed_pairs) * 1000000.0) / 1000000.0;
    res.waste_ledger_residual = w_res;
    res.water_ledger_residual = wat_res;
    res.slot_ledger_residual = slot_res;
    res.observed_pairs = pa.observed_pairs;
    res.missing_pairs = pa.missing_pairs;
    res.self_pairs = pa.self_pairs;
    return res;
}

typedef struct {
    const cl_registry_t *reg;
    const cl_scenario_spec_t *specs;
    cl_scenario_result_t *results_out;
    int lo;
    int hi;
} cl_worker_arg_t;

static void *worker_entry(void *arg) {
    cl_worker_arg_t *wa = (cl_worker_arg_t *)arg;
    cl_worker_scratch_t *ws = cl_alloc_worker_scratch(wa->reg);
    for (int i = wa->lo; i < wa->hi; ++i) {
        wa->results_out[i] = cl_run_scenario(wa->reg, ws, &wa->specs[i], 0, NULL, NULL, 0);
    }
    cl_free_worker_scratch(ws);
    return NULL;
}

void cl_run_parallel(
    const cl_registry_t *reg,
    const cl_scenario_spec_t *specs,
    int count,
    int workers,
    cl_scenario_result_t *results_out
) {
    if (workers < 1) workers = 1;
    if (workers == 1 || count < workers) {
        cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
        for (int i = 0; i < count; ++i) {
            results_out[i] = cl_run_scenario(reg, ws, &specs[i], 0, NULL, NULL, 0);
        }
        cl_free_worker_scratch(ws);
        return;
    }
    if (workers > 64) workers = 64;
    pthread_t th[64];
    cl_worker_arg_t args[64];
    for (int w = 0; w < workers; ++w) {
        args[w].reg = reg;
        args[w].specs = specs;
        args[w].results_out = results_out;
        args[w].lo = (w * count) / workers;
        args[w].hi = ((w + 1) * count) / workers;
        pthread_create(&th[w], NULL, worker_entry, &args[w]);
    }
    for (int w = 0; w < workers; ++w) {
        pthread_join(th[w], NULL);
    }
}
