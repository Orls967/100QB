//! Statistik CRN 9 kebijakan, evaluasi hipotesis H1–H3, interaksi POL_1 x POL_2,
//! kontrol plasebo, deteksi hampa (SIM-08), dan evaluasi dinamis 15 kriteria.

use crate::audit::AuditSummary;
use crate::model::ScenarioResult;
use crate::pairs::EXPECTED_PAIRS;
use crate::registry::{NUM_ENTITIES, NUM_ROLES};
use crate::scenarios::{NUM_POLICIES, TOTAL_SCENARIOS, TOTAL_TICKS};
use crate::stages::NUM_STAGES;

#[derive(Clone, Debug)]
pub struct PolicyCrnSummary {
    pub policy: u8,
    pub count: usize,
    pub admitted_mean: f64,
    pub turned_away_mean: f64,
    pub peak_crowd_mean: f64,
    pub hotspot_impact_mean: f64,
    pub secondary_impact_mean: f64,
    pub habitat_recovery_mean: f64,
    pub parking_overflow_mean: f64,
    pub local_gap_mean: f64,
    pub peak_crowd_se: f64,
}

#[derive(Clone, Debug)]
pub struct HypothesisReport {
    pub id: &'static str,
    pub supported: bool,
    pub vacuous: bool,
    pub t_a: f64,
    pub t_b: f64,
    pub d_a: f64,
    pub d_b: f64,
    pub effect_a_pct: f64,
    pub effect_b_pct: f64,
    pub se_min: f64,
}

#[derive(Clone, Debug)]
pub struct CriterionEval {
    pub id: &'static str,
    pub status: &'static str,
    pub value: f64,
    pub threshold: f64,
    pub note: String,
}

fn paired_t_d(diffs: &[f64]) -> (f64, f64, f64, f64) {
    let n = diffs.len();
    if n < 2 {
        return (0.0, 0.0, 0.0, 0.0);
    }
    let nf = n as f64;
    let mean = diffs.iter().sum::<f64>() / nf;
    let var = diffs
        .iter()
        .map(|&x| {
            let d = x - mean;
            d * d
        })
        .sum::<f64>()
        / ((n - 1) as f64);
    let sd = var.sqrt();
    let se = (sd / nf.sqrt()).max(1e-9);
    let t = mean / se;
    let cohen_d = if sd > 1e-12 { mean / sd } else { 0.0 };
    (mean, se, t, cohen_d)
}

pub fn summarize_policies(results: &[ScenarioResult]) -> Vec<PolicyCrnSummary> {
    let mut out = Vec::with_capacity(NUM_POLICIES);
    for pol in 0..NUM_POLICIES as u8 {
        let sub: Vec<&ScenarioResult> = results.iter().filter(|r| r.policy == pol).collect();
        let n = sub.len().max(1) as f64;
        let admitted_mean = sub.iter().map(|r| r.admitted_visitor_unit as f64).sum::<f64>() / n;
        let turned_away_mean = sub.iter().map(|r| r.turned_away_visitor_unit as f64).sum::<f64>() / n;
        let peak_crowd_mean = sub.iter().map(|r| r.peak_crowd_unit).sum::<f64>() / n;
        let hotspot_impact_mean = sub.iter().map(|r| r.hotspot_impact_unit).sum::<f64>() / n;
        let secondary_impact_mean = sub.iter().map(|r| r.secondary_impact_unit).sum::<f64>() / n;
        let habitat_recovery_mean = sub.iter().map(|r| r.habitat_recovery_unit as f64).sum::<f64>() / n;
        let parking_overflow_mean = sub.iter().map(|r| r.parking_overflow_unit).sum::<f64>() / n;
        let local_gap_mean = sub.iter().map(|r| r.local_income_gap_ratio).sum::<f64>() / n;

        let var_pc = sub
            .iter()
            .map(|r| {
                let d = r.peak_crowd_unit - peak_crowd_mean;
                d * d
            })
            .sum::<f64>()
            / (sub.len().saturating_sub(1).max(1) as f64);
        let peak_crowd_se = (var_pc.sqrt() / n.sqrt()).max(1e-7);

        out.push(PolicyCrnSummary {
            policy: pol,
            count: sub.len(),
            admitted_mean,
            turned_away_mean,
            peak_crowd_mean,
            hotspot_impact_mean,
            secondary_impact_mean,
            habitat_recovery_mean,
            parking_overflow_mean,
            local_gap_mean,
            peak_crowd_se,
        });
    }
    out
}

pub fn evaluate_hypotheses(results: &[ScenarioResult]) -> (Vec<HypothesisReport>, Vec<String>, f64) {
    let num_base = results.len() / NUM_POLICIES;
    let mut h1_da = Vec::new();
    let mut h1_db = Vec::new();
    let mut h1_base_a = 0.0;
    let mut h1_base_b = 0.0;
    let mut h1_cnt = 0usize;

    let mut h2_da = Vec::new();
    let mut h2_db = Vec::new();
    let mut h2_base_a = 0.0;
    let mut h2_base_b = 0.0;

    let mut h3_da = Vec::new();
    let mut h3_db = Vec::new();
    let mut h3_base_a = 0.0;
    let mut h3_base_b = 0.0;

    let mut inter_p0 = 0.0;
    let mut inter_p1 = 0.0;
    let mut inter_p2 = 0.0;
    let mut inter_p8 = 0.0;

    for b in 0..num_base {
        let base_idx = b * NUM_POLICIES;
        if base_idx + 8 >= results.len() {
            break;
        }
        let r0 = &results[base_idx];
        let r1 = &results[base_idx + 1];
        let r2 = &results[base_idx + 2];
        let r3 = &results[base_idx + 3];
        let r5 = &results[base_idx + 5];
        let r8 = &results[base_idx + 8];

        // H1: pada D1, POL_1 menurunkan peak_crowd >= 5% & menaikkan turned_away >= 3%
        if r0.disruption == "D1_FestivalPeak" || num_base <= 64 {
            h1_da.push(r0.peak_crowd_unit - r1.peak_crowd_unit);
            h1_db.push((r1.turned_away_visitor_unit - r0.turned_away_visitor_unit) as f64);
            h1_base_a += r0.peak_crowd_unit;
            h1_base_b += r0.turned_away_visitor_unit as f64;
            h1_cnt += 1;
        }

        // H2: POL_3 menurunkan hotspot_impact >= 5% & menaikkan secondary_impact >= 3%
        h2_da.push(r0.hotspot_impact_unit - r3.hotspot_impact_unit);
        h2_db.push(r3.secondary_impact_unit - r0.secondary_impact_unit);
        h2_base_a += r0.hotspot_impact_unit;
        h2_base_b += r0.secondary_impact_unit;

        // H3: POL_5 menaikkan habitat_recovery >= 5% & menurunkan admitted >= 3%
        h3_da.push((r5.habitat_recovery_unit - r0.habitat_recovery_unit) as f64);
        h3_db.push((r0.admitted_visitor_unit - r5.admitted_visitor_unit) as f64);
        h3_base_a += r0.habitat_recovery_unit as f64;
        h3_base_b += r0.admitted_visitor_unit as f64;

        inter_p0 += r0.peak_crowd_unit;
        inter_p1 += r1.peak_crowd_unit;
        inter_p2 += r2.peak_crowd_unit;
        inter_p8 += r8.peak_crowd_unit;
    }

    let mut vacuous_flags = Vec::new();
    let mut reports = Vec::new();

    let mut build_hyp = |id: &'static str,
                         da: &[f64],
                         db: &[f64],
                         base_a: f64,
                         base_b: f64,
                         cnt: usize|
     -> HypothesisReport {
        let (ma, sea, ta, coh_a) = paired_t_d(da);
        let (mb, seb, tb, coh_b) = paired_t_d(db);
        let nf = cnt.max(1) as f64;
        let eff_a = if base_a > 1e-9 { (ma * nf / base_a) * 100.0 } else { 0.0 };
        let eff_b = if base_b > 1e-9 { (mb * nf / base_b) * 100.0 } else { 0.0 };
        let se_min = sea.min(seb);
        let is_vac = ta.abs() > 1000.0 || tb.abs() > 1000.0 || coh_a.abs() > 50.0 || coh_b.abs() > 50.0 || se_min < 1e-6;
        if is_vac {
            vacuous_flags.push(format!("{id}: ta={ta:.2} tb={tb:.2} da={coh_a:.2} db={coh_b:.2} se_min={se_min:.2e}"));
        }
        let supported = !is_vac && eff_a >= 5.0 && eff_b >= 3.0 && ta >= 3.0 && tb >= 3.0;
        HypothesisReport {
            id,
            supported,
            vacuous: is_vac,
            t_a: ta,
            t_b: tb,
            d_a: coh_a,
            d_b: coh_b,
            effect_a_pct: eff_a,
            effect_b_pct: eff_b,
            se_min,
        }
    };

    reports.push(build_hyp("H1_POL1_QuotaCrowdTurnaway", &h1_da, &h1_db, h1_base_a, h1_base_b, h1_cnt));
    reports.push(build_hyp("H2_POL3_DispersalSpillover", &h2_da, &h2_db, h2_base_a, h2_base_b, num_base));
    reports.push(build_hyp("H3_POL5_RotationVisits", &h3_da, &h3_db, h3_base_a, h3_base_b, num_base));

    let nf_all = num_base.max(1) as f64;
    let interaction_non_additivity = ((inter_p8 - inter_p0) - ((inter_p1 - inter_p0) + (inter_p2 - inter_p0))) / nf_all;

    (reports, vacuous_flags, interaction_non_additivity)
}

pub fn summarize_disruptions(results: &[ScenarioResult]) -> Vec<(&'static str, usize, f64, f64)> {
    let mut out = Vec::with_capacity(crate::scenarios::NUM_DISRUPTIONS);
    for d in 0..crate::scenarios::NUM_DISRUPTIONS {
        let code = crate::scenarios::Disruption::from_idx(d).code();
        let mut cnt = 0usize;
        let mut crowd_sum = 0.0;
        let mut imp_sum = 0.0;
        for r in results {
            if r.disruption == code {
                cnt += 1;
                crowd_sum += r.peak_crowd_unit;
                imp_sum += r.hotspot_impact_unit;
            }
        }
        let denom = cnt.max(1) as f64;
        out.push((code, cnt, crowd_sum / denom, imp_sum / denom));
    }
    out
}

pub fn compute_capacity_sensitivity(results: &[ScenarioResult]) -> [f64; 4] {
    let mut sums = [0.0; 4];
    let mut cnts = [0usize; 4];
    for r in results {
        let idx = (r.cap_level as usize).min(3);
        sums[idx] += r.peak_crowd_unit;
        cnts[idx] += 1;
    }
    for idx in 0..4 {
        if cnts[idx] > 0 {
            sums[idx] /= cnts[idx] as f64;
        }
    }
    sums
}

pub fn compute_env_sensitivity(results: &[ScenarioResult]) -> [f64; 5] {
    let mut sums = [0.0; 5];
    let mut cnts = [0usize; 5];
    for r in results {
        let idx = (r.env_regime as usize).min(4);
        sums[idx] += r.hotspot_impact_unit;
        cnts[idx] += 1;
    }
    for idx in 0..5 {
        if cnts[idx] > 0 {
            sums[idx] /= cnts[idx] as f64;
        }
    }
    sums
}

pub fn compute_rule_sensitivity(results: &[ScenarioResult]) -> [f64; 6] {
    let mut sums = [0.0; 6];
    let mut cnts = [0usize; 6];
    for r in results {
        for k in 0..6 {
            if r.rule == crate::scenarios::OperatingRule::from_idx(k).code() {
                sums[k] += r.peak_crowd_unit;
                cnts[k] += 1;
                break;
            }
        }
    }
    for k in 0..6 {
        if cnts[k] > 0 {
            sums[k] /= cnts[k] as f64;
        }
    }
    sums
}

pub fn compute_visitor_regime_sensitivity(results: &[ScenarioResult]) -> [f64; 9] {
    let mut sums = [0.0; 9];
    let mut cnts = [0usize; 9];
    for r in results {
        let idx = (r.visitor_regime as usize).min(8);
        sums[idx] += r.admitted_visitor_unit as f64;
        cnts[idx] += 1;
    }
    for idx in 0..9 {
        if cnts[idx] > 0 {
            sums[idx] /= cnts[idx] as f64;
        }
    }
    sums
}

pub fn compute_policy_crowd_spread(pols: &[PolicyCrnSummary]) -> f64 {
    if pols.is_empty() {
        return 0.0;
    }
    let mut mn = pols[0].peak_crowd_mean;
    let mut mx = pols[0].peak_crowd_mean;
    for p in pols {
        mn = mn.min(p.peak_crowd_mean);
        mx = mx.max(p.peak_crowd_mean);
    }
    mx - mn
}

#[allow(clippy::too_many_arguments)]
pub fn evaluate_criteria(
    scenarios_run: usize,
    min_role_cov: u16,
    observed_pairs_ok: bool,
    missing_pairs_total: u64,
    self_pairs_total: u64,
    audit: &AuditSummary,
    eco_diff_ok: bool,
    run1_hash: &str,
    run2_hash: &str,
    small_hash: &str,
    worker_parity_ok: bool,
    svg_count: usize,
    svg_chart_types: usize,
    svg_max_bytes: usize,
    svg_unique_hashes: usize,
    manifest_entries: usize,
    vacuous_flags: &[String],
    policy_summary: &[PolicyCrnSummary],
    hypotheses: &[HypothesisReport],
    archive_verified: bool,
    spec_lock_hash: &str,
    logic_lines_total: usize,
    logic_lines_non_catalog: usize,
) -> Vec<CriterionEval> {
    let mut out = Vec::with_capacity(15);

    let c01_ok = scenarios_run == TOTAL_SCENARIOS
        && NUM_ENTITIES == 1020
        && NUM_ROLES == 330
        && TOTAL_TICKS == 630
        && NUM_STAGES == 165;
    out.push(CriterionEval {
        id: "C01_DimensionsExact",
        status: if c01_ok { "tercapai" } else { "belum tercapai" },
        value: scenarios_run as f64,
        threshold: TOTAL_SCENARIOS as f64,
        note: format!("entitas={NUM_ENTITIES}, peran={NUM_ROLES}, tahap={NUM_STAGES}, skenario={scenarios_run}"),
    });

    out.push(CriterionEval {
        id: "C02_RoleCoverageAndAssignment",
        status: if min_role_cov >= 3 { "tercapai" } else { "belum tercapai" },
        value: min_role_cov as f64,
        threshold: 3.0,
        note: format!("min_entitas_per_peran={min_role_cov}"),
    });

    let c03_ok = observed_pairs_ok && missing_pairs_total == 0 && self_pairs_total == 0;
    out.push(CriterionEval {
        id: "C03_AllPairsAudit",
        status: if c03_ok { "tercapai" } else { "belum tercapai" },
        value: EXPECTED_PAIRS as f64,
        threshold: EXPECTED_PAIRS as f64,
        note: format!("missing_pairs={missing_pairs_total}, self_pairs={self_pairs_total}"),
    });

    let c04_ok = audit.ref_trace_rows == TOTAL_TICKS && audit.sentinel_trace_rows > 0;
    out.push(CriterionEval {
        id: "C04_ReferenceTraceValid",
        status: if c04_ok { "tercapai" } else { "belum tercapai" },
        value: audit.ref_trace_rows as f64,
        threshold: TOTAL_TICKS as f64,
        note: format!("ref_rows={}, sentinel_rows={}", audit.ref_trace_rows, audit.sentinel_trace_rows),
    });

    out.push(CriterionEval {
        id: "C05_IndependentLedgersZeroResidual",
        status: if audit.max_ledger_residual == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.max_ledger_residual as f64,
        threshold: 0.0,
        note: format!("max_residual={}", audit.max_ledger_residual),
    });

    out.push(CriterionEval {
        id: "C06_FiniteAndBoundedMetrics",
        status: if audit.non_finite_count == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.non_finite_count as f64,
        threshold: 0.0,
        note: format!("non_finite={}", audit.non_finite_count),
    });

    out.push(CriterionEval {
        id: "C07_HandComputedFixtures",
        status: if audit.hand_fixtures_ok { "tercapai" } else { "belum tercapai" },
        value: if audit.hand_fixtures_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("hand_fixtures_ok={}", audit.hand_fixtures_ok),
    });

    out.push(CriterionEval {
        id: "C08_EcosystemControlSubstantiveDiff",
        status: if eco_diff_ok { "tercapai" } else { "belum tercapai" },
        value: if eco_diff_ok { 30.0 } else { 0.0 },
        threshold: 30.0,
        note: "30 ekosistem benchmark kontrol berbeda substantif".to_string(),
    });

    let c09_ok = !run1_hash.is_empty() && run1_hash == run2_hash && !small_hash.is_empty() && worker_parity_ok;
    out.push(CriterionEval {
        id: "C09_DeterminismAndWorkerParity",
        status: if c09_ok { "tercapai" } else { "sebagian" },
        value: if c09_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("run1==run2={}, worker_parity_ok={worker_parity_ok}", run1_hash == run2_hash),
    });

    let c10_ok = scenarios_run == TOTAL_SCENARIOS
        && svg_count >= 32775
        && svg_chart_types >= 6
        && svg_max_bytes <= 15360
        && svg_unique_hashes == svg_count
        && manifest_entries >= 527350;
    out.push(CriterionEval {
        id: "C10_Tier11e15Volumes5x",
        status: if c10_ok { "tercapai" } else { "sebagian" },
        value: manifest_entries as f64,
        threshold: 527350.0,
        note: format!("svg={svg_count} (types={svg_chart_types}, max_b={svg_max_bytes}), manifest_entries={manifest_entries}"),
    });

    out.push(CriterionEval {
        id: "C11_NoConstantMetricColumns",
        status: if audit.constant_columns == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.constant_columns as f64,
        threshold: 0.0,
        note: format!("constant_columns={}", audit.constant_columns),
    });

    out.push(CriterionEval {
        id: "C12_AntiVacuousAudit",
        status: if vacuous_flags.is_empty() { "tercapai" } else { "hampa" },
        value: vacuous_flags.len() as f64,
        threshold: 0.0,
        note: if vacuous_flags.is_empty() {
            "0 flag hampa".to_string()
        } else {
            vacuous_flags.join("; ")
        },
    });

    let any_vac = !vacuous_flags.is_empty() || hypotheses.iter().any(|h| h.vacuous);
    let all_se_ok = policy_summary.iter().all(|p| p.peak_crowd_se >= 1e-6);
    let c13_status = if any_vac {
        "hampa"
    } else if policy_summary.len() == NUM_POLICIES && all_se_ok {
        "tercapai"
    } else {
        "belum tercapai"
    };
    let supported_cnt = hypotheses.iter().filter(|h| h.supported).count();
    out.push(CriterionEval {
        id: "C13_CRNAndHypotheses",
        status: c13_status,
        value: supported_cnt as f64,
        threshold: 3.0,
        note: format!("policies={}, hyp_didukung={supported_cnt}/3, all_se_ok={all_se_ok}", policy_summary.len()),
    });

    let c14_ok = archive_verified && spec_lock_hash.len() == 64;
    out.push(CriterionEval {
        id: "C14_ArchiveAndSpecLockIntegrity",
        status: if c14_ok { "tercapai" } else { "sebagian" },
        value: if c14_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("archive_verified={archive_verified}, spec_len={}", spec_lock_hash.len()),
    });

    let c15_ok = logic_lines_total >= 13875 && logic_lines_non_catalog >= 2775;
    out.push(CriterionEval {
        id: "C15_RustPortabilityAndTheory5x",
        status: if c15_ok { "tercapai" } else { "belum tercapai" },
        value: logic_lines_total as f64,
        threshold: 13875.0,
        note: format!("logic_lines_total={logic_lines_total}, non_catalog={logic_lines_non_catalog}"),
    });

    out
}
