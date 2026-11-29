//! Factorial grid (15,360 scenarios), parallel execution, and fast CSV writer.

use std::fmt::Write;
use std::fs;
use std::path::Path;

use crate::config::{AMBIENT_PATTERNS, CAP_DISRUPTS, CATCH_PATTERNS, COLD_PACKAGES, DEMAND_PATTERNS, DISPATCH_POLICIES, N_DISTRICTS};
use crate::io::RunContext;
use crate::network::TelukNetwork;
use crate::rng::{fnv1a_bytes, parallel_map, FNV_OFFSET};
use crate::sim::{run_cold_chain_sim, RoutingCache, SimParams10h};

#[derive(Clone, Copy)]
pub struct FactorialJob10h {
    pub sc_num: usize,
    pub ci: usize,
    pub ai: usize,
    pub ki: usize,
    pub di: usize,
    pub pi: usize,
    pub wi: usize,
}

#[derive(Clone)]
pub struct ScenarioRecord10h {
    pub sc_num: usize,
    pub ci: usize,
    pub ai: usize,
    pub ki: usize,
    pub di: usize,
    pub pi: usize,
    pub wi: usize,
    pub fill_rate_pct: f64,
    pub spoil_pct: f64,
    pub spoiled_kg: f64,
    pub mean_exposure_ch: f64,
    pub mean_arrival_quality: f64,
    pub mean_travel_hr: f64,
    pub ending_stock_kg: f64,
    pub hub_util_pct: f64,
    pub fleet_util_pct: f64,
    pub disparity_pct: f64,
    pub jain_district: f64,
    pub cost_units: f64,
    pub mass_balance_err_kg: f64,
    pub district_fill_pct: [f64; N_DISTRICTS],
}

pub const SCENARIO_HEADERS: [&str; 20] = [
    "scenario_id",
    "catch_id",
    "ambient_id",
    "pkg_id",
    "demand_id",
    "dispatch_id",
    "cap_id",
    "fill_rate_pct",
    "spoil_pct",
    "spoiled_kg",
    "mean_exposure_ch",
    "mean_arrival_q",
    "mean_travel_hr",
    "ending_stock_kg",
    "hub_util_pct",
    "fleet_util_pct",
    "disparity_pct",
    "jain_district",
    "cost_units",
    "mass_bal_err_kg",
];

pub fn build_factorial_jobs(small: bool) -> Vec<FactorialJob10h> {
    let c_ids: Vec<usize> = if small { vec![0, 2, 5, 7] } else { (0..8).collect() };
    let a_ids: Vec<usize> = if small { vec![0, 3] } else { (0..4).collect() };
    let k_ids: Vec<usize> = (0..5).collect();
    let d_ids: Vec<usize> = if small { vec![0, 3] } else { (0..4).collect() };
    let p_ids: Vec<usize> = (0..3).collect();
    let w_ids: Vec<usize> = if small { vec![0, 7] } else { (0..8).collect() };

    let mut jobs = Vec::with_capacity(c_ids.len() * a_ids.len() * k_ids.len() * d_ids.len() * p_ids.len() * w_ids.len());
    let mut sc = 1usize;
    for &ci in &c_ids {
        for &ai in &a_ids {
            for &ki in &k_ids {
                for &di in &d_ids {
                    for &pi in &p_ids {
                        for &wi in &w_ids {
                            jobs.push(FactorialJob10h {
                                sc_num: sc,
                                ci,
                                ai,
                                ki,
                                di,
                                pi,
                                wi,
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

pub fn run_factorial(net: &TelukNetwork, jobs: &[FactorialJob10h], workers: usize) -> Vec<ScenarioRecord10h> {
    let rcache_open = RoutingCache::build(net, None);
    let rcache_cut10 = RoutingCache::build(net, Some(10));

    parallel_map(jobs, workers, |j| {
        let rc = if CAP_DISRUPTS[j.wi].blocked_edge.is_some() {
            &rcache_cut10
        } else {
            &rcache_open
        };
        let res = run_cold_chain_sim(net, rc, SimParams10h::default_for(j.ci, j.ai, j.ki, j.di, j.pi, j.wi));
        ScenarioRecord10h {
            sc_num: j.sc_num,
            ci: j.ci,
            ai: j.ai,
            ki: j.ki,
            di: j.di,
            pi: j.pi,
            wi: j.wi,
            fill_rate_pct: res.fill_rate_pct,
            spoil_pct: res.spoil_pct,
            spoiled_kg: res.spoiled_kg,
            mean_exposure_ch: res.mean_exposure_ch,
            mean_arrival_quality: res.mean_arrival_quality,
            mean_travel_hr: res.mean_travel_hr,
            ending_stock_kg: res.ending_stock_kg,
            hub_util_pct: res.hub_util_pct,
            fleet_util_pct: res.fleet_util_pct,
            disparity_pct: res.disparity_pct,
            jain_district: res.jain_district,
            cost_units: res.cost_units,
            mass_balance_err_kg: res.mass_balance_err_kg,
            district_fill_pct: res.district_fill_pct,
        }
    })
}

pub fn write_scenario_batch(ctx: &mut RunContext, recs: &[ScenarioRecord10h]) {
    let sample = ctx.out_path("out/scenarios/sc_00001.csv");
    if let Some(parent) = Path::new(&sample).parent() {
        fs::create_dir_all(parent).expect("mkdir scenarios");
    }
    let hdr = format!("{}\n", SCENARIO_HEADERS.join(","));
    let small = ctx.small;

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
            handles.push(s.spawn(move || {
                let mut local = Vec::with_capacity(slice.len());
                let mut buf = String::with_capacity(hdr_ref.len() + 256);
                let mut disk = String::with_capacity(64);
                for r in slice {
                    let rel = format!("out/scenarios/sc_{:05}.csv", r.sc_num);
                    disk.clear();
                    if small {
                        let _ = write!(disk, "out_small/{}", &rel[4..]);
                    } else {
                        disk.push_str(&rel);
                    }
                    buf.clear();
                    buf.push_str(hdr_ref);
                    let _ = writeln!(
                        buf,
                        "sc_{:05},{},{},{},{},{},{},{:.4},{:.4},{:.2},{:.4},{:.4},{:.4},{:.2},{:.4},{:.4},{:.4},{:.6},{:.1},{:.2e}",
                        r.sc_num,
                        CATCH_PATTERNS[r.ci].code,
                        AMBIENT_PATTERNS[r.ai].code,
                        COLD_PACKAGES[r.ki].code,
                        DEMAND_PATTERNS[r.di].code,
                        DISPATCH_POLICIES[r.pi].code,
                        CAP_DISRUPTS[r.wi].code,
                        r.fill_rate_pct,
                        r.spoil_pct,
                        r.spoiled_kg,
                        r.mean_exposure_ch,
                        r.mean_arrival_quality,
                        r.mean_travel_hr,
                        r.ending_stock_kg,
                        r.hub_util_pct,
                        r.fleet_util_pct,
                        r.disparity_pct,
                        r.jain_district,
                        r.cost_units,
                        r.mass_balance_err_kg
                    );
                    fs::write(&disk, buf.as_bytes()).expect("write scenario csv");
                    local.push(Meta {
                        rel,
                        bytes: buf.len(),
                        hash: fnv1a_bytes(buf.as_bytes(), FNV_OFFSET),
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
        let hex = format!("{:016x}", m.hash);
        ctx.record_file(m.rel, "csv", "scenario_csv", m.bytes, 1, SCENARIO_HEADERS.len(), hex, true);
    }
}
