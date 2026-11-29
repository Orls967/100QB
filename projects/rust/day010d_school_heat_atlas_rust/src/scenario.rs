use crate::io::{Cell, FileEntry, RunContext};
use crate::model::{
    simulate, BuildingType, HvacPolicy, OccupancyPattern, PowerProfile, RetrofitPkg, SimConfig,
    BUILDING_TYPES, HVAC_POLICIES, N_BUILDINGS, N_ZONES, OCCUPANCY_PATTERNS, POWER_PROFILES,
    RETROFITS,
};
use crate::rng::{derive_seed, parallel_map, SplitMix64};
use crate::stats;
use crate::weather::{WeatherProfile, N_STEPS, STEPS_PER_DAY};
use std::fs;
use std::path::Path;

#[derive(Clone, Debug)]
pub struct FactorialJob {
    pub sc_num: usize,
    pub wi: usize,
    pub bi: usize,
    pub ri: usize,
    pub hi: usize,
    pub oi: usize,
    pub pi: usize,
}

#[derive(Clone, Debug)]
pub struct ScenarioRecord {
    pub sc_num: usize,
    pub wi: usize,
    pub bi: usize,
    pub ri: usize,
    pub hi: usize,
    pub oi: usize,
    pub pi: usize,
    pub max_temp_c: f64,
    pub occ_weighted_mean_c: f64,
    pub zone_hours_over: f64,
    pub degree_hours_over: f64,
    pub occ_degree_hours_over: f64,
    pub hvac_thermal_kwh: f64,
    pub elec_kwh: f64,
    pub outage_hours: f64,
    pub occ_affected_ph: f64,
    pub peak_zone_idx: usize,
    pub jain_dh: f64,
    pub gini_dh: f64,
    pub max_rel_res: f64,
    pub max_outage_elec_w: f64,
    pub max_power_overage_w: f64,
    pub couple_cancel_err_kj: f64,
    pub building_dh_over: [f64; N_BUILDINGS],
    pub zone_dh_over: [f64; N_ZONES],
    pub zone_max_c: [f64; N_ZONES],
}

pub const SCENARIO_HEADERS: &[&str] = &[
    "scenario_id", "weather_id", "building_id", "retrofit_id", "hvac_id", "occ_id", "power_id",
    "max_temp_c", "occ_weighted_mean_c", "zone_hours_over", "degree_hours_over",
    "occ_degree_hours_over", "hvac_thermal_kwh", "elec_kwh", "outage_hours",
    "occ_affected_person_hours", "peak_zone", "jain_dh", "max_rel_residual",
];

pub fn build_factorial_jobs(small: bool) -> Vec<FactorialJob> {
    let w_ids: Vec<usize> = if small { vec![0, 2, 4, 7] } else { (0..8).collect() };
    let b_ids: Vec<usize> = if small { vec![0, 1] } else { (0..4).collect() };
    let r_ids: Vec<usize> = (0..4).collect();
    let h_ids: Vec<usize> = (0..5).collect();
    let o_ids: Vec<usize> = if small { vec![0, 1] } else { (0..4).collect() };
    let p_ids: Vec<usize> = (0..4).collect();

    let mut jobs = Vec::with_capacity(w_ids.len() * b_ids.len() * r_ids.len() * h_ids.len() * o_ids.len() * p_ids.len());
    let mut sc_num = 1usize;
    for &wi in &w_ids {
        for &bi in &b_ids {
            for &ri in &r_ids {
                for &hi in &h_ids {
                    for &oi in &o_ids {
                        for &pi in &p_ids {
                            jobs.push(FactorialJob { sc_num, wi, bi, ri, hi, oi, pi });
                            sc_num += 1;
                        }
                    }
                }
            }
        }
    }
    jobs
}

pub fn run_factorial(
    jobs: &[FactorialJob],
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    workers: usize,
) -> Vec<ScenarioRecord> {
    parallel_map(jobs, workers, |job| {
        let mut cfg = SimConfig::default();
        cfg.building_idx = job.bi;
        cfg.retrofit_idx = job.ri;
        cfg.hvac_idx = job.hi;
        cfg.occ_idx = job.oi;
        cfg.power_idx = job.pi;
        let res = simulate(&weathers[job.wi], &cfg, coupling);
        ScenarioRecord {
            sc_num: job.sc_num,
            wi: job.wi,
            bi: job.bi,
            ri: job.ri,
            hi: job.hi,
            oi: job.oi,
            pi: job.pi,
            max_temp_c: res.max_temp_c,
            occ_weighted_mean_c: res.occ_weighted_mean_c,
            zone_hours_over: res.zone_hours_over,
            degree_hours_over: res.degree_hours_over,
            occ_degree_hours_over: res.occ_degree_hours_over,
            hvac_thermal_kwh: res.hvac_thermal_kwh,
            elec_kwh: res.elec_kwh,
            outage_hours: res.outage_hours,
            occ_affected_ph: res.occ_affected_person_hours,
            peak_zone_idx: res.peak_zone_idx,
            jain_dh: res.jain_dh_equity,
            gini_dh: res.gini_dh,
            max_rel_res: res.max_rel_residual,
            max_outage_elec_w: res.max_outage_elec_w,
            max_power_overage_w: res.max_power_overage_w,
            couple_cancel_err_kj: res.couple_cancel_err_kj,
            building_dh_over: res.building_dh_over,
            zone_dh_over: res.zone_dh_over,
            zone_max_c: res.zone_max_c,
        }
    })
}

pub fn write_scenario_batch(
    ctx: &mut RunContext,
    records: &[ScenarioRecord],
    weathers: &[WeatherProfile],
) {
    let sample_path = ctx.out_path("out/scenarios/sc_00001.csv");
    ctx.ensure_dir(&sample_path);
    let hdr = format!("{}\n", SCENARIO_HEADERS.join(","));
    let small = ctx.small;

    let metas: Vec<(String, usize, u64)> = parallel_map(records, ctx.workers, |r| {
        use std::fmt::Write;
        let rel = format!("out/scenarios/sc_{:05}.csv", r.sc_num);
        let disk = if small {
            let trimmed = rel.strip_prefix("out/").unwrap_or(&rel);
            Path::new("out_small").join(trimmed)
        } else {
            Path::new(&rel).to_path_buf()
        };
        let mut content = String::with_capacity(hdr.len() + 192);
        content.push_str(&hdr);
        let _ = writeln!(
            content,
            "sc_{:05},{},{},{},{},{},{},{:.6},{:.6},{:.6},{:.6},{:.6},{:.6},{:.6},{:.6},{:.6},Z{:02},{:.6},{:.6e}",
            r.sc_num,
            weathers[r.wi].code,
            BUILDING_TYPES[r.bi].code,
            RETROFITS[r.ri].code,
            HVAC_POLICIES[r.hi].code,
            OCCUPANCY_PATTERNS[r.oi].code,
            POWER_PROFILES[r.pi].code,
            r.max_temp_c,
            r.occ_weighted_mean_c,
            r.zone_hours_over,
            r.degree_hours_over,
            r.occ_degree_hours_over,
            r.hvac_thermal_kwh,
            r.elec_kwh,
            r.outage_hours,
            r.occ_affected_ph,
            r.peak_zone_idx,
            r.jain_dh,
            r.max_rel_res,
        );
        fs::write(&disk, content.as_bytes()).expect("write scenario csv failed");
        let h = stats::fnv1a_bytes(content.as_bytes(), stats::FNV_OFFSET);
        (rel, content.len(), h)
    });

    for (rel, bytes, h) in metas {
        let hex = format!("{:016x}", h);
        ctx.files.push(FileEntry {
            path: rel.clone(),
            kind: "csv".to_string(),
            family: "scenario_csv".to_string(),
            bytes,
            rows: 1,
            cols: SCENARIO_HEADERS.len(),
            fnv1a: hex.clone(),
        });
        ctx.det_hash = stats::fnv1a_bytes(rel.as_bytes(), ctx.det_hash);
        ctx.det_hash = stats::fnv1a_bytes(hex.as_bytes(), ctx.det_hash);
    }
}

#[derive(Clone, Debug)]
pub struct CrnShock {
    pub weather: WeatherProfile,
    pub c_mult: f64,
    pub sol_mult: f64,
    pub occ_mult: f64,
    pub hvac_cap_mult: f64,
}

pub fn sample_crn_shock(base_w: &WeatherProfile, ctx_id: usize, rep: usize) -> CrnShock {
    let seed = derive_seed(51, (ctx_id as u64) * 1000 + (rep as u64));
    let mut rng = SplitMix64::new(seed);
    let temp_shift = 1.15 * rng.rand_normal();
    let sol_mult = (0.12 * rng.rand_normal()).exp().clamp(0.70, 1.38);
    let occ_mult = (0.10 * rng.rand_normal()).exp().clamp(0.75, 1.32);
    let c_mult = (0.08 * rng.rand_normal()).exp().clamp(0.78, 1.25);
    let hvac_cap_mult = (0.08 * rng.rand_normal()).exp().clamp(0.75, 1.25);

    let mut t_out = Vec::with_capacity(N_STEPS);
    let mut i_sol = Vec::with_capacity(N_STEPS);
    let mut ar = 0.0_f64;
    for step in 0..N_STEPS {
        if step % 4 == 0 {
            ar = 0.72 * ar + 0.45 * rng.rand_normal();
        }
        t_out.push(base_w.t_out[step] + temp_shift + ar.clamp(-2.5, 2.5));
        i_sol.push(base_w.i_sol[step]);
    }
    let _ = STEPS_PER_DAY;
    CrnShock {
        weather: WeatherProfile {
            idx: base_w.idx,
            code: base_w.code,
            name: base_w.name,
            t_out,
            i_sol,
            wave_days: base_w.wave_days,
            night_hot: base_w.night_hot,
        },
        c_mult,
        sol_mult,
        occ_mult,
        hvac_cap_mult,
    }
}

pub fn aggregate_rows(gtype: &str, gval: &str, sub: &[&ScenarioRecord]) -> Vec<Cell> {
    let max_ts: Vec<f64> = sub.iter().map(|r| r.max_temp_c).collect();
    let occ_ms: Vec<f64> = sub.iter().map(|r| r.occ_weighted_mean_c).collect();
    let zhs: Vec<f64> = sub.iter().map(|r| r.zone_hours_over).collect();
    let dhs: Vec<f64> = sub.iter().map(|r| r.degree_hours_over).collect();
    let odhs: Vec<f64> = sub.iter().map(|r| r.occ_degree_hours_over).collect();
    let elecs: Vec<f64> = sub.iter().map(|r| r.elec_kwh).collect();
    let js: Vec<f64> = sub.iter().map(|r| r.jain_dh).collect();
    let (med_dh, iqr_dh) = stats::median_iqr(&dhs);
    vec![
        Cell::Str(gtype.to_string()),
        Cell::Str(gval.to_string()),
        Cell::Int(sub.len() as i64),
        Cell::Float(stats::mean(&max_ts)),
        Cell::Float(stats::mean(&occ_ms)),
        Cell::Float(stats::mean(&zhs)),
        Cell::Float(stats::mean(&dhs)),
        Cell::Float(med_dh),
        Cell::Float(iqr_dh),
        Cell::Float(stats::mean(&odhs)),
        Cell::Float(stats::mean(&elecs)),
        Cell::Float(stats::mean(&js)),
    ]
}

// Keep unused types referenced cleanly so zero warnings
#[allow(dead_code)]
fn _ref_types(_b: BuildingType, _r: RetrofitPkg, _h: HvacPolicy, _o: OccupancyPattern, _p: PowerProfile) {}
