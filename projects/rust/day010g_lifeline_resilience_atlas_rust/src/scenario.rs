//! Factorial grid (15,360 scenarios), scenario runner, and fast CSV writer.

use std::fmt::Write;
use std::fs;
use std::path::Path;

use crate::city::CityLifeline;
use crate::config::{CREW_POLICIES, DEP_CONFIGS, N_DISTRICTS, QUAKES, RESPONSE_CAPS, RETROFITS, SOILS};
use crate::hazard::{sample_damage, DamageState};
use crate::io::RunContext;
use crate::recovery::simulate_recovery;
use crate::rng::{derive_seed, fnv1a_bytes, parallel_map, FNV_OFFSET};

#[derive(Clone, Copy)]
pub struct FactorialJob {
    pub sc_num: usize,
    pub qi: usize,
    pub gi: usize,
    pub ri: usize,
    pub di: usize,
    pub ci: usize,
    pub pi: usize,
}

#[derive(Clone)]
pub struct ScenarioRecord {
    pub sc_num: usize,
    pub qi: usize,
    pub gi: usize,
    pub ri: usize,
    pub di: usize,
    pub ci: usize,
    pub pi: usize,
    pub road_fail_pct: f64,
    pub power_fail_pct: f64,
    pub water_fail_pct: f64,
    pub fac_fail_pct: f64,
    pub init_fac_active: usize,
    pub init_road_access_pct: f64,
    pub init_power_avail_pct: f64,
    pub init_water_avail_pct: f64,
    pub t50_hr: f64,
    pub t90_hr: f64,
    pub t100_hr: f64,
    pub weighted_loss_hr: f64,
    pub disparity_hr: f64,
    pub jain_district: f64,
    pub cost_units: f64,
    pub mono_viol: usize,
    pub district_loss_hr: [f64; N_DISTRICTS],
}

pub const SCENARIO_HEADERS: [&str; 22] = [
    "scenario_id",
    "quake_id",
    "soil_id",
    "retrofit_id",
    "dep_id",
    "crew_id",
    "resp_id",
    "road_fail_pct",
    "power_fail_pct",
    "water_fail_pct",
    "fac_fail_pct",
    "init_fac_active",
    "init_road_access_pct",
    "init_power_avail_pct",
    "init_water_avail_pct",
    "t50_hr",
    "t90_hr",
    "t100_hr",
    "weighted_loss_hr",
    "disparity_hr",
    "jain_district",
    "cost_units",
];

pub fn build_factorial_jobs(small: bool) -> Vec<FactorialJob> {
    let q_ids: Vec<usize> = if small { vec![0, 2, 5, 7] } else { (0..8).collect() };
    let g_ids: Vec<usize> = if small { vec![0, 2] } else { (0..4).collect() };
    let r_ids: Vec<usize> = (0..5).collect();
    let d_ids: Vec<usize> = if small { vec![0, 2] } else { (0..4).collect() };
    let c_ids: Vec<usize> = (0..3).collect();
    let p_ids: Vec<usize> = if small { vec![0, 4] } else { (0..8).collect() };

    let mut jobs = Vec::with_capacity(q_ids.len() * g_ids.len() * r_ids.len() * d_ids.len() * c_ids.len() * p_ids.len());
    let mut sc = 1usize;
    for &qi in &q_ids {
        for &gi in &g_ids {
            for &ri in &r_ids {
                for &di in &d_ids {
                    for &ci in &c_ids {
                        for &pi in &p_ids {
                            jobs.push(FactorialJob {
                                sc_num: sc,
                                qi,
                                gi,
                                ri,
                                di,
                                ci,
                                pi,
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

pub fn run_factorial(city: &CityLifeline, jobs: &[FactorialJob], workers: usize) -> Vec<ScenarioRecord> {
    // Precompute deterministic CRN damage states per (qi, gi, ri) so R0..R4 share the same component U(0,1) draws per (qi, gi)
    let mut dmg_grid: Vec<DamageState> = Vec::with_capacity(8 * 4 * 5);
    for qi in 0..8 {
        for gi in 0..4 {
            let base_seed = derive_seed(41, (qi as u64) * 100 + (gi as u64));
            for ri in 0..5 {
                dmg_grid.push(sample_damage(city, &QUAKES[qi], &SOILS[gi], &RETROFITS[ri], base_seed));
            }
        }
    }

    parallel_map(jobs, workers, |j| {
        let dmg = &dmg_grid[(j.qi * 4 + j.gi) * 5 + j.ri];
        let rec = simulate_recovery(city, dmg, &DEP_CONFIGS[j.di], j.ci, &RESPONSE_CAPS[j.pi], false);
        ScenarioRecord {
            sc_num: j.sc_num,
            qi: j.qi,
            gi: j.gi,
            ri: j.ri,
            di: j.di,
            ci: j.ci,
            pi: j.pi,
            road_fail_pct: dmg.road_fail_pct,
            power_fail_pct: dmg.power_fail_pct,
            water_fail_pct: dmg.water_fail_pct,
            fac_fail_pct: dmg.fac_fail_pct,
            init_fac_active: rec.init_fac_active,
            init_road_access_pct: rec.init_road_access_pct,
            init_power_avail_pct: rec.init_power_avail_pct,
            init_water_avail_pct: rec.init_water_avail_pct,
            t50_hr: rec.t50_hr,
            t90_hr: rec.t90_hr,
            t100_hr: rec.t100_hr,
            weighted_loss_hr: rec.weighted_loss_hr,
            disparity_hr: rec.disparity_hr,
            jain_district: rec.jain_district,
            cost_units: RETROFITS[j.ri].cost_units,
            mono_viol: rec.monotonicity_viol,
            district_loss_hr: rec.district_loss_hr,
        }
    })
}

pub fn write_scenario_batch(ctx: &mut RunContext, recs: &[ScenarioRecord]) {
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
                        "sc_{:05},{},{},{},{},{},{},{:.4},{:.4},{:.4},{:.4},{},{:.4},{:.4},{:.4},{:.2},{:.2},{:.2},{:.4},{:.4},{:.6},{:.1}",
                        r.sc_num,
                        QUAKES[r.qi].code,
                        SOILS[r.gi].code,
                        RETROFITS[r.ri].code,
                        DEP_CONFIGS[r.di].code,
                        CREW_POLICIES[r.ci].code,
                        RESPONSE_CAPS[r.pi].code,
                        r.road_fail_pct,
                        r.power_fail_pct,
                        r.water_fail_pct,
                        r.fac_fail_pct,
                        r.init_fac_active,
                        r.init_road_access_pct,
                        r.init_power_avail_pct,
                        r.init_water_avail_pct,
                        r.t50_hr,
                        r.t90_hr,
                        r.t100_hr,
                        r.weighted_loss_hr,
                        r.disparity_hr,
                        r.jain_district,
                        r.cost_units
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
            all_metas.extend(h.join().expect("scenario writer panicked"));
        }
    });

    for m in all_metas {
        let hex = format!("{:016x}", m.hash);
        ctx.record_file(m.rel, "csv", "scenario_csv", m.bytes, 1, SCENARIO_HEADERS.len(), hex, true);
    }
}
