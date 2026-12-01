//! Factorial grid (101,250 scenarios), deterministic std::thread::scope workers,
//! worker parity hashing (1/2/4/8), CRN 9-policy sentinel study, and decay sensitivity.

use crate::pairs::{evaluate_scenario_pairs, PairsTable, ScenarioResult, BITMAP_WORDS};
use crate::registry::{
    NUM_CAP, NUM_CONTRACT, NUM_COST, NUM_DISRUPTION, NUM_POLICY, NUM_REGIME, NUM_SENTINELS,
    POLICIES, SENTINEL_REPS, SMALL_SCENARIOS, TOTAL_SCENARIOS,
};
use crate::rng::{fnv1a_bytes, mul_no_fma, FNV_OFFSET_64};

#[derive(Clone, Copy, Debug)]
pub struct ScenarioJob {
    pub sc_id: u32,
    pub dis_id: usize,
    pub reg_id: usize,
    pub cost_id: usize,
    pub cap_id: usize,
    pub cont_id: usize,
    pub pol_id: usize,
}

#[derive(Clone, Debug)]
pub struct PolicyCRNStat {
    pub policy_code: &'static str,
    pub mean_productive: f64,
    pub ci95_half_width: f64,
    pub diff_vs_ctrl: f64,
    pub t_stat: f64,
    pub significant_ge_3se: bool,
}

#[derive(Clone, Debug)]
pub struct CRNStudyResult {
    pub num_sentinels: usize,
    pub reps: usize,
    pub policies: Vec<PolicyCRNStat>,
}

#[derive(Clone, Debug)]
pub struct DecaySensitivityResult {
    pub n_pairs: usize,
    pub mean_low_decay: f64,
    pub mean_high_decay: f64,
    pub mean_shift: f64,
    pub t_stat: f64,
    pub significant_ge_3se: bool,
}

pub fn build_factorial_jobs(small_mode: bool) -> Vec<ScenarioJob> {
    if small_mode {
        let mut jobs = Vec::with_capacity(SMALL_SCENARIOS);
        let mut idx = 0u32;
        for dis in 0..2 {
            for reg in 0..2 {
                for cost in 0..2 {
                    for cap in 0..2 {
                        for pol in 0..8 {
                            if jobs.len() >= SMALL_SCENARIOS {
                                break;
                            }
                            jobs.push(ScenarioJob {
                                sc_id: idx,
                                dis_id: dis * 4,
                                reg_id: reg * 3,
                                cost_id: cost * 2,
                                cap_id: cap * 2,
                                cont_id: (idx as usize) % NUM_CONTRACT,
                                pol_id: pol,
                            });
                            idx += 1;
                        }
                    }
                }
            }
        }
        return jobs;
    }

    let mut jobs = Vec::with_capacity(TOTAL_SCENARIOS);
    let mut sc_id = 0u32;
    for dis in 0..NUM_DISRUPTION {
        for reg in 0..NUM_REGIME {
            for cost in 0..NUM_COST {
                for cap in 0..NUM_CAP {
                    for cont in 0..NUM_CONTRACT {
                        for pol in 0..NUM_POLICY {
                            jobs.push(ScenarioJob {
                                sc_id,
                                dis_id: dis,
                                reg_id: reg,
                                cost_id: cost,
                                cap_id: cap,
                                cont_id: cont,
                                pol_id: pol,
                            });
                            sc_id += 1;
                        }
                    }
                }
            }
        }
    }
    jobs
}

#[inline]
fn hash_scenario_result(r: &ScenarioResult, mut h: u64) -> u64 {
    let vals = [
        r.sc_id as u64,
        r.observed_pairs as u64,
        r.missing_pairs as u64,
        r.hours_offered as u64,
        r.hours_placed as u64,
        r.hours_reskilled as u64,
        r.hours_rejected as u64,
        r.hours_decayed as u64,
        r.hours_queued as u64,
        r.productive_ratio.to_bits(),
        r.equity_gini.to_bits(),
    ];
    for v in vals {
        h = fnv1a_bytes(&v.to_le_bytes(), h);
    }
    h
}

pub fn run_factorial_workers(
    t: &PairsTable,
    jobs: &[ScenarioJob],
    workers: usize,
) -> (Vec<ScenarioResult>, u64) {
    let n = jobs.len();
    let w = workers.max(1).min(n.max(1));
    let mut results: Vec<Option<ScenarioResult>> = vec![None; n];

    if w == 1 {
        let mut bmp = [0u64; BITMAP_WORDS];
        for (i, j) in jobs.iter().enumerate() {
            results[i] = Some(evaluate_scenario_pairs(
                t, &mut bmp, j.sc_id, j.dis_id, j.reg_id, j.cost_id, j.cap_id, j.cont_id, j.pol_id,
            ));
        }
    } else {
        let chunk_size = n.div_ceil(w);
        std::thread::scope(|scope| {
            let mut rest = results.as_mut_slice();
            let mut offset = 0usize;
            while !rest.is_empty() {
                let take = chunk_size.min(rest.len());
                let (head, tail) = rest.split_at_mut(take);
                let job_slice = &jobs[offset..offset + take];
                rest = tail;
                offset += take;
                scope.spawn(move || {
                    let mut bmp = [0u64; BITMAP_WORDS];
                    for (slot, j) in head.iter_mut().zip(job_slice.iter()) {
                        *slot = Some(evaluate_scenario_pairs(
                            t, &mut bmp, j.sc_id, j.dis_id, j.reg_id, j.cost_id, j.cap_id,
                            j.cont_id, j.pol_id,
                        ));
                    }
                });
            }
        });
    }

    let unwrapped: Vec<ScenarioResult> = results.into_iter().map(|x| x.unwrap()).collect();
    let mut h = FNV_OFFSET_64;
    for r in &unwrapped {
        h = hash_scenario_result(r, h);
    }
    (unwrapped, h)
}

pub fn hash_worker_run(t: &PairsTable, workers: usize, small_mode: bool) -> u64 {
    let jobs = build_factorial_jobs(small_mode);
    let (_, h) = run_factorial_workers(t, &jobs, workers);
    h
}

pub fn run_crn_sentinel_study(t: &PairsTable, workers: usize) -> CRNStudyResult {
    let total = NUM_SENTINELS * SENTINEL_REPS * NUM_POLICY;
    let mut jobs = Vec::with_capacity(total);
    for s in 0..NUM_SENTINELS {
        let dis_id = s % NUM_DISRUPTION;
        let reg_id = (s * 3) % NUM_REGIME;
        let cost_id = (s * 2) % NUM_COST;
        let cap_id = s % NUM_CAP;
        let cont_id = (s * 3) % NUM_CONTRACT;
        for rep in 0..SENTINEL_REPS {
            let base_sc = 200_000u32 + (s * SENTINEL_REPS + rep) as u32;
            for p in 0..NUM_POLICY {
                jobs.push(ScenarioJob {
                    sc_id: base_sc * 10 + p as u32,
                    dis_id,
                    reg_id,
                    cost_id,
                    cap_id,
                    cont_id,
                    pol_id: p,
                });
            }
        }
    }

    let (res, _) = run_factorial_workers(t, &jobs, workers);
    let n_pair = NUM_SENTINELS * SENTINEL_REPS;
    let mut policies = Vec::with_capacity(NUM_POLICY);

    for p in 0..NUM_POLICY {
        let mut mean = 0.0f64;
        let mut diff_mean = 0.0f64;
        let mut vals = Vec::with_capacity(n_pair);
        let mut diffs = Vec::with_capacity(n_pair);
        for k in 0..n_pair {
            let v = res[k * NUM_POLICY + p].productive_ratio;
            let ctrl = res[k * NUM_POLICY].productive_ratio;
            let d = v - ctrl;
            vals.push(v);
            diffs.push(d);
            mean += v;
            diff_mean += d;
        }
        mean /= n_pair as f64;
        diff_mean /= n_pair as f64;

        let mut var_v = 0.0f64;
        let mut var_d = 0.0f64;
        for k in 0..n_pair {
            let dv = vals[k] - mean;
            let dd = diffs[k] - diff_mean;
            var_v += mul_no_fma(dv, dv);
            var_d += mul_no_fma(dd, dd);
        }
        var_v /= (n_pair - 1) as f64;
        var_d /= (n_pair - 1) as f64;
        let se_v = (var_v / (n_pair as f64)).sqrt();
        let se_d = (var_d / (n_pair as f64)).sqrt();
        let ci95_half_width = mul_no_fma(1.96, se_v);
        let t_stat = if p == 0 || se_d <= 1e-15 {
            0.0
        } else {
            diff_mean / se_d
        };
        let significant_ge_3se = p > 0 && t_stat.abs() >= 3.0;
        policies.push(PolicyCRNStat {
            policy_code: POLICIES[p].code,
            mean_productive: mean,
            ci95_half_width,
            diff_vs_ctrl: diff_mean,
            t_stat,
            significant_ge_3se,
        });
    }

    CRNStudyResult {
        num_sentinels: NUM_SENTINELS,
        reps: SENTINEL_REPS,
        policies,
    }
}

pub fn run_decay_sensitivity_study(t: &PairsTable, workers: usize) -> DecaySensitivityResult {
    let n_pair = NUM_SENTINELS * SENTINEL_REPS;
    let mut jobs = Vec::with_capacity(n_pair * 2);
    for s in 0..NUM_SENTINELS {
        let dis_id = s % NUM_DISRUPTION;
        let cost_id = (s * 2) % NUM_COST;
        let cap_id = s % NUM_CAP;
        let cont_id = (s * 3) % NUM_CONTRACT;
        for rep in 0..SENTINEL_REPS {
            let base_sc = 400_000u32 + (s * SENTINEL_REPS + rep) as u32;
            jobs.push(ScenarioJob {
                sc_id: base_sc * 2,
                dis_id,
                reg_id: 2, // REG_2_DeepMastery (low decay)
                cost_id,
                cap_id,
                cont_id,
                pol_id: 0,
            });
            jobs.push(ScenarioJob {
                sc_id: base_sc * 2 + 1,
                dis_id,
                reg_id: 1, // REG_1_RapidObsolescence (high decay)
                cost_id,
                cap_id,
                cont_id,
                pol_id: 0,
            });
        }
    }

    let (res, _) = run_factorial_workers(t, &jobs, workers);
    let mut sum_low = 0.0f64;
    let mut sum_high = 0.0f64;
    let mut diffs = Vec::with_capacity(n_pair);
    for k in 0..n_pair {
        let va = res[2 * k].productive_ratio;
        let vb = res[2 * k + 1].productive_ratio;
        sum_low += va;
        sum_high += vb;
        diffs.push(vb - va);
    }
    let mean_low_decay = sum_low / (n_pair as f64);
    let mean_high_decay = sum_high / (n_pair as f64);
    let mean_shift = mean_high_decay - mean_low_decay;

    let mut var_d = 0.0f64;
    for &d in &diffs {
        let dd = d - mean_shift;
        var_d += mul_no_fma(dd, dd);
    }
    var_d /= (n_pair - 1) as f64;
    let se_d = (var_d / (n_pair as f64)).sqrt();
    let t_stat = if se_d > 1e-15 { mean_shift / se_d } else { 0.0 };

    DecaySensitivityResult {
        n_pairs: n_pair,
        mean_low_decay,
        mean_high_decay,
        mean_shift,
        t_stat,
        significant_ge_3se: t_stat.abs() >= 3.0,
    }
}
