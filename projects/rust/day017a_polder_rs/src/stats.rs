//! CRN sentinel replications, 9-policy summary (`policy_crn_summary`),
//! locked hypotheses (`H1`..`H3`), `POL_1 x POL_2` interaction, placebo test,
//! and 30-ecosystem distinctness benchmark.

use crate::model::{run_single_scenario, RunOpts, ScenarioMetrics, WorkerScratch};
use crate::pairs::FlatTopology;
use crate::registry::{Registry, NUM_ECOSYSTEMS};
use crate::scenarios::{PolicyLevers, ScenarioSpec, NUM_POLICIES};

pub const SE_FLOOR: f64 = 1.0e-6;
pub const VACUOUS_T_LIMIT: f64 = 1000.0;
pub const VACUOUS_D_LIMIT: f64 = 50.0;

#[derive(Clone, Debug)]
pub struct PolicyCrnEntry {
    pub policy_id: usize,
    pub policy_code: &'static str,
    pub n_rep: usize,
    pub mean_cover_unit: f64,
    pub mean_trapped_unit: f64,
    pub mean_exported_unit: f64,
    pub mean_bed_unit: f64,
    pub mean_peak_surge: f64,
    pub mean_fishpond_exchange: f64,
    pub delta_cover_vs_ctrl: f64,
    pub se_cover_diff: f64,
    pub t_stat_cover: f64,
    pub cohen_d_cover: f64,
    pub vacuous: bool,
}

#[derive(Clone, Debug)]
pub struct HypothesisResult {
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
pub struct CrnAnalysis {
    pub policy_summary: Vec<PolicyCrnEntry>,
    pub hypotheses: Vec<HypothesisResult>,
    pub pol1_x_pol2_interaction_cover: f64,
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

/// Computes CRN policy comparisons, locked hypotheses H1..H3, POL_1 x POL_2 interaction,
/// placebo negative control, and 30-ecosystem distinctness.
pub fn analyze_crn_and_hypotheses(metrics: &[ScenarioMetrics], reg: &Registry) -> CrnAnalysis {
    let mut by_pol: Vec<Vec<&ScenarioMetrics>> = vec![Vec::new(); NUM_POLICIES];
    for m in metrics {
        if m.policy_id < NUM_POLICIES {
            by_pol[m.policy_id].push(m);
        }
    }

    let n_ctrl = by_pol[0].len();
    let mut policy_summary = Vec::with_capacity(NUM_POLICIES);
    let mut vacuous_flags = Vec::new();

    for pol_id in 0..NUM_POLICIES {
        let slice = &by_pol[pol_id];
        let n = slice.len().max(1) as f64;
        let mean_cover = slice.iter().map(|m| m.vegetation_cover_unit as f64).sum::<f64>() / n;
        let mean_trapped = slice.iter().map(|m| m.trapped_sediment_unit as f64).sum::<f64>() / n;
        let mean_exported = slice.iter().map(|m| m.exported_sediment_unit as f64).sum::<f64>() / n;
        let mean_bed = slice.iter().map(|m| m.final_bed_sediment_unit as f64).sum::<f64>() / n;
        let mean_surge = slice.iter().map(|m| m.peak_surge_exposure_unit).sum::<f64>() / n;
        let mean_pond = slice
            .iter()
            .map(|m| m.fishpond_exchange_water_unit as f64)
            .sum::<f64>()
            / n;

        let pair_n = slice.len().min(n_ctrl);
        let diffs: Vec<f64> = (0..pair_n)
            .map(|k| (slice[k].vegetation_cover_unit - by_pol[0][k].vegetation_cover_unit) as f64)
            .collect();
        let (delta, se, t_stat, cohen_d) = mean_se_paired(&diffs);
        let vacuous = pol_id != 0
            && (t_stat.abs() > VACUOUS_T_LIMIT || cohen_d.abs() > VACUOUS_D_LIMIT);
        if vacuous {
            vacuous_flags.push(format!(
                "POL_{pol_id}_cover_t={t_stat:.2}_d={cohen_d:.2}"
            ));
        }

        policy_summary.push(PolicyCrnEntry {
            policy_id: pol_id,
            policy_code: PolicyLevers::for_policy(pol_id).code,
            n_rep: slice.len(),
            mean_cover_unit: mean_cover,
            mean_trapped_unit: mean_trapped,
            mean_exported_unit: mean_exported,
            mean_bed_unit: mean_bed,
            mean_peak_surge: mean_surge,
            mean_fishpond_exchange: mean_pond,
            delta_cover_vs_ctrl: delta,
            se_cover_diff: se,
            t_stat_cover: t_stat,
            cohen_d_cover: cohen_d,
            vacuous,
        });
    }

    // H1_POL2_RestorationLag: under clustered storm (D1 or STORM_5), POL_2 raises cycle-3 cover >=5% and reduces peak surge >=3%
    let mut h1_cov_pcts = Vec::new();
    let mut h1_sur_pcts = Vec::new();
    let mut h2_exp_pcts = Vec::new();
    let mut h2_bed_pcts = Vec::new();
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

        if c0.disturbance_idx == 1 || c0.storm_idx == 5 {
            let cov_pct = 100.0 * ((p2.cycle3_cover_unit - c0.cycle3_cover_unit) as f64)
                / (c0.cycle3_cover_unit.max(1) as f64);
            let sur_pct = 100.0 * (p2.peak_surge_exposure_unit - c0.peak_surge_exposure_unit)
                / c0.peak_surge_exposure_unit.max(1.0e-6);
            h1_cov_pcts.push(cov_pct);
            h1_sur_pcts.push(sur_pct);
        }

        if c0.sediment_idx == 1 || c0.sediment_idx == 2 {
            let exp_pct = 100.0 * ((p3.exported_sediment_unit - c0.exported_sediment_unit) as f64)
                / (c0.exported_sediment_unit.max(1) as f64);
            let bed_pct = 100.0 * ((p3.final_bed_sediment_unit - c0.final_bed_sediment_unit) as f64)
                / (c0.final_bed_sediment_unit.max(1) as f64);
            h2_exp_pcts.push(exp_pct);
            h2_bed_pcts.push(bed_pct);
        }

        if c0.disturbance_idx == 1 {
            let prot_pct = 100.0 * (p4.protected_surge_exposure - c0.protected_surge_exposure)
                / c0.protected_surge_exposure.max(1.0e-6);
            let neigh_pct = 100.0 * (p4.neighbor_surge_exposure - c0.neighbor_surge_exposure)
                / c0.neighbor_surge_exposure.max(1.0e-6);
            h3_prot_pcts.push(prot_pct);
            h3_neigh_pcts.push(neigh_pct);
        }

        // Interaction POL_1 x POL_2 = (POL_8 - POL_0) - ((POL_1 - POL_0) + (POL_2 - POL_0))
        let d1 = (p1.vegetation_cover_unit - c0.vegetation_cover_unit) as f64;
        let d2 = (p2.vegetation_cover_unit - c0.vegetation_cover_unit) as f64;
        let d8 = (p8.vegetation_cover_unit - c0.vegetation_cover_unit) as f64;
        inter_diffs.push(d8 - (d1 + d2));
    }

    let (h1_a, _, h1_ta, _) = mean_se_paired(&h1_cov_pcts);
    let (h1_b, _, h1_tb, _) = mean_se_paired(&h1_sur_pcts);
    let h1_pass = h1_a >= 5.0 && h1_b <= -3.0 && h1_ta >= 3.0 && h1_tb <= -3.0;

    let (h2_a, _, h2_ta, _) = mean_se_paired(&h2_exp_pcts);
    let (h2_b, _, h2_tb, _) = mean_se_paired(&h2_bed_pcts);
    let h2_pass = h2_a >= 5.0 && h2_b <= -3.0 && h2_ta >= 3.0 && h2_tb <= -3.0;

    let (h3_a, _, h3_ta, _) = mean_se_paired(&h3_prot_pcts);
    let (h3_b, _, h3_tb, _) = mean_se_paired(&h3_neigh_pcts);
    let h3_pass = h3_a <= -5.0 && h3_b >= 3.0 && h3_ta <= -3.0 && h3_tb >= 3.0;

    let hypotheses = vec![
        HypothesisResult {
            id: "H1_POL2_RestorationLag",
            passed: h1_pass,
            vacuous: h1_ta.abs() > VACUOUS_T_LIMIT || h1_tb.abs() > VACUOUS_T_LIMIT,
            metric_a_pct: h1_a,
            metric_b_pct: h1_b,
            t_stat_a: h1_ta,
            t_stat_b: h1_tb,
            summary: format!("cycle3_cover={h1_a:+.2}% (t={h1_ta:.2}), peak_surge={h1_b:+.2}% (t={h1_tb:.2})"),
        },
        HypothesisResult {
            id: "H2_POL3_SedimentTradeoff",
            passed: h2_pass,
            vacuous: h2_ta.abs() > VACUOUS_T_LIMIT || h2_tb.abs() > VACUOUS_T_LIMIT,
            metric_a_pct: h2_a,
            metric_b_pct: h2_b,
            t_stat_a: h2_ta,
            t_stat_b: h2_tb,
            summary: format!("exported={h2_a:+.2}% (t={h2_ta:.2}), final_bed={h2_b:+.2}% (t={h2_tb:.2})"),
        },
        HypothesisResult {
            id: "H3_POL4_NeighborReflection",
            passed: h3_pass,
            vacuous: h3_ta.abs() > VACUOUS_T_LIMIT || h3_tb.abs() > VACUOUS_T_LIMIT,
            metric_a_pct: h3_a,
            metric_b_pct: h3_b,
            t_stat_a: h3_ta,
            t_stat_b: h3_tb,
            summary: format!("protected_surge={h3_a:+.2}% (t={h3_ta:.2}), neighbor_surge={h3_b:+.2}% (t={h3_tb:.2})"),
        },
    ];

    let (inter_mean, inter_se, _, _) = mean_se_paired(&inter_diffs);

    // Placebo negative control: 30 CRN replications comparing placebo (zero-label) vs POL_0
    let topo = FlatTopology::from_clusters(&reg.clusters);
    let mut scratch = WorkerScratch::new(reg);
    let mut placebo_diffs = Vec::with_capacity(30);
    for r in 0..30u32 {
        let sid = r * (NUM_POLICIES as u32);
        let spec = ScenarioSpec::from_id(sid);
        let ctrl = run_single_scenario(
            spec,
            reg,
            &topo,
            &mut scratch,
            RunOpts {
                placebo_zero_label: false,
                hole_pair: None,
                capture_trace: None,
            },
        );
        let plac = run_single_scenario(
            spec,
            reg,
            &topo,
            &mut scratch,
            RunOpts {
                placebo_zero_label: true,
                hole_pair: None,
                capture_trace: None,
            },
        );
        placebo_diffs.push((plac.vegetation_cover_unit - ctrl.vegetation_cover_unit) as f64);
    }
    let (_, _, placebo_t_stat, _) = mean_se_paired(&placebo_diffs);
    let placebo_significant = placebo_t_stat.abs() >= 3.0;

    // 30-ecosystem control distinctness
    let mut eco_means = [0.0f64; NUM_ECOSYSTEMS];
    let ctrl_len = by_pol[0].len().max(1) as f64;
    for m in &by_pol[0] {
        for (eid, val) in m.eco_final_cover.iter().enumerate() {
            eco_means[eid] += (*val as f64) / ctrl_len;
        }
    }
    let mut distinct_pairs = [false; NUM_ECOSYSTEMS];
    for i in 0..NUM_ECOSYSTEMS {
        let mut unique = true;
        for j in 0..NUM_ECOSYSTEMS {
            if i != j && (eco_means[i] - eco_means[j]).abs() < 5.0 {
                unique = false;
                break;
            }
        }
        distinct_pairs[i] = unique;
    }
    let eco_distinct_count = distinct_pairs.iter().filter(|&&x| x).count();

    CrnAnalysis {
        policy_summary,
        hypotheses,
        pol1_x_pol2_interaction_cover: inter_mean,
        pol1_x_pol2_interaction_se: inter_se,
        placebo_t_stat,
        placebo_significant,
        eco_distinct_count,
        vacuous_flags,
    }
}
