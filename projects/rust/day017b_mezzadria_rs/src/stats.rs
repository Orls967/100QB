//! CRN sentinel replications (R=30), 9-policy summary (`policy_crn_summary`),
//! locked hypotheses (`H1`..`H3`), `POL_1 x POL_2` interaction, placebo test,
//! and 30-ecosystem distinctness benchmark.

use crate::model::{run_farm_scenario, FarmRunOpts, FarmScenarioMetrics, FarmWorkerScratch};
use crate::pairs::FlatDistrictGraph;
use crate::registry::{FarmRegistry, NUM_ECOSYSTEMS};
use crate::scenarios::{MezzadriaLevers, MezzadriaScenario, NUM_POLICIES};

pub const SE_FLOOR: f64 = 1.0e-6;
pub const VACUOUS_T_LIMIT: f64 = 1000.0;
pub const VACUOUS_D_LIMIT: f64 = 50.0;
pub const SENTINEL_REPS: usize = 30;

#[derive(Clone, Debug)]
pub struct PolicyCrnEntry {
    pub policy_id: usize,
    pub policy_code: &'static str,
    pub n_rep: usize,
    pub mean_soil_n_unit: f64,
    pub mean_leached_unit: f64,
    pub mean_soc_unit: f64,
    pub mean_transferred_unit: f64,
    pub mean_peak_leach_exp: f64,
    pub mean_compost_thru: f64,
    pub delta_soil_n_vs_ctrl: f64,
    pub se_sentinel_diff: f64,
    pub t_stat_sentinel: f64,
    pub cohen_d_sentinel: f64,
    pub vacuous: bool,
}

#[derive(Clone, Debug)]
pub struct FarmHypothesisResult {
    pub id: &'static str,
    pub passed: bool,
    pub vacuous: bool,
    pub metric_a_pct: f64,
    pub metric_b_pct: f64,
    pub t_stat_a: f64,
    pub t_stat_b: f64,
    pub summary: String,
}

#[derive(Clone, Debug)]
pub struct FarmCrnAnalysis {
    pub policy_summary: Vec<PolicyCrnEntry>,
    pub hypotheses: Vec<FarmHypothesisResult>,
    pub pol1_x_pol2_interaction_soil_n: f64,
    pub pol1_x_pol2_interaction_se: f64,
    pub placebo_t_stat: f64,
    pub placebo_significant: bool,
    pub eco_distinct_count: usize,
    pub vacuous_flags: Vec<String>,
}

fn mean_se_paired(diffs: &[f64]) -> (f64, f64, f64, f64) {
    let n = diffs.len().max(1) as f64;
    let mean = diffs.iter().sum::<f64>() / n;
    let var = if diffs.len() > 1 {
        diffs
            .iter()
            .map(|&x| {
                let d = x - mean;
                d * d
            })
            .sum::<f64>()
            / ((diffs.len() - 1) as f64)
    } else {
        0.0
    };
    let sd = var.sqrt();
    let se = (sd / n.sqrt()).max(SE_FLOOR);
    let t_stat = mean / se;
    let cohen_d = if sd > SE_FLOOR { mean / sd } else { 0.0 };
    (mean, se, t_stat, cohen_d)
}

fn take_sentinel_slice<'a>(items: &[&'a FarmScenarioMetrics], max_n: usize) -> Vec<&'a FarmScenarioMetrics> {
    if items.len() <= max_n {
        return items.to_vec();
    }
    let step = items.len() / max_n.max(1);
    items.iter().step_by(step.max(1)).take(max_n).copied().collect()
}

pub fn analyze_farm_crn(metrics: &[FarmScenarioMetrics], reg: &FarmRegistry) -> FarmCrnAnalysis {
    let mut by_pol: Vec<Vec<&FarmScenarioMetrics>> = vec![Vec::new(); NUM_POLICIES];
    for m in metrics {
        if m.policy_id < NUM_POLICIES {
            by_pol[m.policy_id].push(m);
        }
    }

    let ctrl_sent = take_sentinel_slice(&by_pol[0], SENTINEL_REPS);
    let mut policy_summary = Vec::with_capacity(NUM_POLICIES);
    let mut vacuous_flags = Vec::new();

    for (pol_id, slice) in by_pol.iter().enumerate() {
        let n = slice.len().max(1) as f64;
        let mean_soil = slice.iter().map(|m| m.final_soil_nutrient_unit as f64).sum::<f64>() / n;
        let mean_leach = slice.iter().map(|m| m.leached_nutrient_unit as f64).sum::<f64>() / n;
        let mean_soc = slice.iter().map(|m| m.soil_organic_carbon_unit as f64).sum::<f64>() / n;
        let mean_trans = slice.iter().map(|m| m.amendment_transferred_unit as f64).sum::<f64>() / n;
        let mean_peak = slice.iter().map(|m| m.peak_leachate_exposure_unit).sum::<f64>() / n;
        let mean_comp = slice.iter().map(|m| m.compost_yard_throughput_unit as f64).sum::<f64>() / n;

        let pol_sent = take_sentinel_slice(slice, SENTINEL_REPS);
        let pair_n = pol_sent.len().min(ctrl_sent.len());
        let diffs: Vec<f64> = (0..pair_n)
            .map(|k| (pol_sent[k].final_soil_nutrient_unit - ctrl_sent[k].final_soil_nutrient_unit) as f64)
            .collect();
        let (delta, se, t_stat, cohen_d) = mean_se_paired(&diffs);
        let vacuous = pol_id != 0
            && (t_stat.abs() > VACUOUS_T_LIMIT || cohen_d.abs() > VACUOUS_D_LIMIT);
        if vacuous {
            vacuous_flags.push(format!("POL_{pol_id}_soil_t={t_stat:.2}_d={cohen_d:.2}"));
        }

        policy_summary.push(PolicyCrnEntry {
            policy_id: pol_id,
            policy_code: MezzadriaLevers::for_policy(pol_id).code,
            n_rep: slice.len(),
            mean_soil_n_unit: mean_soil,
            mean_leached_unit: mean_leach,
            mean_soc_unit: mean_soc,
            mean_transferred_unit: mean_trans,
            mean_peak_leach_exp: mean_peak,
            mean_compost_thru: mean_comp,
            delta_soil_n_vs_ctrl: delta,
            se_sentinel_diff: se,
            t_stat_sentinel: t_stat,
            cohen_d_sentinel: cohen_d,
            vacuous,
        });
    }

    // Sentinel subsets for H1, H2, H3 (R = 30 each when available)
    let mut h1_leach_pcts = Vec::new();
    let mut h1_soc_pcts = Vec::new();
    let mut h2_trans_pcts = Vec::new();
    let mut h2_src_pcts = Vec::new();
    let mut h3_prot_pcts = Vec::new();
    let mut h3_neigh_pcts = Vec::new();
    let mut inter_diffs = Vec::new();

    let pair_n = by_pol.iter().map(|v| v.len()).min().unwrap_or(0);
    for (k, c0) in by_pol[0].iter().take(pair_n).enumerate() {
        let p1 = by_pol[1][k];
        let p2 = by_pol[2][k];
        let p3 = by_pol[3][k];
        let p4 = by_pol[4][k];
        let p8 = by_pol[8][k];

        if c0.disturbance_idx == 1 && h1_leach_pcts.len() < SENTINEL_REPS {
            let l_pct = 100.0 * ((p2.cycle3_leached_unit - c0.cycle3_leached_unit) as f64)
                / (c0.cycle3_leached_unit.max(1) as f64);
            let s_pct = 100.0 * ((p2.soil_organic_carbon_unit - c0.soil_organic_carbon_unit) as f64)
                / (c0.soil_organic_carbon_unit.max(1) as f64);
            h1_leach_pcts.push(l_pct);
            h1_soc_pcts.push(s_pct);
        }

        if (c0.amendment_idx == 1 || c0.amendment_idx == 2) && h2_trans_pcts.len() < SENTINEL_REPS {
            let t_pct = 100.0 * ((p3.amendment_transferred_unit - c0.amendment_transferred_unit) as f64)
                / (c0.amendment_transferred_unit.max(1) as f64);
            let s_pct = 100.0 * ((p3.source_final_soil_n - c0.source_final_soil_n) as f64)
                / (c0.source_final_soil_n.max(1) as f64);
            h2_trans_pcts.push(t_pct);
            h2_src_pcts.push(s_pct);
        }

        if c0.disturbance_idx == 1 && h3_prot_pcts.len() < SENTINEL_REPS {
            let prot_pct = 100.0 * (p4.protected_leachate_exposure - c0.protected_leachate_exposure)
                / c0.protected_leachate_exposure.max(1.0e-6);
            let neigh_pct = 100.0 * (p4.neighbor_leachate_exposure - c0.neighbor_leachate_exposure)
                / c0.neighbor_leachate_exposure.max(1.0e-6);
            h3_prot_pcts.push(prot_pct);
            h3_neigh_pcts.push(neigh_pct);
        }

        if inter_diffs.len() < SENTINEL_REPS {
            let d1 = (p1.final_soil_nutrient_unit - c0.final_soil_nutrient_unit) as f64;
            let d2 = (p2.final_soil_nutrient_unit - c0.final_soil_nutrient_unit) as f64;
            let d8 = (p8.final_soil_nutrient_unit - c0.final_soil_nutrient_unit) as f64;
            inter_diffs.push(d8 - (d1 + d2));
        }
    }

    let (h1_a, _, h1_ta, h1_da) = mean_se_paired(&h1_leach_pcts);
    let (h1_b, _, h1_tb, h1_db) = mean_se_paired(&h1_soc_pcts);
    let h1_vac = h1_ta.abs() > VACUOUS_T_LIMIT
        || h1_tb.abs() > VACUOUS_T_LIMIT
        || h1_da.abs() > VACUOUS_D_LIMIT
        || h1_db.abs() > VACUOUS_D_LIMIT;
    let h1_pass = h1_a <= -5.0 && h1_b >= 3.0 && h1_ta <= -3.0 && h1_tb >= 3.0;

    let (h2_a, _, h2_ta, h2_da) = mean_se_paired(&h2_trans_pcts);
    let (h2_b, _, h2_tb, h2_db) = mean_se_paired(&h2_src_pcts);
    let h2_vac = h2_ta.abs() > VACUOUS_T_LIMIT
        || h2_tb.abs() > VACUOUS_T_LIMIT
        || h2_da.abs() > VACUOUS_D_LIMIT
        || h2_db.abs() > VACUOUS_D_LIMIT;
    let h2_pass = h2_a >= 5.0 && h2_b <= -3.0 && h2_ta >= 3.0 && h2_tb <= -3.0;

    let (h3_a, _, h3_ta, h3_da) = mean_se_paired(&h3_prot_pcts);
    let (h3_b, _, h3_tb, h3_db) = mean_se_paired(&h3_neigh_pcts);
    let h3_vac = h3_ta.abs() > VACUOUS_T_LIMIT
        || h3_tb.abs() > VACUOUS_T_LIMIT
        || h3_da.abs() > VACUOUS_D_LIMIT
        || h3_db.abs() > VACUOUS_D_LIMIT;
    let h3_pass = h3_a <= -5.0 && h3_b >= 3.0 && h3_ta <= -3.0 && h3_tb >= 3.0;

    for (hid, vac, ta, tb) in [
        ("H1_POL2_CoverCropLag", h1_vac, h1_ta, h1_tb),
        ("H2_POL3_ManureExportTradeoff", h2_vac, h2_ta, h2_tb),
        ("H3_POL4_NeighborReflection", h3_vac, h3_ta, h3_tb),
    ] {
        if vac {
            vacuous_flags.push(format!("{hid}: ta={ta:.2}, tb={tb:.2}"));
        }
    }

    let hypotheses = vec![
        FarmHypothesisResult {
            id: "H1_POL2_CoverCropLag",
            passed: h1_pass,
            vacuous: h1_vac,
            metric_a_pct: h1_a,
            metric_b_pct: h1_b,
            t_stat_a: h1_ta,
            t_stat_b: h1_tb,
            summary: format!("cycle3_leached={h1_a:+.2}% (t={h1_ta:.2}), soc={h1_b:+.2}% (t={h1_tb:.2})"),
        },
        FarmHypothesisResult {
            id: "H2_POL3_ManureExportTradeoff",
            passed: h2_pass,
            vacuous: h2_vac,
            metric_a_pct: h2_a,
            metric_b_pct: h2_b,
            t_stat_a: h2_ta,
            t_stat_b: h2_tb,
            summary: format!("transferred={h2_a:+.2}% (t={h2_ta:.2}), source_soil_n={h2_b:+.2}% (t={h2_tb:.2})"),
        },
        FarmHypothesisResult {
            id: "H3_POL4_NeighborReflection",
            passed: h3_pass,
            vacuous: h3_vac,
            metric_a_pct: h3_a,
            metric_b_pct: h3_b,
            t_stat_a: h3_ta,
            t_stat_b: h3_tb,
            summary: format!("protected_leach={h3_a:+.2}% (t={h3_ta:.2}), neighbor_leach={h3_b:+.2}% (t={h3_tb:.2})"),
        },
    ];

    let (inter_mean, inter_se, _, _) = mean_se_paired(&inter_diffs);

    // Placebo negative control (30 CRN pairs, zero-label path)
    let graph = FlatDistrictGraph::from_districts(&reg.districts);
    let mut scratch = FarmWorkerScratch::new(reg);
    let mut placebo_diffs = Vec::with_capacity(SENTINEL_REPS);
    for r in 0..(SENTINEL_REPS as u32) {
        let sid = r * (NUM_POLICIES as u32);
        let spec = MezzadriaScenario::from_id(sid);
        let ctrl = run_farm_scenario(
            spec,
            reg,
            &graph,
            &mut scratch,
            FarmRunOpts {
                placebo_zero_label: false,
                hole_pair: None,
                capture_trace: None,
            },
        );
        let plac = run_farm_scenario(
            spec,
            reg,
            &graph,
            &mut scratch,
            FarmRunOpts {
                placebo_zero_label: true,
                hole_pair: None,
                capture_trace: None,
            },
        );
        placebo_diffs.push((plac.final_soil_nutrient_unit - ctrl.final_soil_nutrient_unit) as f64);
    }
    let (_, _, placebo_t_stat, _) = mean_se_paired(&placebo_diffs);
    let placebo_significant = placebo_t_stat.abs() >= 3.0;

    // 30-ecosystem control distinctness
    let mut eco_means = [0.0f64; NUM_ECOSYSTEMS];
    let ctrl_len = by_pol[0].len().max(1) as f64;
    for m in &by_pol[0] {
        for (eid, val) in m.eco_final_soil_n.iter().enumerate() {
            eco_means[eid] += (*val as f64) / ctrl_len;
        }
    }
    let mut eco_distinct_count = 0usize;
    for i in 0..NUM_ECOSYSTEMS {
        let unique = (0..NUM_ECOSYSTEMS)
            .filter(|&j| j != i)
            .all(|j| (eco_means[i] - eco_means[j]).abs() >= 5.0);
        if unique {
            eco_distinct_count += 1;
        }
    }

    FarmCrnAnalysis {
        policy_summary,
        hypotheses,
        pol1_x_pol2_interaction_soil_n: inter_mean,
        pol1_x_pol2_interaction_se: inter_se,
        placebo_t_stat,
        placebo_significant,
        eco_distinct_count,
        vacuous_flags,
    }
}
