//! 128-step invasion biosecurity simulation across 4 connected ecosystems and 192 entity-cohorts.

use crate::config::{
    CONNECTIVITIES, ECOSYSTEMS, ECO_CORAL, ECO_FOREST, ECO_MANGROVE, ECO_SEAGRASS, ENV_REGIMES,
    INTRO_PATTERNS, N_ECOS, N_ENTITIES, N_STEPS, RESPONSE_TIMES, ROLES, ROLE_GRAZER,
    ROLE_HABITAT_BUILDER, ROLE_POLLINATOR, ROLE_PREDATOR, ROLE_PREY, ROLE_PRODUCER,
    ROLE_SEED_DISPERSER, STRATEGIES, SURVEILLANCES,
};
use crate::entities_registry::{entities_10j, EntityStatus};
use crate::stats::{abs64, clamp64, fp_div, fp_mul, jain_equity_fp, max64, min64, FP_SCALE};

#[derive(Clone, Copy)]
pub struct SimParams10j {
    pub intro_idx: usize,
    pub env_idx: usize,
    pub conn_idx: usize,
    pub surv_idx: usize,
    pub resp_idx: usize,
    pub strat_idx: usize,
    pub intro_mult_fp: i64,
    pub spread_mult_fp: i64,
    pub detect_shift_fp: i64,
    pub record_trace: bool,
}

impl SimParams10j {
    pub fn default_for(pi: usize, vi: usize, ci: usize, ui: usize, li: usize, bi: usize) -> Self {
        Self {
            intro_idx: pi,
            env_idx: vi,
            conn_idx: ci,
            surv_idx: ui,
            resp_idx: li,
            strat_idx: bi,
            intro_mult_fp: FP_SCALE,
            spread_mult_fp: FP_SCALE,
            detect_shift_fp: 0,
            record_trace: false,
        }
    }
}

pub struct Trace10j {
    pub total_native_fp: Vec<i64>,
    pub total_invader_fp: Vec<i64>,
    pub eco_native_fp: [Vec<i64>; N_ECOS],
    pub eco_invader_fp: [Vec<i64>; N_ECOS],
}

#[derive(Clone, Copy, Default)]
pub struct EcoMetrics10j {
    pub native_final_fp: i64,
    pub invader_final_fp: i64,
    pub invader_peak_fp: i64,
    pub detected_step: i64,
    pub recovery_steps: i64,
    pub primary_metric_fp: i64,
    pub second_metric_fp: i64,
    pub third_metric_fp: i64,
}

pub struct SimResult10j {
    pub establishment_prob_fp: i64,
    pub mean_detection_step_fp: i64,
    pub ecos_affected: i64,
    pub spread_rate_fp: i64,
    pub native_impact_fp: i64,
    pub nontarget_impact_fp: i64,
    pub reinvasion_count: i64,
    pub action_cost_fp: i64,
    pub mean_recovery_fp: i64,
    pub total_native_fp: i64,
    pub total_invader_fp: i64,
    pub eco_equity_jain_fp: i64,
    pub negative_states: usize,
    pub eco: [EcoMetrics10j; N_ECOS],
    pub trace: Option<Trace10j>,
}

pub fn run_biosecurity_sim(p: SimParams10j) -> SimResult10j {
    let ents = entities_10j();
    let intro = &INTRO_PATTERNS[p.intro_idx];
    let env = &ENV_REGIMES[p.env_idx];
    let conn = &CONNECTIVITIES[p.conn_idx];
    let surv = &SURVEILLANCES[p.surv_idx];
    let resp = &RESPONSE_TIMES[p.resp_idx];
    let strat = &STRATEGIES[p.strat_idx];

    let mut bio = [0i64; N_ENTITIES];
    let mut cur_eco = [0usize; N_ENTITIES];
    let mut init_native_eco = [0i64; N_ECOS];
    let mut init_hab_eco = [0i64; N_ECOS];
    let mut init_recruit_eco = [0i64; N_ECOS];
    let mut init_nursery_eco = [0i64; N_ECOS];

    for (id, ent) in ents.iter().enumerate() {
        bio[id] = ent.init_biomass_fp;
        cur_eco[id] = ent.home_eco;
        if ent.status == EntityStatus::Native {
            init_native_eco[ent.home_eco] += ent.init_biomass_fp;
            if ent.role_id == ROLE_HABITAT_BUILDER || ent.role_id == ROLE_PRODUCER {
                init_hab_eco[ent.home_eco] += ent.init_biomass_fp;
            }
            if ent.role_id == ROLE_PRODUCER
                || ent.role_id == ROLE_POLLINATOR
                || ent.role_id == ROLE_SEED_DISPERSER
            {
                init_recruit_eco[ent.home_eco] += ent.init_biomass_fp;
            }
            if ent.role_id == ROLE_PREY || ent.role_id == ROLE_PRODUCER {
                init_nursery_eco[ent.home_eco] += ent.init_biomass_fp;
            }
        }
    }

    let mut trace = if p.record_trace {
        Some(Trace10j {
            total_native_fp: Vec::with_capacity(N_STEPS),
            total_invader_fp: Vec::with_capacity(N_STEPS),
            eco_native_fp: std::array::from_fn(|_| Vec::with_capacity(N_STEPS)),
            eco_invader_fp: std::array::from_fn(|_| Vec::with_capacity(N_STEPS)),
        })
    } else {
        None
    };

    let mut det_acc = [0i64; N_ECOS];
    let mut detected_step = [-1i64; N_ECOS];
    let mut established = [false; N_ECOS];
    let mut inv_peak = [0i64; N_ECOS];
    let mut inv_spread_in = [0i64; N_ECOS];
    let mut recov_step = [N_STEPS as i64; N_ECOS];
    let mut recovered = [false; N_ECOS];

    let mut nontarget_impact_fp: i64 = 0;
    let mut reinvasion_count: i64 = 0;
    let mut action_cost_fp: i64 = strat.budget_cost_fp;

    let eff_surv = clamp64(
        surv.coverage_fp + strat.surv_boost_fp + p.detect_shift_fp,
        0,
        FP_SCALE,
    );
    let eff_corr = fp_mul(conn.spread_rate_fp, FP_SCALE - strat.corridor_clamp_fp);
    let eff_rem = clamp64(strat.removal_eff_fp + fp_mul(eff_surv, 1500), 0, 8500);

    for step in 0..N_STEPS {
        // 1. Entry & reinvasion
        let is_entry = intro.propagule_fp > 0 && step == intro.entry_step;
        let is_reinv = intro.reinvasion_rate_fp > 0
            && step > intro.entry_step
            && (step - intro.entry_step) % 24 == 0;
        if is_entry || is_reinv {
            for (id, ent) in ents.iter().enumerate() {
                if ent.status != EntityStatus::Introduced {
                    continue;
                }
                let e = ent.home_eco;
                if intro.target_eco != -1 && intro.target_eco as usize != e {
                    continue;
                }
                let raw_prop = if is_entry {
                    fp_mul(intro.propagule_fp, p.intro_mult_fp)
                } else {
                    fp_mul(intro.reinvasion_rate_fp * 10, p.intro_mult_fp)
                };
                let block = clamp64(strat.pathway_block_fp + strat.quarantine_fp / 3, 0, 9200);
                let resist = clamp64(
                    (ECOSYSTEMS[e].biotic_resist_fp + strat.habitat_resist_fp) / 2,
                    0,
                    8000,
                );
                let net_prop = fp_mul(fp_mul(raw_prop, FP_SCALE - block), FP_SCALE - resist);
                if net_prop > 0 {
                    bio[id] += net_prop;
                    if is_reinv && detected_step[e] >= 0 {
                        reinvasion_count += 1;
                    }
                }
            }
        }

        // 2. Aggregate ecosystem native & invader biomass
        let mut eco_nat = [0i64; N_ECOS];
        let mut eco_inv = [0i64; N_ECOS];
        for (id, ent) in ents.iter().enumerate() {
            let e = cur_eco[id];
            if ent.status == EntityStatus::Native {
                eco_nat[e] += bio[id];
            } else {
                eco_inv[e] += bio[id];
            }
        }

        for e in 0..N_ECOS {
            if eco_inv[e] >= 2000 {
                established[e] = true;
            }
            if eco_inv[e] > inv_peak[e] {
                inv_peak[e] = eco_inv[e];
            }
            if eco_inv[e] > 0 && detected_step[e] < 0 && eff_surv > 0 {
                let gain = fp_mul(eff_surv, max64(200, eco_inv[e] / 12));
                det_acc[e] += gain;
                if det_acc[e] >= FP_SCALE {
                    detected_step[e] = step as i64;
                }
            }
        }

        // 3. Entity dynamics: native growth/competition/stress & invader growth/control
        for (id, ent) in ents.iter().enumerate() {
            let e = cur_eco[id];
            let r = ent.role_id;
            if ent.status == EntityStatus::Native {
                let eff_cap = ECOSYSTEMS[e].base_cap_fp
                    + fp_mul(ECOSYSTEMS[e].base_cap_fp, strat.habitat_resist_fp / 5);
                let headroom = max64(0, eff_cap - eco_nat[e]);
                let growth = fp_mul(bio[id], ROLES[r].growth_fp / 4);
                let gain = min64(growth, headroom / 40);
                let mort = fp_mul(bio[id], ROLES[r].mort_fp / 4 + env.native_stress_fp / 10);
                // Invasive pressure proportional to local invader density and entity vulnerability
                let inv_ratio = clamp64(
                    fp_div(eco_inv[e], max64(1, init_native_eco[e])),
                    0,
                    FP_SCALE,
                );
                let inv_loss = fp_mul(fp_mul(bio[id], inv_ratio), ent.vulnerability_fp / 25);
                let mut nb = bio[id] + gain - mort - inv_loss;
                // Non-target collateral impact when active control runs
                if detected_step[e] >= 0
                    && (step as i64) >= detected_step[e] + (resp.lag_steps as i64)
                    && eco_inv[e] > 200
                {
                    let coll = fp_mul(bio[id], fp_mul(strat.nontarget_risk_fp, eff_rem) / 100);
                    if coll > 0 {
                        let actual_coll = min64(coll, max64(0, nb - 500));
                        nb -= actual_coll;
                        nontarget_impact_fp += actual_coll;
                    }
                }
                bio[id] = max64(500, nb);
            } else if bio[id] > 0 {
                // Invader cohort growth
                let inv_cap = ECOSYSTEMS[e].base_cap_fp / 3;
                let headroom = max64(0, inv_cap - eco_inv[e]);
                let g_rate = fp_mul(fp_mul(1600, env.invasibility_mul_fp), p.spread_mult_fp);
                let resist = clamp64(
                    (ECOSYSTEMS[e].biotic_resist_fp + strat.habitat_resist_fp) / 3,
                    0,
                    5000,
                );
                let net_g = fp_mul(fp_mul(bio[id], g_rate), FP_SCALE - resist);
                let gain = min64(net_g, headroom / 12);
                let mut nb = bio[id] + gain;

                // Biosecurity removal after detection + response lag
                if detected_step[e] >= 0
                    && (step as i64) >= detected_step[e] + (resp.lag_steps as i64)
                {
                    let rem = fp_mul(nb, eff_rem / 6);
                    nb -= rem;
                    action_cost_fp += rem / 20;
                } else if strat.quarantine_fp > 0 {
                    let q_rem = fp_mul(nb, strat.quarantine_fp / 30);
                    nb -= q_rem;
                    action_cost_fp += q_rem / 25;
                }
                // Natural mortality
                nb -= fp_mul(nb, 120);
                bio[id] = max64(0, nb);
            }
        }

        // 4. Cross-ecosystem spread (hitchhiking) & native migration
        if eff_corr > 0 && step % 8 == 0 {
            for e in 0..N_ECOS {
                if eco_inv[e] > 4000 {
                    let next_e = (e + 1) % N_ECOS;
                    let flux = fp_mul(eco_inv[e], eff_corr / 12);
                    if flux > 0 {
                        // Transfer flux to first introduced entity of next_e
                        let target_id = 128 + next_e * 16 + 12;
                        let src_id = 128 + e * 16 + 12;
                        let actual = min64(flux, bio[src_id] / 4);
                        if actual > 0 {
                            bio[src_id] -= actual;
                            bio[target_id] += actual;
                            inv_spread_in[next_e] += actual;
                        }
                    }
                }
            }
            for (id, ent) in ents.iter().enumerate() {
                if ent.status == EntityStatus::Native && ROLES[ent.role_id].can_migrate {
                    cur_eco[id] = if (step / 8) % 2 == 0 {
                        (ent.home_eco + 1) % N_ECOS
                    } else {
                        ent.home_eco
                    };
                }
            }
        }

        // 5. Recovery & trace
        let mut step_nat = 0i64;
        let mut step_inv = 0i64;
        let mut s_eco_nat = [0i64; N_ECOS];
        let mut s_eco_inv = [0i64; N_ECOS];
        for (id, ent) in ents.iter().enumerate() {
            let e = cur_eco[id];
            if ent.status == EntityStatus::Native {
                step_nat += bio[id];
                s_eco_nat[e] += bio[id];
            } else {
                step_inv += bio[id];
                s_eco_inv[e] += bio[id];
            }
        }
        for e in 0..N_ECOS {
            if established[e] && !recovered[e] && step > intro.entry_step + 4 {
                if s_eco_inv[e] < 1500 && s_eco_nat[e] >= fp_mul(init_native_eco[e], 9200) {
                    recov_step[e] = (step - intro.entry_step) as i64;
                    recovered[e] = true;
                }
            }
        }
        if let Some(tr) = &mut trace {
            tr.total_native_fp.push(step_nat);
            tr.total_invader_fp.push(step_inv);
            for e in 0..N_ECOS {
                tr.eco_native_fp[e].push(s_eco_nat[e]);
                tr.eco_invader_fp[e].push(s_eco_inv[e]);
            }
        }
    }

    let mut res = SimResult10j {
        establishment_prob_fp: 0,
        mean_detection_step_fp: 0,
        ecos_affected: 0,
        spread_rate_fp: 0,
        native_impact_fp: 0,
        nontarget_impact_fp,
        reinvasion_count,
        action_cost_fp,
        mean_recovery_fp: 0,
        total_native_fp: 0,
        total_invader_fp: 0,
        eco_equity_jain_fp: 0,
        negative_states: 0,
        eco: [EcoMetrics10j::default(); N_ECOS],
        trace,
    };

    let mut final_nat = [0i64; N_ECOS];
    let mut final_inv = [0i64; N_ECOS];
    let mut final_hab = [0i64; N_ECOS];
    let mut final_recruit = [0i64; N_ECOS];
    let mut final_nursery = [0i64; N_ECOS];
    let mut final_ctrl = [0i64; N_ECOS];

    for (id, ent) in ents.iter().enumerate() {
        if bio[id] < 0 {
            res.negative_states += 1;
        }
        let e = cur_eco[id];
        if ent.status == EntityStatus::Native {
            final_nat[e] += bio[id];
            res.total_native_fp += bio[id];
            if ent.role_id == ROLE_HABITAT_BUILDER || ent.role_id == ROLE_PRODUCER {
                final_hab[e] += bio[id];
            }
            if ent.role_id == ROLE_PRODUCER
                || ent.role_id == ROLE_POLLINATOR
                || ent.role_id == ROLE_SEED_DISPERSER
            {
                final_recruit[e] += bio[id];
            }
            if ent.role_id == ROLE_PREY || ent.role_id == ROLE_PRODUCER {
                final_nursery[e] += bio[id];
            }
            if ent.role_id == ROLE_GRAZER || ent.role_id == ROLE_PREDATOR {
                final_ctrl[e] += bio[id];
            }
        } else {
            final_inv[e] += bio[id];
            res.total_invader_fp += bio[id];
        }
    }

    let mut est_cnt = 0i64;
    let mut det_sum = 0i64;
    let mut det_cnt = 0i64;
    let mut rec_sum = 0i64;
    let mut total_init_nat = 0i64;
    let mut eco_norm = [0i64; N_ECOS];

    for e in 0..N_ECOS {
        total_init_nat += init_native_eco[e];
        if established[e] {
            est_cnt += 1;
        }
        if detected_step[e] >= 0 {
            det_sum += detected_step[e] * FP_SCALE;
            det_cnt += 1;
        }
        let rec = if intro.propagule_fp == 0 {
            0
        } else {
            recov_step[e]
        };
        rec_sum += rec;
        eco_norm[e] = fp_div(final_nat[e], max64(1, init_native_eco[e]));

        let mut em = EcoMetrics10j {
            native_final_fp: final_nat[e],
            invader_final_fp: final_inv[e],
            invader_peak_fp: inv_peak[e],
            detected_step: detected_step[e],
            recovery_steps: rec,
            primary_metric_fp: 0,
            second_metric_fp: 0,
            third_metric_fp: 0,
        };
        match e {
            ECO_MANGROVE => {
                em.primary_metric_fp = clamp64(
                    fp_div(inv_peak[e], ECOSYSTEMS[e].base_cap_fp / 10),
                    0,
                    FP_SCALE,
                );
                em.second_metric_fp = fp_div(final_recruit[e], max64(1, init_recruit_eco[e]));
                em.third_metric_fp = max64(0, init_nursery_eco[e] - final_nursery[e]);
            }
            ECO_SEAGRASS => {
                em.primary_metric_fp = fp_div(final_hab[e], max64(1, init_hab_eco[e]));
                em.second_metric_fp = fp_div(inv_peak[e], (N_STEPS as i64) * 10);
                em.third_metric_fp = fp_div(final_inv[e], max64(1, final_nat[e]));
            }
            ECO_CORAL => {
                em.primary_metric_fp = if established[e] { FP_SCALE } else { 0 };
                em.second_metric_fp = max64(
                    0,
                    FP_SCALE - fp_div(final_hab[e], max64(1, init_hab_eco[e])),
                );
                em.third_metric_fp = fp_div(final_ctrl[e], max64(1, final_inv[e] + 10000));
            }
            ECO_FOREST => {
                em.primary_metric_fp = clamp64(
                    fp_div(
                        final_inv[e] + inv_peak[e] / 2,
                        ECOSYSTEMS[e].base_cap_fp / 8,
                    ),
                    0,
                    FP_SCALE,
                );
                em.second_metric_fp = max64(
                    0,
                    FP_SCALE - fp_div(final_recruit[e], max64(1, init_recruit_eco[e])),
                );
                em.third_metric_fp = inv_spread_in[e];
            }
            _ => {}
        }
        res.eco[e] = em;
    }

    res.ecos_affected = est_cnt;
    res.establishment_prob_fp = est_cnt * FP_SCALE / (N_ECOS as i64);
    res.mean_detection_step_fp = if det_cnt > 0 {
        det_sum / det_cnt
    } else {
        (N_STEPS as i64) * FP_SCALE
    };
    res.spread_rate_fp =
        (inv_spread_in.iter().sum::<i64>() + res.total_invader_fp / 4) / (N_STEPS as i64);
    res.native_impact_fp = abs64(total_init_nat - res.total_native_fp);
    res.mean_recovery_fp = rec_sum * FP_SCALE / (N_ECOS as i64);
    res.eco_equity_jain_fp = jain_equity_fp(&eco_norm);
    res
}
