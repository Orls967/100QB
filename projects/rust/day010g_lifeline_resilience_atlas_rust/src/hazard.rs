//! Synthetic seismic intensity field, fragility curves, and CRN failure sampling.

use crate::city::{CityLifeline, CompKind, Layer};
use crate::config::{QuakeSpec, RetrofitSpec, SoilSpec, CITY_SIZE_M};
use crate::rng::{derive_seed, uniform01};

/// Computes synthetic shaking intensity I >= 0 at (x, y) from quake Q and soil G.
pub fn shaking_intensity(x: f64, y: f64, q: &QuakeSpec, g: &SoilSpec) -> f64 {
    if q.i0 <= 0.0 {
        return 0.0;
    }
    let dx = x - q.epi_x;
    let dy = y - q.epi_y;
    let dist = (dx * dx + dy * dy).sqrt();
    let atten = (-dist / q.r_char).exp();
    let dir_dot = if dist > 1e-6 { (dx * q.dir_x + dy * q.dir_y) / dist } else { 0.0 };
    let dir_mult = (1.0 + q.dir_gain * dir_dot).max(0.5);
    // Soft basin amplification increases toward lower-west/south basin (x, y near 0)
    let basin_frac = 1.0 - ((x + y) / (2.0 * CITY_SIZE_M)).clamp(0.0, 1.0);
    let soil_amp = g.amp_base + g.soft_basin_bonus * basin_frac;
    (q.i0 * atten * dir_mult * soil_amp).max(0.0)
}

/// Synthetic component fragility probability in [0, 1], strictly 0 when intensity <= 0.
pub fn fragility_prob(intensity: f64, kind: CompKind, retrofit: &RetrofitSpec) -> f64 {
    if intensity <= 0.0 {
        return 0.0;
    }
    let red = match kind {
        CompKind::FacilityCritical => retrofit.fac_hardening,
        CompKind::RoadNode | CompKind::RoadBridge => retrofit.road_hardening,
        CompKind::PowerPlant
        | CompKind::PowerSub
        | CompKind::PowerLine
        | CompKind::WaterPlant
        | CompKind::WaterNode
        | CompKind::WaterPipe => retrofit.util_redundancy,
    };
    let i_eff = (intensity * (1.0 - red)).max(0.0);
    let (i_mid, steepness) = match kind {
        CompKind::RoadNode => (0.72, 6.0),
        CompKind::RoadBridge => (0.48, 6.2),
        CompKind::PowerPlant => (0.64, 6.0),
        CompKind::PowerSub => (0.52, 6.2),
        CompKind::PowerLine => (0.55, 5.8),
        CompKind::WaterPlant => (0.60, 6.0),
        CompKind::WaterNode => (0.58, 5.8),
        CompKind::WaterPipe => (0.46, 6.4),
        CompKind::FacilityCritical => (0.54, 6.2),
    };
    let z = steepness * (i_eff - i_mid);
    let p = 1.0 / (1.0 + (-z).exp());
    p.clamp(0.0, 1.0)
}

pub struct DamageState {
    pub node_failed: Vec<bool>,
    pub edge_failed: Vec<bool>,
    pub mean_intensity: f64,
    pub max_intensity: f64,
    pub road_fail_pct: f64,
    pub power_fail_pct: f64,
    pub water_fail_pct: f64,
    pub fac_fail_pct: f64,
}

pub struct FragilityTable {
    pub node_probs: Vec<f64>,
    pub edge_probs: Vec<f64>,
    pub mean_intensity: f64,
    pub max_intensity: f64,
}

/// Precomputes static component fragility probabilities for a (Quake, Soil, Retrofit) tuple.
pub fn precompute_fragility(city: &CityLifeline, q: &QuakeSpec, g: &SoilSpec, retrofit: &RetrofitSpec) -> FragilityTable {
    let mut node_probs = Vec::with_capacity(city.nodes.len());
    let mut edge_probs = Vec::with_capacity(city.edges.len());
    let mut sum_i = 0.0;
    let mut max_i = 0.0;
    for n in &city.nodes {
        let inten = shaking_intensity(n.x, n.y, q, g);
        sum_i += inten;
        if inten > max_i {
            max_i = inten;
        }
        node_probs.push(fragility_prob(inten, n.kind, retrofit));
    }
    for e in &city.edges {
        let inten = shaking_intensity(e.mid_x, e.mid_y, q, g);
        sum_i += inten;
        if inten > max_i {
            max_i = inten;
        }
        edge_probs.push(fragility_prob(inten, e.kind, retrofit));
    }
    let n_comp = (city.nodes.len() + city.edges.len()) as f64;
    FragilityTable {
        node_probs,
        edge_probs,
        mean_intensity: sum_i / n_comp,
        max_intensity: max_i,
    }
}

/// Samples deterministic CRN component failures from a precomputed FragilityTable.
pub fn sample_damage_from_table(city: &CityLifeline, ft: &FragilityTable, rep_seed: u64) -> DamageState {
    let mut node_failed = vec![false; city.nodes.len()];
    let mut edge_failed = vec![false; city.edges.len()];
    let (mut r_fail, mut r_tot, mut p_fail, mut p_tot, mut w_fail, mut w_tot, mut f_fail, mut f_tot) = (0, 0, 0, 0, 0, 0, 0, 0);

    for (idx, n) in city.nodes.iter().enumerate() {
        let prob = ft.node_probs[idx];
        let u = uniform01(derive_seed(21, rep_seed ^ ((idx as u64).wrapping_mul(0x9e3779b97f4a7c15))));
        let failed = prob > 0.0 && u < prob;
        node_failed[idx] = failed;
        match n.layer {
            Layer::Road => {
                r_tot += 1;
                if failed {
                    r_fail += 1;
                }
            }
            Layer::Power => {
                p_tot += 1;
                if failed {
                    p_fail += 1;
                }
            }
            Layer::Water => {
                w_tot += 1;
                if failed {
                    w_fail += 1;
                }
            }
            Layer::Facility => {
                f_tot += 1;
                if failed {
                    f_fail += 1;
                }
            }
        }
    }
    for (idx, e) in city.edges.iter().enumerate() {
        let prob = ft.edge_probs[idx];
        let u = uniform01(derive_seed(22, rep_seed ^ (((idx + 1000) as u64).wrapping_mul(0x9e3779b97f4a7c15))));
        let failed = prob > 0.0 && u < prob;
        edge_failed[idx] = failed;
        match e.layer {
            Layer::Road => {
                r_tot += 1;
                if failed {
                    r_fail += 1;
                }
            }
            Layer::Power => {
                p_tot += 1;
                if failed {
                    p_fail += 1;
                }
            }
            Layer::Water => {
                w_tot += 1;
                if failed {
                    w_fail += 1;
                }
            }
            Layer::Facility => {}
        }
    }
    DamageState {
        node_failed,
        edge_failed,
        mean_intensity: ft.mean_intensity,
        max_intensity: ft.max_intensity,
        road_fail_pct: 100.0 * (r_fail as f64) / (r_tot as f64),
        power_fail_pct: 100.0 * (p_fail as f64) / (p_tot as f64),
        water_fail_pct: 100.0 * (w_fail as f64) / (w_tot as f64),
        fac_fail_pct: 100.0 * (f_fail as f64) / (f_tot as f64),
    }
}

/// Samples deterministic CRN component failures for a given scenario/replicate seed.
pub fn sample_damage(city: &CityLifeline, q: &QuakeSpec, g: &SoilSpec, retrofit: &RetrofitSpec, rep_seed: u64) -> DamageState {
    let ft = precompute_fragility(city, q, g, retrofit);
    sample_damage_from_table(city, &ft, rep_seed)
}
