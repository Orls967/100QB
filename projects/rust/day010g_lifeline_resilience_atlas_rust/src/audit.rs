//! Post-simulation network bottleneck audit, district equity breakdown, and scenario ranking.

use crate::city::{CityLifeline, Layer};
use crate::config::{CREW_POLICIES, DEP_CONFIGS, N_DISTRICTS, QUAKES, RETROFITS, SOILS};
use crate::hazard::DamageState;
use crate::recovery::simulate_recovery;
use crate::scenario::ScenarioRecord;
use crate::stats::{mean, median_iqr};

pub struct LayerAuditSummary {
    pub layer_name: &'static str,
    pub total_components: usize,
    pub failed_components: usize,
    pub fail_pct: f64,
    pub mean_repair_steps: f64,
}

/// Computes component-level failure and repair-demand audit across all 4 layers.
pub fn audit_layers(city: &CityLifeline, dmg: &DamageState) -> Vec<LayerAuditSummary> {
    let layers = [
        ("Road", Layer::Road),
        ("Power", Layer::Power),
        ("Water", Layer::Water),
        ("Facility", Layer::Facility),
    ];
    let mut out = Vec::with_capacity(4);
    for (name, lyr) in layers {
        let mut tot = 0usize;
        let mut fl = 0usize;
        let mut rep_sum = 0usize;
        for (ni, n) in city.nodes.iter().enumerate() {
            if n.layer == lyr {
                tot += 1;
                if dmg.node_failed[ni] {
                    fl += 1;
                    rep_sum += n.base_repair_steps;
                }
            }
        }
        for (ei, e) in city.edges.iter().enumerate() {
            if e.layer == lyr && lyr != Layer::Facility {
                tot += 1;
                if dmg.edge_failed[ei] {
                    fl += 1;
                    rep_sum += e.base_repair_steps;
                }
            }
        }
        out.push(LayerAuditSummary {
            layer_name: name,
            total_components: tot,
            failed_components: fl,
            fail_pct: if tot > 0 { 100.0 * (fl as f64) / (tot as f64) } else { 0.0 },
            mean_repair_steps: if fl > 0 { (rep_sum as f64) / (fl as f64) } else { 0.0 },
        });
    }
    out
}

/// Ranks scenarios by weighted facility service-hours lost (lowest and highest top_k).
pub fn rank_scenarios_by_loss(recs: &[ScenarioRecord], top_k: usize) -> (Vec<ScenarioRecord>, Vec<ScenarioRecord>) {
    let mut cp = recs.to_vec();
    cp.sort_by(|a, b| {
        a.weighted_loss_hr
            .partial_cmp(&b.weighted_loss_hr)
            .unwrap()
            .then_with(|| a.sc_num.cmp(&b.sc_num))
    });
    let k = top_k.min(cp.len());
    let best = cp[..k].to_vec();
    let worst = cp.iter().rev().take(k).cloned().collect();
    (best, worst)
}

/// Summarizes (DepConfig x CrewPolicy) interaction across all factorial records.
pub fn summarize_dep_crew_matrix(recs: &[ScenarioRecord]) -> Vec<Vec<String>> {
    let mut rows = Vec::new();
    for d in &DEP_CONFIGS {
        for c in &CREW_POLICIES {
            let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.di == d.idx && r.ci == c.idx).collect();
            if sub.is_empty() {
                continue;
            }
            let losses: Vec<f64> = sub.iter().map(|r| r.weighted_loss_hr).collect();
            let t90s: Vec<f64> = sub.iter().map(|r| r.t90_hr).collect();
            let (med, iqr) = median_iqr(&losses);
            rows.push(vec![
                d.code.to_string(),
                c.code.to_string(),
                format!("{}", sub.len()),
                format!("{:.6}", mean(&losses)),
                format!("{med:.6}"),
                format!("{iqr:.6}"),
                format!("{:.6}", mean(&t90s)),
            ]);
        }
    }
    rows
}

/// Evaluates district-level recovery loss reduction for R1..R4 vs R0 on reference quake Q6/G2.
pub fn evaluate_district_retrofit_gains(city: &CityLifeline, dmg_r0: &DamageState, dmg_all: &[DamageState]) -> Vec<Vec<String>> {
    let base = simulate_recovery(city, dmg_r0, &DEP_CONFIGS[0], 2, &crate::config::RESPONSE_CAPS[3], false);
    let mut rows = Vec::new();
    for (ri, r_sp) in RETROFITS.iter().enumerate() {
        let rec = simulate_recovery(city, &dmg_all[ri], &DEP_CONFIGS[0], 2, &crate::config::RESPONSE_CAPS[3], false);
        for d in 0..N_DISTRICTS {
            rows.push(vec![
                r_sp.code.to_string(),
                crate::config::DISTRICT_NAMES[d].to_string(),
                format!("{:.6}", rec.district_loss_hr[d]),
                format!("{:.6}", rec.district_loss_hr[d] - base.district_loss_hr[d]),
                format!("{:.6}", rec.t90_hr),
            ]);
        }
    }
    let _ = (QUAKES[0].code, SOILS[0].code);
    rows
}
