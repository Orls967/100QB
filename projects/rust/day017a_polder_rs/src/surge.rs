//! Clustered storm surge generation and spatial propagation across the
//! 10-cluster coastal graph (`propagate_clustered_surge`).

use crate::registry::{ClusterTopology, NUM_CLUSTERS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{Disturbance, StormRegime, TICKS_PER_CYCLE};

/// Computes shared cluster-level storm forcing for each of the 10 coastal clusters.
pub fn sample_cluster_storm_forcing(
    rng: &mut Xoshiro256Pp,
    storm: StormRegime,
    disturbance: Disturbance,
    tick: usize,
    out_forcing: &mut [f64; NUM_CLUSTERS],
) {
    let tick_in_cycle = tick % TICKS_PER_CYCLE;
    let base_noise = rng.next_gamma(2.0, 0.08);

    let regime_amp = match storm {
        StormRegime::Storm0Calm => 0.04,
        StormRegime::Storm1LowBroad => {
            if (60..140).contains(&tick_in_cycle) {
                0.35
            } else {
                0.08
            }
        }
        StormRegime::Storm2MedLocal => {
            if (80..120).contains(&tick_in_cycle) {
                0.65
            } else {
                0.10
            }
        }
        StormRegime::Storm3HighShort => {
            if (95..109).contains(&tick_in_cycle) {
                1.25
            } else {
                0.08
            }
        }
        StormRegime::Storm4TwinPulse => {
            if (60..78).contains(&tick_in_cycle) || (94..112).contains(&tick_in_cycle) {
                0.85
            } else {
                0.09
            }
        }
        StormRegime::Storm5ClusterCorridor => {
            if (70..125).contains(&tick_in_cycle) {
                0.95
            } else {
                0.10
            }
        }
        StormRegime::Storm6ExpTail => {
            if tick_in_cycle >= 55 {
                let dt = (tick_in_cycle - 55) as f64;
                1.05 * (-dt / 32.0).exp()
            } else {
                0.08
            }
        }
        StormRegime::Storm7TripleEscalating => {
            if (40..60).contains(&tick_in_cycle) {
                0.50
            } else if (95..115).contains(&tick_in_cycle) {
                0.75
            } else if (150..172).contains(&tick_in_cycle) {
                1.10
            } else {
                0.08
            }
        }
        StormRegime::Storm8CrossClusterLag => {
            if (50..130).contains(&tick_in_cycle) {
                0.90
            } else {
                0.09
            }
        }
    };

    for (cid, slot) in out_forcing.iter_mut().enumerate() {
        let mut f = regime_amp + base_noise;
        if storm == StormRegime::Storm2MedLocal && !(2..=4).contains(&cid) {
            f *= 0.45;
        }
        if storm == StormRegime::Storm8CrossClusterLag {
            let lag_window = 50 + cid * 8;
            if tick_in_cycle < lag_window {
                f *= 0.35;
            }
        }
        match disturbance {
            Disturbance::D1ClusteredStorm if (2..=4).contains(&cid) && (240..275).contains(&tick) => {
                f += 0.95;
            }
            Disturbance::D2ProlongedSurge if cid <= 5 && (180..290).contains(&tick) => {
                f += 0.42;
            }
            Disturbance::D3DoubleStormPulse
                if ((230..252).contains(&tick) || (270..292).contains(&tick)) =>
            {
                f += 0.80;
            }
            Disturbance::D4ShortExtremeImpulse if (1..=3).contains(&cid) && (300..312).contains(&tick) => {
                f += 1.45;
            }
            Disturbance::D9CompoundStormConversion
                if (2..=4).contains(&cid) && (250..280).contains(&tick) =>
            {
                f += 0.88;
            }
            _ => {}
        }
        *slot = f.clamp(0.02, 3.20);
    }
}

/// Barrier and setback parameters for `propagate_clustered_surge`.
pub struct SurgeLevers {
    pub barrier_protection_frac: f64,
    pub barrier_reflection_frac: f64,
    pub setback_attenuation: f64,
    pub rule_barrier_mult: f64,
}

/// Core mechanism: `propagate_clustered_surge`
/// Propagates surge exposure through the cluster graph using upstream vegetation cover,
/// path distance, barrier protection, and neighbor reflection (`POL_4`).
pub fn propagate_clustered_surge(
    clusters: &[ClusterTopology],
    cluster_forcing: &[f64; NUM_CLUSTERS],
    cluster_mean_cover_frac: &[f64; NUM_CLUSTERS],
    levers: &SurgeLevers,
    out_protected_exposure: &mut [f64; NUM_CLUSTERS],
    out_neighbor_exposure: &mut [f64; NUM_CLUSTERS],
) {
    for cid in 0..NUM_CLUSTERS {
        let topo = &clusters[cid];
        let mut upstream_att = cluster_mean_cover_frac[cid] * 0.38;
        let mut neighbor_forcing = 0.0;
        for &nb in &topo.neighbors {
            let dist = f64::from(topo.path_distance[nb]).max(1.0);
            upstream_att += (cluster_mean_cover_frac[nb] * 0.14) / dist;
            neighbor_forcing += cluster_forcing[nb] * (0.18 / dist);
        }

        let raw_surge = (cluster_forcing[cid] * 0.78 + neighbor_forcing) * topo.exposure_weight;
        let veg_attenuated = raw_surge * (1.0 - upstream_att.clamp(0.0, 0.72));
        let setback_adj = veg_attenuated * (1.0 - levers.setback_attenuation);

        // Protected node receives barrier reduction; neighbor node receives reflected wave energy
        let protected = setback_adj
            * (1.0 - (levers.barrier_protection_frac * levers.rule_barrier_mult).clamp(0.0, 0.65));
        let reflected = setback_adj * (1.0 + levers.barrier_reflection_frac);

        out_protected_exposure[cid] = protected.max(0.01);
        out_neighbor_exposure[cid] = reflected.max(0.01);
    }
}

/// Hand-calculated deterministic fixture for `propagate_clustered_surge`.
pub fn verify_surge_fixture(clusters: &[ClusterTopology]) -> bool {
    let forcing = [0.8; NUM_CLUSTERS];
    let cover_high = [0.8; NUM_CLUSTERS];
    let cover_low = [0.1; NUM_CLUSTERS];
    let mut prot_high = [0.0; NUM_CLUSTERS];
    let mut neigh_high = [0.0; NUM_CLUSTERS];
    let mut prot_low = [0.0; NUM_CLUSTERS];
    let mut neigh_low = [0.0; NUM_CLUSTERS];
    let levers = SurgeLevers {
        barrier_protection_frac: 0.28,
        barrier_reflection_frac: 0.20,
        setback_attenuation: 0.0,
        rule_barrier_mult: 1.0,
    };

    propagate_clustered_surge(
        clusters,
        &forcing,
        &cover_high,
        &levers,
        &mut prot_high,
        &mut neigh_high,
    );
    propagate_clustered_surge(
        clusters,
        &forcing,
        &cover_low,
        &levers,
        &mut prot_low,
        &mut neigh_low,
    );

    // Higher vegetation cover must reduce surge exposure; reflection must exceed protected exposure
    prot_high[2] < prot_low[2] && neigh_high[2] > prot_high[2]
}
