//! District-level shared rain forcing and downslope nutrient leaching
//! (`leach_nutrients_by_rain`) across the 10-district agricultural graph.

use crate::registry::{DistrictTopology, NUM_DISTRICTS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{FarmDisturbance, RainRegime, TICKS_PER_CYCLE};

/// Samples shared cluster rain forcing for each of the 10 farming districts.
pub fn sample_district_rain_forcing(
    rng: &mut Xoshiro256Pp,
    rain: RainRegime,
    disturbance: FarmDisturbance,
    tick: usize,
    out_rain: &mut [f64; NUM_DISTRICTS],
) {
    let tick_in_cycle = tick % TICKS_PER_CYCLE;
    let noise = rng.next_gamma(2.0, 0.08);

    let regime_amp = match rain {
        RainRegime::Rain0Dry => 0.05,
        RainRegime::Rain1LightBroad => {
            if (60..145).contains(&tick_in_cycle) {
                0.36
            } else {
                0.08
            }
        }
        RainRegime::Rain2MedLocal => {
            if (80..125).contains(&tick_in_cycle) {
                0.62
            } else {
                0.10
            }
        }
        RainRegime::Rain3HeavyShort => {
            if (95..110).contains(&tick_in_cycle) {
                1.25
            } else {
                0.08
            }
        }
        RainRegime::Rain4TwinPulse => {
            if (55..73).contains(&tick_in_cycle) || (92..110).contains(&tick_in_cycle) {
                0.88
            } else {
                0.09
            }
        }
        RainRegime::Rain5ClusteredDistrict => {
            if (70..125).contains(&tick_in_cycle) {
                0.94
            } else {
                0.10
            }
        }
        RainRegime::Rain6ExpWetTail => {
            if tick_in_cycle >= 50 {
                1.02 * (-((tick_in_cycle - 50) as f64) / 34.0).exp()
            } else {
                0.08
            }
        }
        RainRegime::Rain7TripleEscalating => {
            if (40..60).contains(&tick_in_cycle) {
                0.48
            } else if (95..115).contains(&tick_in_cycle) {
                0.76
            } else if (150..172).contains(&tick_in_cycle) {
                1.12
            } else {
                0.08
            }
        }
        RainRegime::Rain8CrossDistrictLag => {
            if (50..135).contains(&tick_in_cycle) {
                0.90
            } else {
                0.09
            }
        }
    };

    for (did, slot) in out_rain.iter_mut().enumerate() {
        let mut r = regime_amp + noise;
        if rain == RainRegime::Rain2MedLocal && !(2..=4).contains(&did) {
            r *= 0.45;
        }
        if rain == RainRegime::Rain8CrossDistrictLag && tick_in_cycle < 50 + did * 8 {
            r *= 0.35;
        }
        match disturbance {
            FarmDisturbance::D1ClusteredHeavyRain if (2..=4).contains(&did) && (240..275).contains(&tick) => {
                r += 0.95;
            }
            FarmDisturbance::D2ProlongedWetSpell if did <= 5 && (180..290).contains(&tick) => {
                r += 0.42;
            }
            FarmDisturbance::D3DoubleRainPulse
                if (230..252).contains(&tick) || (270..292).contains(&tick) =>
            {
                r += 0.80;
            }
            FarmDisturbance::D4ShortExtremeStorm if (1..=3).contains(&did) && (300..312).contains(&tick) => {
                r += 1.40;
            }
            FarmDisturbance::D9CompoundRainShortageBreak
                if (2..=4).contains(&did) && (240..275).contains(&tick) =>
            {
                r += 0.88;
            }
            _ => {}
        }
        *slot = r.clamp(0.02, 3.20);
    }
}

pub struct LeachParams {
    pub soil_n: i64,
    pub leaching_susceptibility: f64,
    pub retention_capacity: f64,
    pub active_cover_frac: f64,
    pub split_app_leach_reduction: f64,
    pub rule_leach_shield: f64,
    pub storage_factor: f64,
    pub degraded_soil: bool,
}

/// Core mechanism: `leach_nutrients_by_rain`
/// Computes downslope district leachate exposure (`protected` vs `neighbor_concentrated`)
/// and per-parcel leached N bounded by available soil N.
pub fn compute_district_leachate_exposure(
    districts: &[DistrictTopology],
    district_rain: &[f64; NUM_DISTRICTS],
    district_mean_cover: &[f64; NUM_DISTRICTS],
    riparian_protection_frac: f64,
    riparian_neighbor_conc: f64,
    out_protected_exp: &mut [f64; NUM_DISTRICTS],
    out_neighbor_exp: &mut [f64; NUM_DISTRICTS],
) {
    for did in 0..NUM_DISTRICTS {
        let topo = &districts[did];
        let mut upstream_rain = 0.0;
        for &nb in &topo.haul_neighbors {
            let d = f64::from(topo.haul_distance[nb]).max(1.0);
            upstream_rain += district_rain[nb] * (0.16 / d);
        }
        let raw_exp = (district_rain[did] * 0.80 + upstream_rain) * topo.rain_exposure_weight;
        let cover_shield = (district_mean_cover[did] * 0.42).clamp(0.0, 0.68);
        let base_exp = raw_exp * (1.0 - cover_shield);

        out_protected_exp[did] = (base_exp * (1.0 - riparian_protection_frac)).max(0.01);
        out_neighbor_exp[did] = (base_exp * (1.0 + riparian_neighbor_conc)).max(0.01);
    }
}

pub fn leach_nutrients_by_rain(p: &LeachParams, local_leach_exposure: f64) -> i64 {
    let soil_shield = if p.degraded_soil {
        p.retention_capacity * 0.75
    } else {
        p.retention_capacity
    };
    let cover_shield = (1.0 - 0.78 * p.active_cover_frac).clamp(0.18, 1.0);
    let split_shield = (1.0 - p.split_app_leach_reduction).clamp(0.5, 1.0);
    let cap_shield = (1.0 - 0.12 * p.storage_factor).clamp(0.75, 1.0);

    let rate = (0.010
        + 0.048
            * local_leach_exposure
            * p.leaching_susceptibility
            * (1.15 - soil_shield * 0.55)
            * cover_shield
            * split_shield
            * cap_shield
            / p.rule_leach_shield.max(0.5))
        .clamp(0.002, 0.28);

    let leached = ((p.soil_n as f64) * rate).round() as i64;
    leached.clamp(0, p.soil_n)
}

/// Hand-calculated deterministic fixture for `leach_nutrients_by_rain`.
pub fn verify_leaching_fixture(districts: &[DistrictTopology]) -> bool {
    let rain = [0.9; NUM_DISTRICTS];
    let cov_high = [0.85; NUM_DISTRICTS];
    let cov_low = [0.10; NUM_DISTRICTS];
    let mut prot_h = [0.0; NUM_DISTRICTS];
    let mut neigh_h = [0.0; NUM_DISTRICTS];
    let mut prot_l = [0.0; NUM_DISTRICTS];
    let mut neigh_l = [0.0; NUM_DISTRICTS];
    compute_district_leachate_exposure(districts, &rain, &cov_high, 0.26, 0.16, &mut prot_h, &mut neigh_h);
    compute_district_leachate_exposure(districts, &rain, &cov_low, 0.26, 0.16, &mut prot_l, &mut neigh_l);

    let lp = LeachParams {
        soil_n: 800,
        leaching_susceptibility: 0.40,
        retention_capacity: 0.75,
        active_cover_frac: 0.75,
        split_app_leach_reduction: 0.0,
        rule_leach_shield: 1.0,
        storage_factor: 1.0,
        degraded_soil: false,
    };
    let l_high = leach_nutrients_by_rain(&lp, prot_h[2]);
    let l_low = leach_nutrients_by_rain(&lp, prot_l[2]);
    l_high < l_low && neigh_h[2] > prot_h[2]
}
