use crate::stats;
use crate::weather::{WeatherProfile, DT_SEC, N_STEPS, STEPS_PER_DAY};

pub const N_ZONES: usize = 12;
pub const N_BUILDINGS: usize = 3;
pub const T_THRESH_C: f64 = 28.0; // Conceptual study analysis threshold (not a universal standard)
pub const T_INIT_DEFAULT_C: f64 = 24.0;
pub const Q_OCC_W_PER_PERSON: f64 = 100.0;
pub const CAMPUS_GRID_MAX_W: f64 = 72_000.0; // Total campus HVAC electrical capacity (W)

#[derive(Clone, Copy, Debug)]
pub struct ZoneSpec {
    pub id: usize,
    pub code: &'static str,
    pub building: usize, // 0, 1, 2
    pub c_kj_k: f64,     // Thermal capacitance (kJ/K)
    pub ua_w_k: f64,     // Envelope heat transfer coeff (W/K)
    pub a_sol_m2: f64,   // Effective solar aperture (m2)
    pub occ_peak: f64,   // Peak occupancy (persons)
    pub hvac_max_w: f64, // Max thermal cooling capacity (W)
    pub cop: f64,        // Coefficient of performance (thermal W / elec W)
    pub is_shelter: bool,
}

pub const ZONES: [ZoneSpec; N_ZONES] = [
    ZoneSpec { id: 0, code: "Z00", building: 0, c_kj_k: 24_000.0, ua_w_k: 240.0, a_sol_m2: 6.5, occ_peak: 45.0, hvac_max_w: 16_000.0, cop: 3.1, is_shelter: true },
    ZoneSpec { id: 1, code: "Z01", building: 0, c_kj_k: 16_000.0, ua_w_k: 310.0, a_sol_m2: 11.5, occ_peak: 36.0, hvac_max_w: 14_000.0, cop: 2.9, is_shelter: false },
    ZoneSpec { id: 2, code: "Z02", building: 0, c_kj_k: 14_500.0, ua_w_k: 340.0, a_sol_m2: 13.0, occ_peak: 32.0, hvac_max_w: 14_000.0, cop: 2.8, is_shelter: false },
    ZoneSpec { id: 3, code: "Z03", building: 0, c_kj_k: 13_000.0, ua_w_k: 370.0, a_sol_m2: 14.5, occ_peak: 28.0, hvac_max_w: 13_000.0, cop: 2.8, is_shelter: false },
    ZoneSpec { id: 4, code: "Z04", building: 1, c_kj_k: 26_000.0, ua_w_k: 220.0, a_sol_m2: 5.8, occ_peak: 55.0, hvac_max_w: 18_000.0, cop: 3.2, is_shelter: true },
    ZoneSpec { id: 5, code: "Z05", building: 1, c_kj_k: 18_000.0, ua_w_k: 295.0, a_sol_m2: 10.5, occ_peak: 40.0, hvac_max_w: 15_000.0, cop: 3.0, is_shelter: false },
    ZoneSpec { id: 6, code: "Z06", building: 1, c_kj_k: 15_500.0, ua_w_k: 325.0, a_sol_m2: 12.0, occ_peak: 35.0, hvac_max_w: 14_000.0, cop: 2.9, is_shelter: false },
    ZoneSpec { id: 7, code: "Z07", building: 1, c_kj_k: 14_000.0, ua_w_k: 360.0, a_sol_m2: 14.0, occ_peak: 30.0, hvac_max_w: 13_500.0, cop: 2.8, is_shelter: false },
    ZoneSpec { id: 8, code: "Z08", building: 2, c_kj_k: 25_000.0, ua_w_k: 230.0, a_sol_m2: 6.0, occ_peak: 50.0, hvac_max_w: 17_000.0, cop: 3.1, is_shelter: true },
    ZoneSpec { id: 9, code: "Z09", building: 2, c_kj_k: 17_000.0, ua_w_k: 305.0, a_sol_m2: 11.0, occ_peak: 38.0, hvac_max_w: 14_500.0, cop: 2.9, is_shelter: false },
    ZoneSpec { id: 10, code: "Z10", building: 2, c_kj_k: 14_500.0, ua_w_k: 350.0, a_sol_m2: 13.5, occ_peak: 32.0, hvac_max_w: 14_000.0, cop: 2.8, is_shelter: false },
    ZoneSpec { id: 11, code: "Z11", building: 2, c_kj_k: 12_500.0, ua_w_k: 390.0, a_sol_m2: 15.5, occ_peak: 26.0, hvac_max_w: 13_000.0, cop: 2.7, is_shelter: false },
];

pub fn build_coupling_matrix() -> [[f64; N_ZONES]; N_ZONES] {
    let mut g = [[0.0_f64; N_ZONES]; N_ZONES];
    // Intra-building corridor coupling (45 W/K adjacent, 22 W/K cross)
    for b in 0..N_BUILDINGS {
        let base = b * 4;
        for i in 0..4 {
            for j in (i + 1)..4 {
                let w = if j == i + 1 { 45.0 } else { 22.0 };
                g[base + i][base + j] = w;
                g[base + j][base + i] = w;
            }
        }
    }
    // Inter-building covered walkway links between shelter hubs
    g[0][4] = 12.0; g[4][0] = 12.0;
    g[4][8] = 12.0; g[8][4] = 12.0;
    g
}

#[derive(Clone, Copy, Debug)]
pub struct BuildingType {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub ua_mult: f64,
    pub mass_mult: f64,
    pub sol_mult: f64,
}

pub const BUILDING_TYPES: [BuildingType; 4] = [
    BuildingType { idx: 0, code: "B0", name: "LightweightLowMass", ua_mult: 1.25, mass_mult: 0.78, sol_mult: 1.10 },
    BuildingType { idx: 1, code: "B1", name: "StandardMasonry", ua_mult: 1.00, mass_mult: 1.00, sol_mult: 1.00 },
    BuildingType { idx: 2, code: "B2", name: "GlazedHighSolar", ua_mult: 1.15, mass_mult: 0.90, sol_mult: 1.38 },
    BuildingType { idx: 3, code: "B3", name: "HeavyHighMass", ua_mult: 0.85, mass_mult: 1.35, sol_mult: 0.88 },
];

#[derive(Clone, Copy, Debug)]
pub struct RetrofitPkg {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub synthetic_cost: f64,
    pub ua_mult: f64,
    pub sol_mult: f64,
    pub mass_mult: f64,
}

// R1..R3 share exact equal synthetic cost 100.0; R0 is NoRetrofit control (cost 0.0).
pub const RETROFITS: [RetrofitPkg; 4] = [
    RetrofitPkg { idx: 0, code: "R0", name: "NoRetrofit_Control", synthetic_cost: 0.0, ua_mult: 1.00, sol_mult: 1.00, mass_mult: 1.00 },
    RetrofitPkg { idx: 1, code: "R1", name: "EnvelopeInsulation_UA", synthetic_cost: 100.0, ua_mult: 0.62, sol_mult: 0.95, mass_mult: 1.02 },
    RetrofitPkg { idx: 2, code: "R2", name: "SolarShade_CoolRoof", synthetic_cost: 100.0, ua_mult: 0.94, sol_mult: 0.52, mass_mult: 1.00 },
    RetrofitPkg { idx: 3, code: "R3", name: "Balanced_Mass_Shade", synthetic_cost: 100.0, ua_mult: 0.78, sol_mult: 0.72, mass_mult: 1.24 },
];

#[derive(Clone, Copy, Debug)]
pub struct HvacPolicy {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
}

pub const HVAC_POLICIES: [HvacPolicy; 5] = [
    HvacPolicy { idx: 0, code: "H0", name: "HVAC_Off_Passive" },
    HvacPolicy { idx: 1, code: "H1", name: "FixedSchedule_Uniform" },
    HvacPolicy { idx: 2, code: "H2", name: "OccupancySetpoint" },
    HvacPolicy { idx: 3, code: "H3", name: "ExposurePriority" },
    HvacPolicy { idx: 4, code: "H4", name: "ShelterRelief_Hubs" },
];

#[derive(Clone, Copy, Debug)]
pub struct OccupancyPattern {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
}

pub const OCCUPANCY_PATTERNS: [OccupancyPattern; 4] = [
    OccupancyPattern { idx: 0, code: "O0", name: "StandardDay_07_15" },
    OccupancyPattern { idx: 1, code: "O1", name: "DoubleShift_07_19" },
    OccupancyPattern { idx: 2, code: "O2", name: "LowDensity_Split" },
    OccupancyPattern { idx: 3, code: "O3", name: "MiddayPeak_Exam" },
];

#[derive(Clone, Copy, Debug)]
pub struct PowerProfile {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
}

pub const POWER_PROFILES: [PowerProfile; 4] = [
    PowerProfile { idx: 0, code: "P0", name: "NormalGrid_100pct" },
    PowerProfile { idx: 1, code: "P1", name: "DayOutage_09_15" },
    PowerProfile { idx: 2, code: "P2", name: "NightOutage_20_05" },
    PowerProfile { idx: 3, code: "P3", name: "RollingCap_50pct_Blackout" },
];

#[inline]
pub fn occ_fraction(occ_idx: usize, step: usize) -> f64 {
    let day = step / STEPS_PER_DAY;
    let tod_hr = ((step % STEPS_PER_DAY) as f64) * 0.25;
    let weekend_factor = if day >= 5 { 0.25 } else { 1.0 };
    let base = match occ_idx {
        0 => {
            if tod_hr >= 7.0 && tod_hr < 15.0 { 0.85 } else { 0.05 }
        }
        1 => {
            if tod_hr >= 7.0 && tod_hr < 19.0 { 0.82 } else { 0.05 }
        }
        2 => {
            if tod_hr >= 7.0 && tod_hr < 15.5 { 0.55 } else { 0.04 }
        }
        3 => {
            if tod_hr >= 9.0 && tod_hr < 14.5 { 1.00 } else if tod_hr >= 7.0 && tod_hr < 16.0 { 0.45 } else { 0.03 }
        }
        _ => 0.0,
    };
    base * weekend_factor
}

#[inline]
pub fn grid_avail_w(power_idx: usize, step: usize, cap_scale: f64) -> f64 {
    let tod_hr = ((step % STEPS_PER_DAY) as f64) * 0.25;
    let frac = match power_idx {
        0 => 1.0,
        1 => if tod_hr >= 9.0 && tod_hr < 15.0 { 0.0 } else { 1.0 },
        2 => if tod_hr >= 20.0 || tod_hr < 5.0 { 0.0 } else { 1.0 },
        3 => {
            let block = (step / 8) % 3; // 2-hr cycle: 0=blackout, 1=50%, 2=65%
            if block == 0 && tod_hr >= 10.0 && tod_hr < 18.0 {
                0.0
            } else {
                0.50
            }
        }
        _ => 1.0,
    };
    CAMPUS_GRID_MAX_W * frac * cap_scale
}

#[derive(Clone, Debug)]
pub struct SimConfig {
    pub building_idx: usize,
    pub retrofit_idx: usize,
    pub hvac_idx: usize,
    pub occ_idx: usize,
    pub power_idx: usize,
    pub c_mult: f64,
    pub sol_mult: f64,
    pub occ_mult: f64,
    pub hvac_cap_mult: f64,
    pub power_cap_mult: f64,
    pub t_init_c: f64,
    pub night_vent_mult: f64,
    pub gains_enabled: bool,
    pub coupling_enabled: bool,
    pub record_trace: bool,
}

impl Default for SimConfig {
    fn default() -> Self {
        Self {
            building_idx: 1,
            retrofit_idx: 0,
            hvac_idx: 1,
            occ_idx: 0,
            power_idx: 0,
            c_mult: 1.0,
            sol_mult: 1.0,
            occ_mult: 1.0,
            hvac_cap_mult: 1.0,
            power_cap_mult: 1.0,
            t_init_c: T_INIT_DEFAULT_C,
            night_vent_mult: 1.0,
            gains_enabled: true,
            coupling_enabled: true,
            record_trace: false,
        }
    }
}

#[derive(Clone, Debug)]
pub struct TraceData {
    pub t_out: Vec<f64>,
    pub t_mean_occ: Vec<f64>,
    pub t_max_zone: Vec<f64>,
    pub t_shelter_mean: Vec<f64>,
    pub q_hvac_kw: Vec<f64>,
    pub p_elec_kw: Vec<f64>,
    pub avail_kw: Vec<f64>,
}

#[derive(Clone, Debug)]
pub struct SimResult {
    pub max_temp_c: f64,
    pub occ_weighted_mean_c: f64,
    pub zone_hours_over: f64,
    pub degree_hours_over: f64,
    pub occ_degree_hours_over: f64,
    pub hvac_thermal_kwh: f64,
    pub elec_kwh: f64,
    pub outage_hours: f64,
    pub max_outage_elec_w: f64,
    pub occ_affected_person_hours: f64,
    pub peak_zone_idx: usize,
    pub zone_dh_over: [f64; N_ZONES],
    pub zone_hours: [f64; N_ZONES],
    pub zone_max_c: [f64; N_ZONES],
    pub building_dh_over: [f64; N_BUILDINGS],
    pub jain_dh_equity: f64,
    pub gini_dh: f64,
    pub max_rel_residual: f64,
    pub couple_cancel_err_kj: f64,
    pub max_power_overage_w: f64,
    pub recovery_hours: f64,
    pub trace: Option<TraceData>,
}

pub fn simulate(
    weather: &WeatherProfile,
    cfg: &SimConfig,
    coupling: &[[f64; N_ZONES]; N_ZONES],
) -> SimResult {
    let bt = BUILDING_TYPES[cfg.building_idx];
    let ret = RETROFITS[cfg.retrofit_idx];
    let dt_hr = DT_SEC / 3600.0;

    let mut c_j = [0.0_f64; N_ZONES];
    let mut ua_eff = [0.0_f64; N_ZONES];
    let mut a_sol_eff = [0.0_f64; N_ZONES];
    let mut hvac_cap = [0.0_f64; N_ZONES];
    for i in 0..N_ZONES {
        c_j[i] = ZONES[i].c_kj_k * 1000.0 * bt.mass_mult * ret.mass_mult * cfg.c_mult;
        ua_eff[i] = ZONES[i].ua_w_k * bt.ua_mult * ret.ua_mult;
        a_sol_eff[i] = ZONES[i].a_sol_m2 * bt.sol_mult * ret.sol_mult * cfg.sol_mult;
        hvac_cap[i] = ZONES[i].hvac_max_w * cfg.hvac_cap_mult;
    }

    let mut t = [cfg.t_init_c; N_ZONES];
    let t_init_energy_j: f64 = (0..N_ZONES).map(|i| c_j[i] * t[i]).sum();

    let mut e_ext_j = 0.0_f64;
    let mut e_sol_j = 0.0_f64;
    let mut e_occ_j = 0.0_f64;
    let mut e_hvac_j = 0.0_f64;
    let mut e_elec_j = 0.0_f64;
    let mut couple_sum_abs_j = 0.0_f64;
    let mut max_outage_elec_w = 0.0_f64;
    let mut max_power_overage_w = 0.0_f64;
    let mut outage_steps = 0usize;

    let mut max_temp_c = cfg.t_init_c;
    let mut zone_max_c = [cfg.t_init_c; N_ZONES];
    let mut zone_hours = [0.0_f64; N_ZONES];
    let mut zone_dh_over = [0.0_f64; N_ZONES];
    let mut occ_weighted_temp_sum = 0.0_f64;
    let mut occ_total_sum = 0.0_f64;
    let mut occ_dh_over = 0.0_f64;
    let mut occ_affected_ph = 0.0_f64;
    let mut recovery_steps = 0usize;
    let mut was_above_post_outage = false;

    let mut trace = if cfg.record_trace {
        Some(TraceData {
            t_out: Vec::with_capacity(N_STEPS),
            t_mean_occ: Vec::with_capacity(N_STEPS),
            t_max_zone: Vec::with_capacity(N_STEPS),
            t_shelter_mean: Vec::with_capacity(N_STEPS),
            q_hvac_kw: Vec::with_capacity(N_STEPS),
            p_elec_kw: Vec::with_capacity(N_STEPS),
            avail_kw: Vec::with_capacity(N_STEPS),
        })
    } else {
        None
    };

    // Precompute sparse ascending-order coupling neighbors so summation order is identical to 0..N_ZONES
    let mut nbr_len = [0usize; N_ZONES];
    let mut nbr_idx = [[0usize; 5]; N_ZONES];
    let mut nbr_w = [[0.0_f64; 5]; N_ZONES];
    if cfg.coupling_enabled {
        for i in 0..N_ZONES {
            let mut k = 0usize;
            for j in 0..N_ZONES {
                if i != j && coupling[i][j] > 0.0 {
                    nbr_idx[i][k] = j;
                    nbr_w[i][k] = coupling[i][j];
                    k += 1;
                }
            }
            nbr_len[i] = k;
        }
    }

    for step in 0..N_STEPS {
        let t_out = weather.t_out[step];
        let i_sol = if cfg.gains_enabled { weather.i_sol[step] } else { 0.0 };
        let avail_w = grid_avail_w(cfg.power_idx, step, cfg.power_cap_mult);
        if avail_w <= 1e-9 {
            outage_steps += 1;
        }

        let tod_hr = ((step % STEPS_PER_DAY) as f64) * 0.25;
        let base_occ_f = if cfg.gains_enabled {
            occ_fraction(cfg.occ_idx, step) * cfg.occ_mult
        } else {
            0.0
        };

        // Compute zone occupancy; under H4_ShelterRelief during power cap/outage, consolidate 65% of non-shelter occupants into shelter hubs
        let mut n_occ = [0.0_f64; N_ZONES];
        let mut moved_by_building = [0.0_f64; N_BUILDINGS];
        let consolidate = cfg.hvac_idx == 4 && avail_w < CAMPUS_GRID_MAX_W * 0.99 && base_occ_f > 0.01;
        for i in 0..N_ZONES {
            let raw = ZONES[i].occ_peak * base_occ_f;
            if consolidate && !ZONES[i].is_shelter {
                let mv = 0.65 * raw;
                n_occ[i] = raw - mv;
                moved_by_building[ZONES[i].building] += mv;
            } else {
                n_occ[i] = raw;
            }
        }
        if consolidate {
            n_occ[0] += moved_by_building[0];
            n_occ[4] += moved_by_building[1];
            n_occ[8] += moved_by_building[2];
        }

        // Compute desired HVAC electrical demand per zone under policy H0..H4
        let mut req_elec = [0.0_f64; N_ZONES];
        let mut sum_req_elec = 0.0_f64;
        if cfg.hvac_idx != 0 && avail_w > 1e-9 {
            for i in 0..N_ZONES {
                let want_w = match cfg.hvac_idx {
                    1 => {
                        // Fixed school-hours cooling 07:00-16:00 toward 25.5 C
                        if tod_hr >= 7.0 && tod_hr < 16.0 && t[i] > 25.5 {
                            let excess = (t[i] - 25.5).min(4.0) / 4.0;
                            hvac_cap[i] * (0.45 + 0.55 * excess)
                        } else {
                            0.0
                        }
                    }
                    2 => {
                        // Occupancy setpoint 25.0 C
                        if n_occ[i] > 1.0 && t[i] > 25.0 {
                            let excess = (t[i] - 25.0).min(3.5) / 3.5;
                            hvac_cap[i] * (0.35 + 0.65 * excess)
                        } else {
                            0.0
                        }
                    }
                    3 => {
                        // Exposure priority: strong scaling on occupied zones above 25.5 C weighted by excess above threshold
                        if n_occ[i] > 1.0 && t[i] > 25.5 {
                            let weight = (1.0 + 0.6 * (t[i] - T_THRESH_C).max(0.0)).min(2.5);
                            (hvac_cap[i] * (0.40 + 0.40 * weight)).min(hvac_cap[i])
                        } else {
                            0.0
                        }
                    }
                    4 => {
                        // Shelter relief: shelter zones cooled toward 24.5 C; non-shelter zones only if surplus grid power
                        if ZONES[i].is_shelter && n_occ[i] > 1.0 && t[i] > 24.5 {
                            hvac_cap[i]
                        } else if !ZONES[i].is_shelter && avail_w >= CAMPUS_GRID_MAX_W * 0.95 && n_occ[i] > 1.0 && t[i] > 26.5 {
                            hvac_cap[i] * 0.75
                        } else {
                            0.0
                        }
                    }
                    _ => 0.0,
                };
                let ew = want_w.min(hvac_cap[i]) / ZONES[i].cop;
                req_elec[i] = ew;
                sum_req_elec += ew;
            }
        }

        // Enforce campus grid electrical cap (strictly 0 when avail_w == 0)
        let mut grant_elec = [0.0_f64; N_ZONES];
        if avail_w > 1e-9 && sum_req_elec > 1e-12 {
            if sum_req_elec <= avail_w {
                grant_elec = req_elec;
            } else if cfg.hvac_idx == 4 {
                // H4 strictly prioritizes shelter zones first
                let mut rem = avail_w;
                for i in 0..N_ZONES {
                    if ZONES[i].is_shelter {
                        let g = req_elec[i].min(rem);
                        grant_elec[i] = g;
                        rem -= g;
                    }
                }
                let non_req: f64 = (0..N_ZONES).filter(|&i| !ZONES[i].is_shelter).map(|i| req_elec[i]).sum();
                if rem > 1e-9 && non_req > 1e-12 {
                    let s = (rem / non_req).min(1.0);
                    for i in 0..N_ZONES {
                        if !ZONES[i].is_shelter {
                            grant_elec[i] = req_elec[i] * s;
                        }
                    }
                }
            } else {
                let s = avail_w / sum_req_elec;
                for i in 0..N_ZONES {
                    grant_elec[i] = req_elec[i] * s;
                }
            }
        }

        let mut step_elec = 0.0_f64;
        let mut step_hvac_w = 0.0_f64;
        let mut step_couple_sum_w = 0.0_f64;
        let mut next_t = [0.0_f64; N_ZONES];
        let mut step_max_t = f64::NEG_INFINITY;
        let mut step_occ_sum = 0.0_f64;
        let mut step_occ_t = 0.0_f64;

        for i in 0..N_ZONES {
            let ua_step = if cfg.night_vent_mult != 1.0 && (tod_hr >= 19.0 || tod_hr < 6.0) && t[i] > t_out + 0.5 {
                ua_eff[i] * cfg.night_vent_mult
            } else {
                ua_eff[i]
            };
            let q_ext = ua_step * (t_out - t[i]);
            let mut q_coup = 0.0_f64;
            if cfg.coupling_enabled {
                let ti = t[i];
                let len = nbr_len[i];
                for k in 0..len {
                    let j = nbr_idx[i][k];
                    q_coup += nbr_w[i][k] * (t[j] - ti);
                }
            }
            let q_sol = a_sol_eff[i] * i_sol;
            let q_occ = Q_OCC_W_PER_PERSON * n_occ[i];
            let p_el = grant_elec[i];
            let q_hvac = (p_el * ZONES[i].cop).min(hvac_cap[i]);

            step_elec += p_el;
            step_hvac_w += q_hvac;
            step_couple_sum_w += q_coup;

            let d_temp = ((q_ext + q_coup + q_sol + q_occ - q_hvac) * DT_SEC) / c_j[i];
            next_t[i] = t[i] + d_temp;

            e_ext_j += q_ext * DT_SEC;
            e_sol_j += q_sol * DT_SEC;
            e_occ_j += q_occ * DT_SEC;
            e_hvac_j += q_hvac * DT_SEC;
            e_elec_j += p_el * DT_SEC;
        }

        couple_sum_abs_j += (step_couple_sum_w * DT_SEC).abs();
        if avail_w <= 1e-9 && step_elec > max_outage_elec_w {
            max_outage_elec_w = step_elec;
        }
        if step_elec > avail_w {
            let ov = step_elec - avail_w;
            if ov > max_power_overage_w {
                max_power_overage_w = ov;
            }
        }

        t = next_t;
        for i in 0..N_ZONES {
            if t[i] > max_temp_c { max_temp_c = t[i]; }
            if t[i] > zone_max_c[i] { zone_max_c[i] = t[i]; }
            if t[i] > step_max_t { step_max_t = t[i]; }
            if t[i] > T_THRESH_C {
                let ex = t[i] - T_THRESH_C;
                zone_hours[i] += dt_hr;
                zone_dh_over[i] += ex * dt_hr;
                occ_dh_over += n_occ[i] * ex * dt_hr;
                occ_affected_ph += n_occ[i] * dt_hr;
            }
            occ_weighted_temp_sum += n_occ[i] * t[i];
            occ_total_sum += n_occ[i];
            step_occ_sum += n_occ[i];
            step_occ_t += n_occ[i] * t[i];
        }

        if avail_w <= 1e-9 {
            was_above_post_outage = true;
        } else if was_above_post_outage && step_max_t > T_THRESH_C {
            recovery_steps += 1;
        } else if was_above_post_outage && step_max_t <= T_THRESH_C {
            was_above_post_outage = false;
        }

        if let Some(tr) = trace.as_mut() {
            tr.t_out.push(t_out);
            let tm_occ = if step_occ_sum > 1e-9 { step_occ_t / step_occ_sum } else { stats::mean(&t) };
            tr.t_mean_occ.push(tm_occ);
            tr.t_max_zone.push(step_max_t);
            tr.t_shelter_mean.push((t[0] + t[4] + t[8]) / 3.0);
            tr.q_hvac_kw.push(step_hvac_w / 1000.0);
            tr.p_elec_kw.push(step_elec / 1000.0);
            tr.avail_kw.push(avail_w / 1000.0);
        }
    }

    let t_final_energy_j: f64 = (0..N_ZONES).map(|i| c_j[i] * t[i]).sum();
    let delta_u_j = t_final_energy_j - t_init_energy_j;
    let net_flux_j = e_ext_j + e_sol_j + e_occ_j - e_hvac_j;
    let denom = (e_ext_j.abs() + e_sol_j.abs() + e_occ_j.abs() + e_hvac_j.abs() + t_init_energy_j.abs()).max(1.0);
    let max_rel_residual = (delta_u_j - net_flux_j).abs() / denom;

    let mut building_dh_over = [0.0_f64; N_BUILDINGS];
    let mut peak_zone_idx = 0usize;
    for i in 0..N_ZONES {
        building_dh_over[ZONES[i].building] += zone_dh_over[i];
        if zone_dh_over[i] > zone_dh_over[peak_zone_idx] || (zone_dh_over[i] == zone_dh_over[peak_zone_idx] && zone_max_c[i] > zone_max_c[peak_zone_idx]) {
            peak_zone_idx = i;
        }
    }

    let occ_weighted_mean_c = if occ_total_sum > 1e-9 {
        occ_weighted_temp_sum / occ_total_sum
    } else {
        stats::mean(&t)
    };

    SimResult {
        max_temp_c,
        occ_weighted_mean_c,
        zone_hours_over: zone_hours.iter().sum(),
        degree_hours_over: zone_dh_over.iter().sum(),
        occ_degree_hours_over: occ_dh_over,
        hvac_thermal_kwh: e_hvac_j / 3_600_000.0,
        elec_kwh: e_elec_j / 3_600_000.0,
        outage_hours: (outage_steps as f64) * dt_hr,
        max_outage_elec_w,
        occ_affected_person_hours: occ_affected_ph,
        peak_zone_idx,
        zone_dh_over,
        zone_hours,
        zone_max_c,
        building_dh_over,
        jain_dh_equity: stats::jain_equity(&zone_dh_over),
        gini_dh: stats::gini_coeff(&zone_dh_over),
        max_rel_residual,
        couple_cancel_err_kj: couple_sum_abs_j / 1000.0,
        max_power_overage_w,
        recovery_hours: (recovery_steps as f64) * dt_hr,
        trace,
    }
}
