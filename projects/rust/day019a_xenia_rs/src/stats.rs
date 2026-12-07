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
    pub placed_mean: f64,
    pub employed_mean: f64,
    pub high_wait_mean: f64,
    pub low_wait_mean: f64,
    pub housing_wait_mean: f64,
    pub access_gap_mean: f64,
    pub language_progress_mean: f64,
    pub sponsor_burnout_mean: f64,
    pub housing_wait_se: f64,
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
        let placed_mean = sub.iter().map(|r| r.placed_household_unit as f64).sum::<f64>() / n;
        let employed_mean = sub.iter().map(|r| r.employed_household_unit as f64).sum::<f64>() / n;
        let high_wait_mean = sub.iter().map(|r| r.high_need_wait_tick).sum::<f64>() / n;
        let low_wait_mean = sub.iter().map(|r| r.low_need_wait_tick).sum::<f64>() / n;
        let housing_wait_mean = sub.iter().map(|r| r.housing_wait_tick).sum::<f64>() / n;
        let access_gap_mean = sub.iter().map(|r| r.service_access_gap_ratio).sum::<f64>() / n;
        let language_progress_mean = sub.iter().map(|r| r.language_progress_unit).sum::<f64>() / n;
        let sponsor_burnout_mean = sub.iter().map(|r| r.sponsor_burnout_unit).sum::<f64>() / n;

        let var_hw = sub
            .iter()
            .map(|r| {
                let d = r.housing_wait_tick - housing_wait_mean;
                d * d
            })
            .sum::<f64>()
            / (sub.len().saturating_sub(1).max(1) as f64);
        let housing_wait_se = (var_hw.sqrt() / n.sqrt()).max(1e-7);

        out.push(PolicyCrnSummary {
            policy: pol,
            count: sub.len(),
            placed_mean,
            employed_mean,
            high_wait_mean,
            low_wait_mean,
            housing_wait_mean,
            access_gap_mean,
            language_progress_mean,
            sponsor_burnout_mean,
            housing_wait_se,
        });
    }
    out
}

pub fn evaluate_hypotheses(results: &[ScenarioResult]) -> (Vec<HypothesisReport>, Vec<String>, f64) {
    // Kelompokkan pasangan CRN berdasarkan scenario_id / 9 (grid non-policy)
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

    let mut inter_p1 = 0.0;
    let mut inter_p2 = 0.0;
    let mut inter_p0 = 0.0;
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
        let r4 = &results[base_idx + 4];
        let r5 = &results[base_idx + 5];
        let r8 = &results[base_idx + 8];

        // H1 pada D1_ArrivalSurge (atau semua jika mode small)
        if r0.disruption == "D1_ArrivalSurge" || num_base <= 64 {
            h1_da.push(r0.high_need_wait_tick - r4.high_need_wait_tick); // target > 0 (turun >= 5%)
            h1_db.push(r4.low_need_wait_tick - r0.low_need_wait_tick); // target > 0 (naik >= 3%)
            h1_base_a += r0.high_need_wait_tick;
            h1_base_b += r0.low_need_wait_tick;
            h1_cnt += 1;
        }

        // H2: POL_5 menaikkan employed >= 5% & menurunkan language_progress >= 3%
        h2_da.push((r5.employed_household_unit - r0.employed_household_unit) as f64);
        h2_db.push(r0.language_progress_unit - r5.language_progress_unit);
        h2_base_a += r0.employed_household_unit as f64;
        h2_base_b += r0.language_progress_unit;

        // H3: POL_3 menurunkan housing_wait >= 5% & menaikkan access_gap >= 3%
        h3_da.push(r0.housing_wait_tick - r3.housing_wait_tick);
        h3_db.push(r3.service_access_gap_ratio - r0.service_access_gap_ratio);
        h3_base_a += r0.housing_wait_tick;
        h3_base_b += r0.service_access_gap_ratio;

        inter_p0 += r0.language_progress_unit;
        inter_p1 += r1.language_progress_unit;
        inter_p2 += r2.language_progress_unit;
        inter_p8 += r8.language_progress_unit;
    }

    let mut vacuous_flags = Vec::new();
    let mut reports = Vec::new();

    // Helper evaluasi satu hipotesis dua-komponen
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

    reports.push(build_hyp("H1_POL4_NeedWaitTradeoff", &h1_da, &h1_db, h1_base_a, h1_base_b, h1_cnt));
    reports.push(build_hyp("H2_POL5_JobLanguageTradeoff", &h2_da, &h2_db, h2_base_a, h2_base_b, num_base));
    reports.push(build_hyp("H3_POL3_DispersalAccess", &h3_da, &h3_db, h3_base_a, h3_base_b, num_base));

    let nf_all = num_base.max(1) as f64;
    let interaction_non_additivity = ((inter_p8 - inter_p0) - ((inter_p1 - inter_p0) + (inter_p2 - inter_p0))) / nf_all;

    (reports, vacuous_flags, interaction_non_additivity)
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
    small_release_hash: &str,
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

    let c09_ok = !run1_hash.is_empty() && run1_hash == run2_hash && !small_release_hash.is_empty() && worker_parity_ok;
    out.push(CriterionEval {
        id: "C09_DeterminismAndWorkerParity",
        status: if c09_ok { "tercapai" } else { "sebagian" },
        value: if c09_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("run1==run2={}, worker_parity_ok={worker_parity_ok}", run1_hash == run2_hash),
    });

    let c10_ok = scenarios_run == TOTAL_SCENARIOS
        && svg_count >= 6555
        && svg_chart_types >= 6
        && svg_max_bytes <= 15360
        && svg_unique_hashes == svg_count
        && manifest_entries >= 105470;
    out.push(CriterionEval {
        id: "C10_Tier11e15Volumes",
        status: if c10_ok { "tercapai" } else { "sebagian" },
        value: manifest_entries as f64,
        threshold: 105470.0,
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
    let all_se_ok = policy_summary.iter().all(|p| p.housing_wait_se >= 1e-6);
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

    let c15_ok = logic_lines_non_catalog >= 2775;
    out.push(CriterionEval {
        id: "C15_RustPortabilityAndTheory",
        status: if c15_ok { "tercapai" } else { "belum tercapai" },
        value: logic_lines_non_catalog as f64,
        threshold: 2775.0,
        note: format!("logic_lines_non_catalog={logic_lines_non_catalog}"),
    });

    out
}
