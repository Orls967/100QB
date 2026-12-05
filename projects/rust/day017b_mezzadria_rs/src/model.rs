//! Core 630-tick inter-farm nutrient cycling simulation engine, three independent
//! integer ledgers, pre-allocated worker scratch buffers (`loop_allocs == 0`),
//! and reference/sentinel trace capture.

use crate::leaching::{
    compute_district_leachate_exposure, leach_nutrients_by_rain, sample_district_rain_forcing,
    LeachParams,
};
use crate::nutrient::{
    apply_amendments_to_fields, sample_district_amendment_supply, AmendmentParams,
    MINERALIZATION_LAG_TICKS,
};
use crate::pairs::{evaluate_all_pairs, AgriPairState, FlatDistrictGraph, PairBitmap};
use crate::registry::{FarmRegistry, NUM_DISTRICTS, NUM_ECOSYSTEMS, NUM_ENTITIES};
use crate::rng::Xoshiro256Pp;
use crate::rotation::{
    rotate_crops_and_fix_nitrogen, CropPhase, RotationParams, COVER_CROP_LAG_TICKS,
};
use crate::scenarios::{
    FarmDisturbance, MezzadriaLevers, MezzadriaScenario, NUM_POLICIES, TICKS_PER_CYCLE,
    TOTAL_TICKS,
};

pub struct FarmWorkerScratch {
    pub soil_n: [i64; NUM_ENTITIES],
    pub amend_stock: [i64; NUM_ENTITIES],
    pub soc: [i64; NUM_ENTITIES],
    pub degraded: [bool; NUM_ENTITIES],
    pub crop_phase: [CropPhase; NUM_ENTITIES],
    pub mono_streak: [u16; NUM_ENTITIES],
    pub min_lag: [[i64; MINERALIZATION_LAG_TICKS]; NUM_ENTITIES],
    pub cover_lag: [[f64; COVER_CROP_LAG_TICKS]; NUM_ENTITIES],
    pub ent_district: [u8; NUM_ENTITIES],
    pub ent_soil_n_ratio: [f64; NUM_ENTITIES],
    pub ent_soc_ratio: [f64; NUM_ENTITIES],
    pub ent_leach_exp: [f64; NUM_ENTITIES],
    pub dist_rain: [f64; NUM_DISTRICTS],
    pub dist_supply: [f64; NUM_DISTRICTS],
    pub dist_shipped_pool: [i64; NUM_DISTRICTS],
    pub dist_cover_sum: [f64; NUM_DISTRICTS],
    pub dist_cover_cnt: [u32; NUM_DISTRICTS],
    pub dist_mean_cover: [f64; NUM_DISTRICTS],
    pub dist_prot_exp: [f64; NUM_DISTRICTS],
    pub dist_neigh_exp: [f64; NUM_DISTRICTS],
    pub eco_soil_n_sum: [i64; NUM_ECOSYSTEMS],
    pub bitmap: PairBitmap,
}

impl FarmWorkerScratch {
    pub fn new(reg: &FarmRegistry) -> Self {
        let mut ent_district = [0u8; NUM_ENTITIES];
        for (i, e) in reg.entities.iter().enumerate() {
            ent_district[i] = e.district_id as u8;
        }
        Self {
            soil_n: [0; NUM_ENTITIES],
            amend_stock: [0; NUM_ENTITIES],
            soc: [0; NUM_ENTITIES],
            degraded: [false; NUM_ENTITIES],
            crop_phase: [CropPhase::Cereal; NUM_ENTITIES],
            mono_streak: [0; NUM_ENTITIES],
            min_lag: [[0; MINERALIZATION_LAG_TICKS]; NUM_ENTITIES],
            cover_lag: [[0.10; COVER_CROP_LAG_TICKS]; NUM_ENTITIES],
            ent_district,
            ent_soil_n_ratio: [0.0; NUM_ENTITIES],
            ent_soc_ratio: [0.0; NUM_ENTITIES],
            ent_leach_exp: [0.0; NUM_ENTITIES],
            dist_rain: [0.0; NUM_DISTRICTS],
            dist_supply: [0.0; NUM_DISTRICTS],
            dist_shipped_pool: [0; NUM_DISTRICTS],
            dist_cover_sum: [0.0; NUM_DISTRICTS],
            dist_cover_cnt: [0; NUM_DISTRICTS],
            dist_mean_cover: [0.0; NUM_DISTRICTS],
            dist_prot_exp: [0.0; NUM_DISTRICTS],
            dist_neigh_exp: [0.0; NUM_DISTRICTS],
            eco_soil_n_sum: [0; NUM_ECOSYSTEMS],
            bitmap: PairBitmap::new(),
        }
    }
}

#[derive(Clone, Debug, Default)]
pub struct FarmScenarioMetrics {
    pub scenario_id: u32,
    pub disturbance_idx: usize,
    pub rain_idx: usize,
    pub amendment_idx: usize,
    pub storage_idx: usize,
    pub rule_idx: usize,
    pub policy_id: usize,
    pub applied_nutrient_unit: i64,
    pub crop_offtake_unit: i64,
    pub leached_nutrient_unit: i64,
    pub cycle3_leached_unit: i64,
    pub final_soil_nutrient_unit: i64,
    pub source_final_soil_n: i64,
    pub soil_organic_carbon_unit: i64,
    pub amendment_transferred_unit: i64,
    pub monoculture_area_unit: i64,
    pub peak_leachate_exposure_unit: f64,
    pub protected_leachate_exposure: f64,
    pub neighbor_leachate_exposure: f64,
    pub nutrient_use_efficiency_ratio: f64,
    pub rotation_complementarity_ratio: f64,
    pub compost_yard_throughput_unit: i64,
    pub median_recovery_tick: f64,
    pub mean_pair_flux: f64,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub soil_ledger_residual: i64,
    pub amend_ledger_residual: i64,
    pub soc_ledger_residual: i64,
    pub eco_final_soil_n: [i64; NUM_ECOSYSTEMS],
}

#[derive(Clone, Debug)]
pub struct FarmTraceStep {
    pub scenario_id: u32,
    pub tick: usize,
    pub total_soil_n: i64,
    pub total_amend_stock: i64,
    pub total_soc: i64,
    pub mean_leach_exp: f64,
    pub leached_step: i64,
}

pub struct FarmRunOpts<'a> {
    pub placebo_zero_label: bool,
    pub hole_pair: Option<(usize, usize)>,
    pub capture_trace: Option<&'a mut Vec<FarmTraceStep>>,
}

pub fn run_farm_scenario(
    spec: MezzadriaScenario,
    reg: &FarmRegistry,
    graph: &FlatDistrictGraph,
    scratch: &mut FarmWorkerScratch,
    opts: FarmRunOpts<'_>,
) -> FarmScenarioMetrics {
    let eff_policy = if opts.placebo_zero_label { 0 } else { spec.policy_id };
    let levers = MezzadriaLevers::for_policy(eff_policy);
    let mut rng = Xoshiro256Pp::from_seed(spec.crn_seed);
    let hole_pair = opts.hole_pair;
    let mut trace_vec = opts.capture_trace;

    let mut init_soil_n = 0i64;
    let mut init_amend = 0i64;
    let mut init_soc = 0i64;

    for i in 0..NUM_ENTITIES {
        let e = &reg.entities[i];
        scratch.soil_n[i] = e.initial_soil_n;
        scratch.amend_stock[i] = e.initial_amendment_stock;
        scratch.soc[i] = e.initial_soc;
        scratch.degraded[i] = false;
        scratch.crop_phase[i] = match i % 3 {
            0 => CropPhase::Cereal,
            1 => CropPhase::Legume,
            _ => CropPhase::Fallow,
        };
        scratch.mono_streak[i] = 0;
        scratch.min_lag[i].fill(0);
        scratch.cover_lag[i].fill(0.12);
        init_soil_n += e.initial_soil_n;
        init_amend += e.initial_amendment_stock;
        init_soc += e.initial_soc;
    }
    scratch.dist_shipped_pool.fill(0);

    let mut tot_produced_amend = 0i64;
    let mut tot_received_amend = 0i64;
    let mut tot_applied_amend = 0i64;
    let mut tot_shipped_amend = 0i64;
    let mut tot_applied_manure_n = 0i64;
    let mut tot_applied_compost_n = 0i64;
    let mut tot_fixed_n = 0i64;
    let mut tot_offtake_n = 0i64;
    let mut tot_leached_n = 0i64;
    let mut cycle3_leached_n = 0i64;
    let mut tot_humified_c = 0i64;
    let mut tot_mineralized_c = 0i64;
    let mut tot_compost_thru = 0i64;
    let mut mono_area_ticks = 0i64;
    let mut peak_leach_exp = 0.0f64;
    let mut sum_prot_leach = 0.0f64;
    let mut sum_neigh_leach = 0.0f64;
    let mut sum_comp_score = 0.0f64;
    let mut recov_ticks_sum = 0.0f64;
    let mut recov_events = 0usize;

    for tick in 0..TOTAL_TICKS {
        let cycle = tick / TICKS_PER_CYCLE;

        sample_district_rain_forcing(
            &mut rng,
            spec.rain,
            spec.disturbance,
            tick,
            &mut scratch.dist_rain,
        );
        for did in 0..NUM_DISTRICTS {
            scratch.dist_supply[did] = sample_district_amendment_supply(
                &mut rng,
                spec.amendment,
                spec.disturbance,
                tick,
                did,
            );
        }

        // Compute mean active cover fraction per district from lag queue
        scratch.dist_cover_sum.fill(0.0);
        scratch.dist_cover_cnt.fill(0);
        let slot = tick % COVER_CROP_LAG_TICKS;
        for i in 0..NUM_ENTITIES {
            let did = usize::from(scratch.ent_district[i]);
            scratch.dist_cover_sum[did] += scratch.cover_lag[i][slot];
            scratch.dist_cover_cnt[did] += 1;
        }
        let mut mean_rain = 0.0f64;
        for did in 0..NUM_DISTRICTS {
            let cnt = scratch.dist_cover_cnt[did].max(1) as f64;
            scratch.dist_mean_cover[did] = (scratch.dist_cover_sum[did] / cnt).clamp(0.0, 1.0);
            mean_rain += scratch.dist_rain[did];
        }
        mean_rain /= NUM_DISTRICTS as f64;

        let (rule_uptake, rule_leach_shield, rule_transfer, rule_rot) =
            spec.rule.priority_weights(cycle, mean_rain);

        compute_district_leachate_exposure(
            &reg.districts,
            &scratch.dist_rain,
            &scratch.dist_mean_cover,
            levers.riparian_protection_frac,
            levers.riparian_neighbor_conc,
            &mut scratch.dist_prot_exp,
            &mut scratch.dist_neigh_exp,
        );

        let drought_active =
            spec.disturbance == FarmDisturbance::D8DroughtStress && (150..210).contains(&tick);

        let mut step_leached = 0i64;
        let mut step_soil_n = 0i64;
        let mut step_amend = 0i64;
        let mut step_soc = 0i64;
        let mut step_exp_sum = 0.0f64;

        // Per-tick next-tick shipped pool
        let mut next_shipped_pool = [0i64; NUM_DISTRICTS];

        for i in 0..NUM_ENTITIES {
            let e = &reg.entities[i];
            let eco = &reg.ecosystems[e.ecosystem_id];
            let did = e.district_id;

            let produced = (scratch.dist_supply[did] * (0.35 + eco.manure_production_rate))
                .round()
                .max(0.0) as i64;
            let received = if e.is_deficit_farm || eco.code == "CompostYards" {
                let prev_did = (did + NUM_DISTRICTS - 1) % NUM_DISTRICTS;
                (scratch.dist_shipped_pool[prev_did] / 30).max(0)
            } else {
                0
            };

            let prev_cover = scratch.cover_lag[i][tick % COVER_CROP_LAG_TICKS];
            let amd_out = apply_amendments_to_fields(
                &AmendmentParams {
                    amendment_stock: scratch.amend_stock[i],
                    produced_unit: produced,
                    received_unit: received,
                    soc_unit: scratch.soc[i],
                    initial_soc: e.initial_soc,
                    is_source_farm: e.is_source_farm,
                    is_compost_yard: eco.code == "CompostYards",
                    manure_export_boost: levers.manure_export_boost,
                    split_app_delay_factor: levers.split_app_delay_factor,
                    compost_centralization: levers.compost_centralization,
                    coop_trade_boost: levers.coop_trade_corridor_boost,
                    rule_transfer_mult: rule_transfer,
                    storage_factor: spec.storage_factor,
                    active_cover_frac: prev_cover,
                    drought_active,
                    tick,
                },
                &mut scratch.min_lag[i],
                &mut scratch.degraded[i],
            );

            scratch.amend_stock[i] = scratch.amend_stock[i] + produced + received
                - amd_out.applied_amendment
                - amd_out.shipped_amendment;
            next_shipped_pool[did] += amd_out.shipped_amendment;
            scratch.soc[i] = scratch.soc[i] + amd_out.humified_c - amd_out.mineralized_c;

            tot_produced_amend += produced;
            tot_received_amend += received;
            tot_applied_amend += amd_out.applied_amendment;
            tot_shipped_amend += amd_out.shipped_amendment;
            tot_applied_manure_n += amd_out.applied_manure_n;
            tot_applied_compost_n += amd_out.applied_compost_n;
            tot_humified_c += amd_out.humified_c;
            tot_mineralized_c += amd_out.mineralized_c;
            tot_compost_thru += amd_out.compost_throughput;

            let rot_out = rotate_crops_and_fix_nitrogen(
                &RotationParams {
                    soil_n: scratch.soil_n[i] + amd_out.applied_manure_n + amd_out.applied_compost_n,
                    fixation_potential: eco.fixation_potential,
                    uptake_coeff: eco.uptake_coeff,
                    legume_mandate_boost: levers.legume_mandate_boost,
                    cash_crop_penalty: levers.cash_crop_land_penalty,
                    cover_crop_boost: levers.cover_crop_boost,
                    shared_land_budget_cap: levers.shared_land_budget_cap,
                    rule_uptake_mult: rule_uptake,
                    rule_rotation_mult: rule_rot,
                    disturbance: spec.disturbance,
                    drought_active,
                    tick,
                    district_id: did,
                },
                &mut scratch.crop_phase[i],
                &mut scratch.mono_streak[i],
                &mut scratch.cover_lag[i],
            );

            if rot_out.is_monoculture {
                mono_area_ticks += e.parcel_area_unit;
            }
            sum_comp_score += rot_out.rotation_complement_score;

            let local_leach_exp = if e.is_riparian_protected {
                let v = scratch.dist_prot_exp[did];
                sum_prot_leach += v;
                v
            } else if e.is_downslope_neighbor {
                let v = scratch.dist_neigh_exp[did];
                sum_neigh_leach += v;
                v
            } else {
                0.5 * (scratch.dist_prot_exp[did] + scratch.dist_neigh_exp[did])
            };

            if local_leach_exp > peak_leach_exp {
                peak_leach_exp = local_leach_exp;
            }
            step_exp_sum += local_leach_exp;

            let soil_before_leach = scratch.soil_n[i]
                + amd_out.applied_manure_n
                + amd_out.applied_compost_n
                + rot_out.fixed_n
                - rot_out.crop_offtake_n;

            let leached = leach_nutrients_by_rain(
                &LeachParams {
                    soil_n: soil_before_leach,
                    leaching_susceptibility: eco.leaching_susceptibility,
                    retention_capacity: eco.retention_capacity,
                    active_cover_frac: rot_out.active_cover_frac,
                    split_app_leach_reduction: levers.split_app_leach_reduction,
                    rule_leach_shield,
                    storage_factor: spec.storage_factor,
                    degraded_soil: scratch.degraded[i],
                },
                local_leach_exp,
            );

            scratch.soil_n[i] = soil_before_leach - leached;
            tot_fixed_n += rot_out.fixed_n;
            tot_offtake_n += rot_out.crop_offtake_n;
            tot_leached_n += leached;
            step_leached += leached;
            if cycle == 2 {
                cycle3_leached_n += leached;
            }

            let net_gain =
                amd_out.applied_manure_n + amd_out.applied_compost_n + rot_out.fixed_n - rot_out.crop_offtake_n - leached;
            if net_gain > 0 && scratch.soil_n[i] < e.initial_soil_n {
                let est = ((e.initial_soil_n - scratch.soil_n[i]) / net_gain).clamp(1, 630);
                recov_ticks_sum += est as f64;
                recov_events += 1;
            }

            step_soil_n += scratch.soil_n[i];
            step_amend += scratch.amend_stock[i];
            step_soc += scratch.soc[i];
        }

        scratch.dist_shipped_pool = next_shipped_pool;

        if let Some(ref mut tv) = trace_vec {
            if tick % 10 == 0 || tick == TOTAL_TICKS - 1 {
                tv.push(FarmTraceStep {
                    scenario_id: spec.id,
                    tick,
                    total_soil_n: step_soil_n,
                    total_amend_stock: step_amend,
                    total_soc: step_soc,
                    mean_leach_exp: step_exp_sum / (NUM_ENTITIES as f64),
                    leached_step: step_leached,
                });
            }
        }
    }

    scratch.eco_soil_n_sum.fill(0);
    let mut final_soil_n = 0i64;
    let mut source_final_soil_n = 0i64;
    let mut final_amend = 0i64;
    let mut final_soc = 0i64;

    for i in 0..NUM_ENTITIES {
        let e = &reg.entities[i];
        final_soil_n += scratch.soil_n[i];
        if e.is_source_farm {
            source_final_soil_n += scratch.soil_n[i];
        }
        final_amend += scratch.amend_stock[i];
        final_soc += scratch.soc[i];
        scratch.eco_soil_n_sum[e.ecosystem_id] += scratch.soil_n[i];
        scratch.ent_soil_n_ratio[i] =
            (scratch.soil_n[i] as f64) / (e.initial_soil_n.max(1) as f64);
        scratch.ent_soc_ratio[i] = (scratch.soc[i] as f64) / (e.initial_soc.max(1) as f64);
        scratch.ent_leach_exp[i] = scratch.dist_prot_exp[e.district_id];
    }

    // Three independent integer ledgers
    let soil_lhs = init_soil_n + tot_applied_manure_n + tot_applied_compost_n + tot_fixed_n;
    let soil_rhs = tot_offtake_n + tot_leached_n + final_soil_n;
    let soil_ledger_residual = soil_lhs - soil_rhs;

    let amend_lhs = init_amend + tot_produced_amend + tot_received_amend;
    let amend_rhs = tot_applied_amend + tot_shipped_amend + final_amend;
    let amend_ledger_residual = amend_lhs - amend_rhs;

    let soc_lhs = init_soc + tot_humified_c;
    let soc_rhs = tot_mineralized_c + final_soc;
    let soc_ledger_residual = soc_lhs - soc_rhs;

    let pair_seed = spec.id / (NUM_POLICIES as u32);
    let pair_res = evaluate_all_pairs(
        pair_seed,
        &AgriPairState {
            entity_district: &scratch.ent_district,
            entity_soil_n_ratio: &scratch.ent_soil_n_ratio,
            entity_soc_ratio: &scratch.ent_soc_ratio,
            entity_leach_exp: &scratch.ent_leach_exp,
        },
        graph,
        &mut scratch.bitmap,
        hole_pair,
    );

    let applied_n_tot = tot_applied_manure_n + tot_applied_compost_n;
    let nue = if applied_n_tot + tot_fixed_n > 0 {
        (tot_offtake_n as f64) / ((applied_n_tot + tot_fixed_n) as f64)
    } else {
        0.0
    };
    let denom = (TOTAL_TICKS * NUM_ENTITIES) as f64;
    let rot_comp = (sum_comp_score / denom).clamp(0.0, 1.5);
    let median_rec = if recov_events > 0 {
        (recov_ticks_sum / (recov_events as f64)).clamp(1.0, 630.0)
    } else {
        630.0
    };

    FarmScenarioMetrics {
        scenario_id: spec.id,
        disturbance_idx: spec.disturbance as usize,
        rain_idx: spec.rain as usize,
        amendment_idx: spec.amendment as usize,
        storage_idx: spec.storage_idx,
        rule_idx: spec.rule as usize,
        policy_id: spec.policy_id,
        applied_nutrient_unit: applied_n_tot,
        crop_offtake_unit: tot_offtake_n,
        leached_nutrient_unit: tot_leached_n,
        cycle3_leached_unit: cycle3_leached_n,
        final_soil_nutrient_unit: final_soil_n,
        source_final_soil_n,
        soil_organic_carbon_unit: final_soc,
        amendment_transferred_unit: tot_shipped_amend,
        monoculture_area_unit: mono_area_ticks / (TICKS_PER_CYCLE as i64),
        peak_leachate_exposure_unit: peak_leach_exp * 100.0,
        protected_leachate_exposure: (sum_prot_leach / denom) * 100.0,
        neighbor_leachate_exposure: (sum_neigh_leach / denom) * 100.0,
        nutrient_use_efficiency_ratio: nue.clamp(0.0, 5.0),
        rotation_complementarity_ratio: rot_comp,
        compost_yard_throughput_unit: tot_compost_thru,
        median_recovery_tick: median_rec,
        mean_pair_flux: pair_res.mean_pair_flux,
        observed_pairs: pair_res.observed_pairs,
        missing_pairs: pair_res.missing_pairs,
        self_pairs: pair_res.self_pairs,
        soil_ledger_residual,
        amend_ledger_residual,
        soc_ledger_residual,
        eco_final_soil_n: scratch.eco_soil_n_sum,
    }
}
