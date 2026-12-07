//! Graf perutean kawasan wisata eksplisit dan metrik akses desa lokal (`POL_2`, `POL_4`, `POL_6`).

use crate::catalogs::{ENTITY_ROUTE_PROFILES, SEASON_CLUSTER_CURVES};
use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug)]
pub struct RoutingDecision {
    pub hotspot_share: f64,
    pub secondary_share: f64,
    pub shuttle_wait_tick: f64,
    pub local_income_gap: f64,
}

pub fn compute_routing_decision(
    params: &ScenarioParams,
    tick: usize,
    season: usize,
    noise_factor: f64,
) -> RoutingDecision {
    let idx = (params.scenario_id as usize) % ENTITY_ROUTE_PROFILES.len();
    let prof = &ENTITY_ROUTE_PROFILES[idx];
    let curve_idx = ((params.visitor_regime as usize % 30) * 30) + ((season % 3) * 10) + (idx % 10);
    let curve = &SEASON_CLUSTER_CURVES[curve_idx % SEASON_CLUSTER_CURVES.len()];

    // POL_3 mengalihkan pengunjung dari titik populer ke lokasi sekunder
    // POL_7 informasi kerumunan waktu nyata menggeser sebagian ke lokasi sekunder
    let mut hotspot_share = 0.68 * (0.90 + 0.15 * (prof.attraction_bias - 1.0)) * (0.95 + 0.08 * (curve.bloom_factor - 1.0));
    if params.policy == 3 {
        hotspot_share *= 0.64;
    } else if params.policy == 7 {
        hotspot_share *= 0.80;
    }
    hotspot_share = hotspot_share.clamp(0.25, 0.88);
    let secondary_share = (1.0 - hotspot_share).clamp(0.12, 0.75);

    let shuttle_disrupt = matches!(params.disruption, Disruption::D4ShuttleBreakdown if (240..270).contains(&tick));
    let base_wait = if params.policy == 4 { 2.45 } else { 1.10 };
    let shuttle_wait_tick = (base_wait * (if shuttle_disrupt { 1.60 } else { 1.0 }) * noise_factor / prof.shuttle_access.max(0.5))
        .clamp(0.2, 8.0);

    let base_gap = match params.policy {
        2 => 0.24, // POL_2 tarif dinamis memperlebar kesenjangan akses
        6 => 0.20, // POL_6 program desa lokal manfaat tidak merata
        _ => 0.13,
    };
    let local_income_gap = (base_gap * noise_factor).clamp(0.04, 0.90);

    RoutingDecision {
        hotspot_share,
        secondary_share,
        shuttle_wait_tick,
        local_income_gap,
    }
}

pub fn estimate_route_dispersal_gain(hotspot_share: f64, secondary_share: f64) -> f64 {
    let balance = 1.0 - (hotspot_share - secondary_share).abs();
    balance.clamp(0.0, 1.0)
}
