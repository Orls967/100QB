//! Core 630-tick coastal marsh & mangrove simulation engine, three independent
//! integer ledgers, pre-allocated worker scratch buffers (`loop_allocs == 0`),
//! and reference/sentinel trace capture.

use crate::land_change::{
    advance_conversion_and_recovery, compute_fishpond_exchange, LandChangeParams,
    RESTORATION_LAG_TICKS,
};
use crate::pairs::{evaluate_all_pairs, FlatTopology, PairBitmap, PairEntityState};
use crate::registry::{
    Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS, NUM_ENTITIES,
};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{PolicyLevers, ScenarioSpec, NUM_POLICIES, TICKS_PER_CYCLE, TOTAL_TICKS};
use crate::sediment::{sample_cluster_sediment_inflow, trap_sediment_by_vegetation, TrapParams};
use crate::surge::{propagate_clustered_surge, sample_cluster_storm_forcing, SurgeLevers};

/// Pre-allocated per-worker scratch buffers so the scenario hot-loop performs 0 heap allocations.
pub struct WorkerScratch {
    pub mobile: [i64; NUM_ENTITIES],
    pub bed: [i64; NUM_ENTITIES],
    pub cover: [i64; NUM_ENTITIES],
    pub stressed: [bool; NUM_ENTITIES],
    pub lag_queues: [[i64; RESTORATION_LAG_TICKS]; NUM_ENTITIES],
    pub ent_cluster: [u8; NUM_ENTITIES],
    pub ent_cover_frac: [f64; NUM_ENTITIES],
    pub ent_surge: [f64; NUM_ENTITIES],
    pub ent_bed_ratio: [f64; NUM_ENTITIES],
    pub cluster_forcing: [f64; NUM_CLUSTERS],
    pub cluster_inflow: [f64; NUM_CLUSTERS],
    pub cluster_cover_sum: [f64; NUM_CLUSTERS],
    pub cluster_cover_cnt: [u32; NUM_CLUSTERS],
    pub cluster_mean_cover: [f64; NUM_CLUSTERS],
    pub cluster_prot_surge: [f64; NUM_CLUSTERS],
    pub cluster_neigh_surge: [f64; NUM_CLUSTERS],
    pub eco_cover_sum: [i64; NUM_ECOSYSTEMS],
    pub bitmap: PairBitmap,
}

impl WorkerScratch {
    pub fn new(reg: &Registry) -> Self {
        let mut ent_cluster = [0u8; NUM_ENTITIES];
        for (i, e) in reg.entities.iter().enumerate() {
            ent_cluster[i] = e.cluster_id as u8;
        }
        Self {
            mobile: [0; NUM_ENTITIES],
            bed: [0; NUM_ENTITIES],
            cover: [0; NUM_ENTITIES],
            stressed: [false; NUM_ENTITIES],
            lag_queues: [[0; RESTORATION_LAG_TICKS]; NUM_ENTITIES],
            ent_cluster,
            ent_cover_frac: [0.0; NUM_ENTITIES],
            ent_surge: [0.0; NUM_ENTITIES],
            ent_bed_ratio: [0.0; NUM_ENTITIES],
            cluster_forcing: [0.0; NUM_CLUSTERS],
            cluster_inflow: [0.0; NUM_CLUSTERS],
            cluster_cover_sum: [0.0; NUM_CLUSTERS],
            cluster_cover_cnt: [0; NUM_CLUSTERS],
            cluster_mean_cover: [0.0; NUM_CLUSTERS],
            cluster_prot_surge: [0.0; NUM_CLUSTERS],
            cluster_neigh_surge: [0.0; NUM_CLUSTERS],
            eco_cover_sum: [0; NUM_ECOSYSTEMS],
            bitmap: PairBitmap::new(),
        }
    }
}

#[derive(Clone, Debug, Default)]
pub struct ScenarioMetrics {
    pub scenario_id: u32,
    pub disturbance_idx: usize,
    pub storm_idx: usize,
    pub sediment_idx: usize,
    pub capacity_idx: usize,
    pub rule_idx: usize,
    pub policy_id: usize,
    pub incoming_sediment_unit: i64,
    pub trapped_sediment_unit: i64,
    pub exported_sediment_unit: i64,
    pub resuspended_sediment_unit: i64,
    pub final_mobile_sediment_unit: i64,
    pub final_bed_sediment_unit: i64,
    pub vegetation_cover_unit: i64,
    pub cycle3_cover_unit: i64,
    pub land_conversion_area_unit: i64,
    pub recruitment_unit: i64,
    pub mortality_unit: i64,
    pub peak_surge_exposure_unit: f64,
    pub protected_surge_exposure: f64,
    pub neighbor_surge_exposure: f64,
    pub surge_attenuation_ratio: f64,
    pub fishpond_exchange_water_unit: i64,
    pub habitat_connectivity_ratio: f64,
    pub median_recovery_tick: f64,
    pub mean_pair_flux: f64,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub mobile_ledger_residual: i64,
    pub bed_ledger_residual: i64,
    pub cover_ledger_residual: i64,
    pub eco_final_cover: [i64; NUM_ECOSYSTEMS],
}

#[derive(Clone, Debug)]
pub struct TraceStep {
    pub scenario_id: u32,
    pub tick: usize,
    pub total_cover: i64,
    pub total_bed: i64,
    pub total_mobile: i64,
    pub mean_surge: f64,
    pub trapped_step: i64,
}

/// Options controlling placebo zero-label mode, hole injection, and trace capture.
pub struct RunOpts<'a> {
    pub placebo_zero_label: bool,
    pub hole_pair: Option<(usize, usize)>,
    pub capture_trace: Option<&'a mut Vec<TraceStep>>,
}

pub fn run_single_scenario(
    spec: ScenarioSpec,
    reg: &Registry,
    topo: &FlatTopology,
    scratch: &mut WorkerScratch,
    opts: RunOpts<'_>,
) -> ScenarioMetrics {
    let eff_policy = if opts.placebo_zero_label { 0 } else { spec.policy_id };
    let levers = PolicyLevers::for_policy(eff_policy);
    let mut rng = Xoshiro256Pp::from_seed(spec.crn_seed);
    let hole_pair = opts.hole_pair;
    let mut trace_vec = opts.capture_trace;

    let mut init_mobile = 0i64;
    let mut init_bed = 0i64;
    let mut init_cover = 0i64;

    for i in 0..NUM_ENTITIES {
        let e = &reg.entities[i];
        scratch.mobile[i] = e.initial_mobile_unit;
        scratch.bed[i] = e.initial_bed_unit;
        scratch.cover[i] = e.initial_cover_unit;
        scratch.stressed[i] = false;
        scratch.lag_queues[i].fill(0);
        init_mobile += e.initial_mobile_unit;
        init_bed += e.initial_bed_unit;
        init_cover += e.initial_cover_unit;
    }

    let mut total_incoming = 0i64;
    let mut total_trapped = 0i64;
    let mut total_resuspended = 0i64;
    let mut total_exported = 0i64;
    let mut total_recruitment = 0i64;
    let mut total_mortality = 0i64;
    let mut total_converted = 0i64;
    let mut total_fishpond_exchange = 0i64;
    let mut peak_surge = 0.0f64;
    let mut sum_prot_surge = 0.0f64;
    let mut sum_neigh_surge = 0.0f64;
    let mut sum_raw_surge = 0.0f64;
    let mut sum_att_surge = 0.0f64;
    let mut sum_corridor_conn = 0.0f64;
    let mut cycle3_cover_sum = 0i64;
    let mut recovery_ticks_sum = 0.0f64;
    let mut recovery_events = 0usize;

    for tick in 0..TOTAL_TICKS {
        let cycle = tick / TICKS_PER_CYCLE;

        // 1. Sample cluster-level shared storm forcing and sediment inflow
        sample_cluster_storm_forcing(
            &mut rng,
            spec.storm,
            spec.disturbance,
            tick,
            &mut scratch.cluster_forcing,
        );
        for cid in 0..NUM_CLUSTERS {
            scratch.cluster_inflow[cid] = sample_cluster_sediment_inflow(
                &mut rng,
                spec.sediment,
                spec.disturbance,
                tick,
                cid,
            );
        }

        // 2. Compute current mean cover fraction per cluster
        scratch.cluster_cover_sum.fill(0.0);
        scratch.cluster_cover_cnt.fill(0);
        for i in 0..NUM_ENTITIES {
            let cid = usize::from(scratch.ent_cluster[i]);
            let max_c = reg.entities[i].max_cover_unit.max(1) as f64;
            scratch.cluster_cover_sum[cid] += (scratch.cover[i] as f64) / max_c;
            scratch.cluster_cover_cnt[cid] += 1;
        }
        let mut mean_stress = 0.0f64;
        for cid in 0..NUM_CLUSTERS {
            let cnt = scratch.cluster_cover_cnt[cid].max(1) as f64;
            scratch.cluster_mean_cover[cid] = (scratch.cluster_cover_sum[cid] / cnt).clamp(0.0, 1.0);
            mean_stress += scratch.cluster_forcing[cid];
        }
        mean_stress /= NUM_CLUSTERS as f64;

        let (rule_trap, rule_rec, rule_bar, rule_cor) =
            spec.rule.priority_weights(cycle, mean_stress);

        // 3. Propagate clustered surge across the 10-cluster coastal graph
        let surge_levers = SurgeLevers {
            barrier_protection_frac: levers.barrier_protection_frac,
            barrier_reflection_frac: levers.barrier_reflection_frac,
            setback_attenuation: levers.setback_storage_attenuation,
            rule_barrier_mult: rule_bar,
        };
        propagate_clustered_surge(
            &reg.clusters,
            &scratch.cluster_forcing,
            &scratch.cluster_mean_cover,
            &surge_levers,
            &mut scratch.cluster_prot_surge,
            &mut scratch.cluster_neigh_surge,
        );

        let mut step_trapped = 0i64;
        let mut step_cover_sum = 0i64;
        let mut step_bed_sum = 0i64;
        let mut step_mobile_sum = 0i64;
        let mut step_surge_sum = 0.0f64;

        // 4. Advance sediment trapping, substrate hysteresis, conversion, and recovery per entity
        for i in 0..NUM_ENTITIES {
            let e = &reg.entities[i];
            let eco = &reg.ecosystems[e.ecosystem_id];
            let cid = e.cluster_id;

            let inflow = (scratch.cluster_inflow[cid] * (0.6 + 0.4 * eco.trapping_coeff))
                .round()
                .max(1.0) as i64;
            scratch.mobile[i] += inflow;
            total_incoming += inflow;

            let local_surge = if e.is_protected_node {
                let s = scratch.cluster_prot_surge[cid];
                sum_prot_surge += s;
                s
            } else if e.is_neighbor_reflect_target {
                let s = scratch.cluster_neigh_surge[cid];
                sum_neigh_surge += s;
                s
            } else {
                0.5 * (scratch.cluster_prot_surge[cid] + scratch.cluster_neigh_surge[cid])
            };

            let raw_f = scratch.cluster_forcing[cid];
            sum_raw_surge += raw_f;
            sum_att_surge += local_surge;
            if local_surge > peak_surge {
                peak_surge = local_surge;
            }
            step_surge_sum += local_surge;

            let trap_params = TrapParams {
                mobile_unit: scratch.mobile[i],
                bed_unit: scratch.bed[i],
                initial_bed_unit: e.initial_bed_unit,
                cover_unit: scratch.cover[i],
                max_cover_unit: e.max_cover_unit,
                trapping_coeff: eco.trapping_coeff,
                erosion_sensitivity: eco.erosion_sensitivity,
                surge_exposure: local_surge,
                bypass_frac: levers.sediment_bypass_frac,
                gate_retention_boost: levers.gate_retention_boost,
                rule_trapping_mult: rule_trap,
                cap_factor: spec.capacity_factor,
            };
            let (trapped, res_susp, exported) =
                trap_sediment_by_vegetation(&trap_params, &mut scratch.stressed[i]);

            scratch.mobile[i] = scratch.mobile[i] + res_susp - trapped - exported;
            scratch.bed[i] = scratch.bed[i] - res_susp + trapped;
            total_trapped += trapped;
            total_resuspended += res_susp;
            total_exported += exported;
            step_trapped += trapped;

            let was_stressed = scratch.stressed[i];
            let lc_params = LandChangeParams {
                cover_unit: scratch.cover[i],
                max_cover_unit: e.max_cover_unit,
                initial_bed_unit: e.initial_bed_unit,
                bed_unit: scratch.bed[i],
                stressed_substrate: was_stressed,
                surge_exposure: local_surge,
                conversion_pressure: eco.conversion_pressure,
                recovery_rate: eco.recovery_rate,
                zoning_protection: levers.zoning_corridor_protection,
                restoration_boost: levers.restoration_rate_boost,
                restoration_budget_cap: levers.restoration_budget_cap,
                corridor_boost: levers.corridor_connectivity_boost,
                rule_recovery_mult: rule_rec,
                rule_corridor_mult: rule_cor,
                disturbance: spec.disturbance,
                tick,
                cluster_id: cid,
            };
            let (rec, mort, conv, cor_contrib) =
                advance_conversion_and_recovery(&lc_params, &mut scratch.lag_queues[i]);

            scratch.cover[i] = scratch.cover[i] + rec - mort - conv;
            total_recruitment += rec;
            total_mortality += mort;
            total_converted += conv;
            sum_corridor_conn += cor_contrib;

            if rec > mort && scratch.cover[i] < e.max_cover_unit {
                recovery_ticks_sum += (tick_recovery_est(e.max_cover_unit - scratch.cover[i], rec - mort)) as f64;
                recovery_events += 1;
            }

            if eco.zone_tier == 3 || eco.code == "Fishponds" || eco.code == "CreekNetworks" {
                total_fishpond_exchange += compute_fishpond_exchange(
                    e.land_area_unit,
                    levers.fishpond_land_penalty,
                    levers.gate_exchange_penalty,
                    local_surge,
                    spec.capacity_factor,
                );
            }

            if cycle == 2 {
                cycle3_cover_sum += scratch.cover[i];
            }

            step_cover_sum += scratch.cover[i];
            step_bed_sum += scratch.bed[i];
            step_mobile_sum += scratch.mobile[i];
        }

        if let Some(ref mut tv) = trace_vec {
            if tick % 10 == 0 || tick == TOTAL_TICKS - 1 {
                tv.push(TraceStep {
                    scenario_id: spec.id,
                    tick,
                    total_cover: step_cover_sum,
                    total_bed: step_bed_sum,
                    total_mobile: step_mobile_sum,
                    mean_surge: step_surge_sum / (NUM_ENTITIES as f64),
                    trapped_step: step_trapped,
                });
            }
        }
    }

    // 5. Finalize entity state arrays & per-ecosystem cover totals for all-pairs audit
    scratch.eco_cover_sum.fill(0);
    let mut final_mobile = 0i64;
    let mut final_bed = 0i64;
    let mut final_cover = 0i64;

    for i in 0..NUM_ENTITIES {
        let e = &reg.entities[i];
        final_mobile += scratch.mobile[i];
        final_bed += scratch.bed[i];
        final_cover += scratch.cover[i];
        scratch.eco_cover_sum[e.ecosystem_id] += scratch.cover[i];
        scratch.ent_cover_frac[i] =
            (scratch.cover[i] as f64) / (e.max_cover_unit.max(1) as f64);
        scratch.ent_surge[i] = scratch.cluster_prot_surge[e.cluster_id];
        scratch.ent_bed_ratio[i] =
            (scratch.bed[i] as f64) / (e.initial_bed_unit.max(1) as f64);
    }

    // 6. Independent integer ledger checks (zero residual)
    let mobile_lhs = init_mobile + total_incoming + total_resuspended;
    let mobile_rhs = total_exported + total_trapped + final_mobile;
    let mobile_ledger_residual = mobile_lhs - mobile_rhs;

    let bed_lhs = init_bed + total_trapped;
    let bed_rhs = total_resuspended + final_bed;
    let bed_ledger_residual = bed_lhs - bed_rhs;

    let cover_lhs = init_cover + total_recruitment;
    let cover_rhs = total_mortality + total_converted + final_cover;
    let cover_ledger_residual = cover_lhs - cover_rhs;

    // 7. Full directed all-pairs evaluation (1,039,380 pairs) with CRN pair seed
    let pair_seed = spec.id / (NUM_POLICIES as u32);
    let pair_state = PairEntityState {
        entity_cluster: &scratch.ent_cluster,
        entity_cover_frac: &scratch.ent_cover_frac,
        entity_surge: &scratch.ent_surge,
        entity_bed_ratio: &scratch.ent_bed_ratio,
    };
    let pair_eval = evaluate_all_pairs(
        pair_seed,
        &pair_state,
        topo,
        &mut scratch.bitmap,
        hole_pair,
    );

    let denom_ticks_ent = (TOTAL_TICKS * NUM_ENTITIES) as f64;
    let surge_attenuation_ratio = if sum_raw_surge > 0.0 {
        (1.0 - sum_att_surge / sum_raw_surge).clamp(-1.0, 1.0)
    } else {
        0.0
    };
    let habitat_connectivity_ratio = (sum_corridor_conn / denom_ticks_ent).clamp(0.0, 1.5);
    let median_recovery_tick = if recovery_events > 0 {
        (recovery_ticks_sum / (recovery_events as f64)).clamp(1.0, 630.0)
    } else {
        630.0
    };

    ScenarioMetrics {
        scenario_id: spec.id,
        disturbance_idx: spec.disturbance as usize,
        storm_idx: spec.storm as usize,
        sediment_idx: spec.sediment as usize,
        capacity_idx: spec.capacity_idx,
        rule_idx: spec.rule as usize,
        policy_id: spec.policy_id,
        incoming_sediment_unit: total_incoming,
        trapped_sediment_unit: total_trapped,
        exported_sediment_unit: total_exported,
        resuspended_sediment_unit: total_resuspended,
        final_mobile_sediment_unit: final_mobile,
        final_bed_sediment_unit: final_bed,
        vegetation_cover_unit: final_cover,
        cycle3_cover_unit: cycle3_cover_sum / (TICKS_PER_CYCLE as i64),
        land_conversion_area_unit: total_converted,
        recruitment_unit: total_recruitment,
        mortality_unit: total_mortality,
        peak_surge_exposure_unit: peak_surge * 100.0,
        protected_surge_exposure: (sum_prot_surge / denom_ticks_ent) * 100.0,
        neighbor_surge_exposure: (sum_neigh_surge / denom_ticks_ent) * 100.0,
        surge_attenuation_ratio,
        fishpond_exchange_water_unit: total_fishpond_exchange,
        habitat_connectivity_ratio,
        median_recovery_tick,
        mean_pair_flux: pair_eval.mean_pair_flux,
        observed_pairs: pair_eval.observed_pairs,
        missing_pairs: pair_eval.missing_pairs,
        self_pairs: pair_eval.self_pairs,
        mobile_ledger_residual,
        bed_ledger_residual,
        cover_ledger_residual,
        eco_final_cover: scratch.eco_cover_sum,
    }
}

#[inline]
fn tick_recovery_est(deficit: i64, net_rec: i64) -> i64 {
    if net_rec <= 0 {
        630
    } else {
        (deficit / net_rec).clamp(1, 630)
    }
}
