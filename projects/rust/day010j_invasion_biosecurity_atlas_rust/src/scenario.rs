//! Factorial grid (16,384 scenarios), deterministic parallel runner, and CSV batch writer.

use crate::config::{
    CONNECTIVITIES, ECO_CORAL, ECO_FOREST, ECO_MANGROVE, ECO_SEAGRASS, ENV_REGIMES, INTRO_PATTERNS,
    N_ECOS, RESPONSE_TIMES, STRATEGIES, SURVEILLANCES,
};
use crate::io::RunContext;
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::rng::{fnv1a_bytes, parallel_map, FNV_OFFSET};
use crate::stats::fmt_fp4;
use std::fmt::Write;
use std::fs;

#[derive(Clone, Copy)]
pub struct FactorialJob10j {
    pub sc_num: usize,
    pub pi: usize,
    pub vi: usize,
    pub ci: usize,
    pub ui: usize,
    pub li: usize,
    pub bi: usize,
}

#[derive(Clone)]
pub struct ScenarioRecord10j {
    pub sc_num: usize,
    pub pi: usize,
    pub vi: usize,
    pub ci: usize,
    pub ui: usize,
    pub li: usize,
    pub bi: usize,
    pub est_prob_fp: i64,
    pub det_step_fp: i64,
    pub ecos_affected: i64,
    pub spread_rate_fp: i64,
    pub native_impact_fp: i64,
    pub nontarget_impact_fp: i64,
    pub reinv_count: i64,
    pub action_cost_fp: i64,
    pub mean_recov_fp: i64,
    pub mangrove_spread: i64,
    pub seagrass_cover: i64,
    pub coral_est: i64,
    pub forest_area: i64,
    pub eco_native_final: [i64; N_ECOS],
    pub eco_inv_peak: [i64; N_ECOS],
}

pub const SCENARIO_HEADERS: [&str; 20] = [
    "scenario_id",
    "intro_id",
    "env_id",
    "conn_id",
    "surv_id",
    "resp_id",
    "strat_id",
    "est_prob",
    "mean_detect_step",
    "ecos_affected",
    "spread_rate",
    "native_impact",
    "nontarget_impact",
    "reinvasion_count",
    "action_cost",
    "mean_recovery_steps",
    "mangrove_invasion_spread",
    "seagrass_surviving_cover",
    "coral_invader_est",
    "forest_invaded_area",
];

pub fn build_factorial_jobs(small: bool) -> Vec<FactorialJob10j> {
    let p_ids: Vec<usize> = if small {
        vec![0, 2, 5, 7]
    } else {
        (0..8).collect()
    };
    let v_ids: Vec<usize> = if small { vec![0, 2] } else { (0..4).collect() };
    let c_ids: Vec<usize> = if small { vec![0, 3] } else { (0..4).collect() };
    let u_ids: Vec<usize> = if small { vec![0, 3] } else { (0..4).collect() };
    let l_ids: Vec<usize> = if small { vec![0, 3] } else { (0..4).collect() };
    let b_ids: Vec<usize> = (0..8).collect();

    let mut jobs = Vec::with_capacity(
        p_ids.len() * v_ids.len() * c_ids.len() * u_ids.len() * l_ids.len() * b_ids.len(),
    );
    let mut sc = 1usize;
    for &pi in &p_ids {
        for &vi in &v_ids {
            for &ci in &c_ids {
                for &ui in &u_ids {
                    for &li in &l_ids {
                        for &bi in &b_ids {
                            jobs.push(FactorialJob10j {
                                sc_num: sc,
                                pi,
                                vi,
                                ci,
                                ui,
                                li,
                                bi,
                            });
                            sc += 1;
                        }
                    }
                }
            }
        }
    }
    jobs
}

pub fn run_factorial(jobs: &[FactorialJob10j], workers: usize) -> Vec<ScenarioRecord10j> {
    parallel_map(jobs, workers, |j| {
        let res = run_biosecurity_sim(SimParams10j::default_for(
            j.pi, j.vi, j.ci, j.ui, j.li, j.bi,
        ));
        ScenarioRecord10j {
            sc_num: j.sc_num,
            pi: j.pi,
            vi: j.vi,
            ci: j.ci,
            ui: j.ui,
            li: j.li,
            bi: j.bi,
            est_prob_fp: res.establishment_prob_fp,
            det_step_fp: res.mean_detection_step_fp,
            ecos_affected: res.ecos_affected,
            spread_rate_fp: res.spread_rate_fp,
            native_impact_fp: res.native_impact_fp,
            nontarget_impact_fp: res.nontarget_impact_fp,
            reinv_count: res.reinvasion_count,
            action_cost_fp: res.action_cost_fp,
            mean_recov_fp: res.mean_recovery_fp,
            mangrove_spread: res.eco[ECO_MANGROVE].primary_metric_fp,
            seagrass_cover: res.eco[ECO_SEAGRASS].primary_metric_fp,
            coral_est: res.eco[ECO_CORAL].primary_metric_fp,
            forest_area: res.eco[ECO_FOREST].primary_metric_fp,
            eco_native_final: [
                res.eco[0].native_final_fp,
                res.eco[1].native_final_fp,
                res.eco[2].native_final_fp,
                res.eco[3].native_final_fp,
            ],
            eco_inv_peak: [
                res.eco[0].invader_peak_fp,
                res.eco[1].invader_peak_fp,
                res.eco[2].invader_peak_fp,
                res.eco[3].invader_peak_fp,
            ],
        }
    })
}

pub fn write_scenario_batch(ctx: &mut RunContext, recs: &[ScenarioRecord10j]) {
    let sc_dir = ctx.out_path("scenarios");
    let _ = fs::create_dir_all(&sc_dir);
    let hdr = format!("{}\n", SCENARIO_HEADERS.join(","));

    struct Meta {
        rel: String,
        bytes: usize,
        hash: u64,
    }
    let w = ctx.workers.max(1).min(recs.len().max(1));
    let mut all_metas: Vec<Meta> = Vec::with_capacity(recs.len());

    std::thread::scope(|s| {
        let mut handles = Vec::with_capacity(w);
        for tid in 0..w {
            let start = tid * recs.len() / w;
            let end = (tid + 1) * recs.len() / w;
            let slice = &recs[start..end];
            let hdr_ref = &hdr;
            let dir_ref = &ctx.out_dir;
            handles.push(s.spawn(move || {
                let mut local = Vec::with_capacity(slice.len());
                let mut sb = String::with_capacity(512);
                for r in slice {
                    sb.clear();
                    sb.push_str(hdr_ref);
                    let _ = writeln!(
                        sb,
                        "SC_{:05},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
                        r.sc_num,
                        INTRO_PATTERNS[r.pi].code,
                        ENV_REGIMES[r.vi].code,
                        CONNECTIVITIES[r.ci].code,
                        SURVEILLANCES[r.ui].code,
                        RESPONSE_TIMES[r.li].code,
                        STRATEGIES[r.bi].code,
                        fmt_fp4(r.est_prob_fp),
                        fmt_fp4(r.det_step_fp),
                        r.ecos_affected,
                        fmt_fp4(r.spread_rate_fp),
                        fmt_fp4(r.native_impact_fp),
                        fmt_fp4(r.nontarget_impact_fp),
                        r.reinv_count,
                        fmt_fp4(r.action_cost_fp),
                        fmt_fp4(r.mean_recov_fp),
                        fmt_fp4(r.mangrove_spread),
                        fmt_fp4(r.seagrass_cover),
                        fmt_fp4(r.coral_est),
                        fmt_fp4(r.forest_area),
                    );
                    let rel = format!("scenarios/sc_{:05}.csv", r.sc_num);
                    let full = dir_ref.join(&rel);
                    fs::write(&full, sb.as_bytes()).expect("write scenario csv");
                    let h = fnv1a_bytes(sb.as_bytes(), FNV_OFFSET);
                    local.push(Meta {
                        rel,
                        bytes: sb.len(),
                        hash: h,
                    });
                }
                local
            }));
        }
        for h in handles {
            all_metas.extend(h.join().expect("writer panicked"));
        }
    });

    for m in all_metas {
        ctx.record_file("S44", &m.rel, m.bytes, m.hash, true, "scenario_csv");
    }

    let mut master = String::with_capacity(recs.len() * 180 + 256);
    master.push_str(&hdr);
    for r in recs {
        let _ = writeln!(
            master,
            "SC_{:05},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
            r.sc_num,
            INTRO_PATTERNS[r.pi].code,
            ENV_REGIMES[r.vi].code,
            CONNECTIVITIES[r.ci].code,
            SURVEILLANCES[r.ui].code,
            RESPONSE_TIMES[r.li].code,
            STRATEGIES[r.bi].code,
            fmt_fp4(r.est_prob_fp),
            fmt_fp4(r.det_step_fp),
            r.ecos_affected,
            fmt_fp4(r.spread_rate_fp),
            fmt_fp4(r.native_impact_fp),
            fmt_fp4(r.nontarget_impact_fp),
            r.reinv_count,
            fmt_fp4(r.action_cost_fp),
            fmt_fp4(r.mean_recov_fp),
            fmt_fp4(r.mangrove_spread),
            fmt_fp4(r.seagrass_cover),
            fmt_fp4(r.coral_est),
            fmt_fp4(r.forest_area),
        );
    }
    ctx.write_raw_file(
        "S48",
        "large_s48_all_16384.csv",
        &master,
        true,
        "large_master_csv",
    );
}
