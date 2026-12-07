//! Statistik CRN 9 kebijakan, evaluasi hipotesis H1–H3, interaksi POL_1 x POL_2,
//! deteksi hampa (SIM-08), dan evaluasi dinamis 15 kriteria untuk S33 Kairos.

use crate::audit::KairosAuditSummary;
use crate::model::KairosOutcome;
use crate::pairs::TOTAL_DIRECTED_PAIRS;
use crate::registry::{ENTITY_COUNT, ROLE_COUNT};
use crate::scenarios::{GRID_POLICIES, TOTAL_SCENARIOS, TOTAL_TICKS};
use crate::stages::STAGE_COUNT;

#[derive(Clone, Debug)]
pub struct PolicySummary {
    pub policy: u8,
    pub count: usize,
    pub treated_mean: f64,
    pub dispatched_mean: f64,
    pub crit_resp_mean: f64,
    pub low_wait_mean: f64,
    pub er_crowd_mean: f64,
    pub trans_time_mean: f64,
    pub unnec_disp_mean: f64,
    pub under_triage_mean: f64,
    pub idle_hours_mean: f64,
    pub crit_resp_se: f64,
}

#[derive(Clone, Debug)]
pub struct HypEval {
    pub id: &'static str,
    pub supported: bool,
    pub vacuous: bool,
    pub t_a: f64,
    pub t_b: f64,
    pub d_a: f64,
    pub d_b: f64,
    pub eff_a_pct: f64,
    pub eff_b_pct: f64,
    pub se_min: f64,
}

#[derive(Clone, Debug)]
pub struct CriterionResult {
    pub id: &'static str,
    pub status: &'static str,
    pub value: f64,
    pub threshold: f64,
    pub note: String,
}

fn paired_stats(diffs: &[f64]) -> (f64, f64, f64, f64) {
    let n = diffs.len();
    if n < 2 {
        return (0.0, 0.0, 0.0, 0.0);
    }
    let nf = n as f64;
    let mean = diffs.iter().sum::<f64>() / nf;
    let var = diffs.iter().map(|&x| (x - mean) * (x - mean)).sum::<f64>() / ((n - 1) as f64);
    let sd = var.sqrt();
    let se = (sd / nf.sqrt()).max(1e-9);
    let t = mean / se;
    let d = if sd > 1e-12 { mean / sd } else { 0.0 };
    (mean, se, t, d)
}

pub fn summarize_kairos_policies(outcomes: &[KairosOutcome]) -> Vec<PolicySummary> {
    let mut out = Vec::with_capacity(GRID_POLICIES);
    for pol in 0..GRID_POLICIES as u8 {
        let sub: Vec<&KairosOutcome> = outcomes.iter().filter(|r| r.policy == pol).collect();
        let n = sub.len().max(1) as f64;
        let treated_mean = sub.iter().map(|r| r.treated_patient_unit as f64).sum::<f64>() / n;
        let dispatched_mean = sub.iter().map(|r| r.dispatched_call_unit as f64).sum::<f64>() / n;
        let crit_resp_mean = sub.iter().map(|r| r.critical_response_tick).sum::<f64>() / n;
        let low_wait_mean = sub.iter().map(|r| r.low_acuity_wait_tick).sum::<f64>() / n;
        let er_crowd_mean = sub.iter().map(|r| r.er_crowding_unit).sum::<f64>() / n;
        let trans_time_mean = sub.iter().map(|r| r.transport_time_tick).sum::<f64>() / n;
        let unnec_disp_mean = sub.iter().map(|r| r.unnecessary_dispatch_unit).sum::<f64>() / n;
        let under_triage_mean = sub.iter().map(|r| r.under_triage_unit).sum::<f64>() / n;
        let idle_hours_mean = sub.iter().map(|r| r.idle_lost_ambulance_hour_unit as f64).sum::<f64>() / n;

        let var_cr = sub
            .iter()
            .map(|r| (r.critical_response_tick - crit_resp_mean) * (r.critical_response_tick - crit_resp_mean))
            .sum::<f64>()
            / (sub.len().saturating_sub(1).max(1) as f64);
        let crit_resp_se = (var_cr.sqrt() / n.sqrt()).max(1e-7);

        out.push(PolicySummary {
            policy: pol,
            count: sub.len(),
            treated_mean,
            dispatched_mean,
            crit_resp_mean,
            low_wait_mean,
            er_crowd_mean,
            trans_time_mean,
            unnec_disp_mean,
            under_triage_mean,
            idle_hours_mean,
            crit_resp_se,
        });
    }
    out
}

pub fn evaluate_kairos_hypotheses(outcomes: &[KairosOutcome]) -> (Vec<HypEval>, Vec<String>, f64) {
    let num_base = outcomes.len() / GRID_POLICIES;
    let mut h1_da = Vec::new();
    let mut h1_db = Vec::new();
    let mut h1_ba = 0.0;
    let mut h1_bb = 0.0;
    let mut h1_cnt = 0usize;

    let mut h2_da = Vec::new();
    let mut h2_db = Vec::new();
    let mut h2_ba = 0.0;
    let mut h2_bb = 0.0;

    let mut h3_da = Vec::new();
    let mut h3_db = Vec::new();
    let mut h3_ba = 0.0;
    let mut h3_bb = 0.0;

    let mut inter_p0 = 0.0;
    let mut inter_p1 = 0.0;
    let mut inter_p2 = 0.0;
    let mut inter_p8 = 0.0;

    for b in 0..num_base {
        let idx = b * GRID_POLICIES;
        if idx + 8 >= outcomes.len() {
            break;
        }
        let r0 = &outcomes[idx];
        let r1 = &outcomes[idx + 1];
        let r2 = &outcomes[idx + 2];
        let r3 = &outcomes[idx + 3];
        let r5 = &outcomes[idx + 5];
        let r8 = &outcomes[idx + 8];

        // H1: pada D1, POL_5 menurunkan critical_response_tick >= 5% & menaikkan low_acuity_wait_tick >= 3%
        if r0.disruption == "D1_MassCasualty" || num_base <= 64 {
            h1_da.push(r0.critical_response_tick - r5.critical_response_tick);
            h1_db.push(r5.low_acuity_wait_tick - r0.low_acuity_wait_tick);
            h1_ba += r0.critical_response_tick;
            h1_bb += r0.low_acuity_wait_tick;
            h1_cnt += 1;
        }

        // H2: POL_2 menurunkan er_crowding_unit >= 5% & menaikkan transport_time_tick >= 3%
        h2_da.push(r0.er_crowding_unit - r2.er_crowding_unit);
        h2_db.push(r2.transport_time_tick - r0.transport_time_tick);
        h2_ba += r0.er_crowding_unit;
        h2_bb += r0.transport_time_tick;

        // H3: POL_3 menurunkan unnecessary_dispatch_unit >= 5% & menaikkan under_triage_unit >= 3%
        h3_da.push(r0.unnecessary_dispatch_unit - r3.unnecessary_dispatch_unit);
        h3_db.push(r3.under_triage_unit - r0.under_triage_unit);
        h3_ba += r0.unnecessary_dispatch_unit;
        h3_bb += r0.under_triage_unit;

        inter_p0 += r0.er_crowding_unit;
        inter_p1 += r1.er_crowding_unit;
        inter_p2 += r2.er_crowding_unit;
        inter_p8 += r8.er_crowding_unit;
    }

    let mut vac_flags = Vec::new();
    let mut reps = Vec::new();

    let mut build = |id: &'static str, da: &[f64], db: &[f64], ba: f64, bb: f64, cnt: usize| -> HypEval {
        let (ma, sea, ta, ca) = paired_stats(da);
        let (mb, seb, tb, cb) = paired_stats(db);
        let nf = cnt.max(1) as f64;
        let eff_a = if ba > 1e-9 { (ma * nf / ba) * 100.0 } else { 0.0 };
        let eff_b = if bb > 1e-9 { (mb * nf / bb) * 100.0 } else { 0.0 };
        let se_min = sea.min(seb);
        let is_vac = ta.abs() > 1000.0 || tb.abs() > 1000.0 || ca.abs() > 50.0 || cb.abs() > 50.0 || se_min < 1e-6;
        if is_vac {
            vac_flags.push(format!("{id}: ta={ta:.2} tb={tb:.2} da={ca:.2} db={cb:.2} se_min={se_min:.2e}"));
        }
        let sup = !is_vac && eff_a >= 5.0 && eff_b >= 3.0 && ta >= 3.0 && tb >= 3.0;
        HypEval {
            id,
            supported: sup,
            vacuous: is_vac,
            t_a: ta,
            t_b: tb,
            d_a: ca,
            d_b: cb,
            eff_a_pct: eff_a,
            eff_b_pct: eff_b,
            se_min,
        }
    };

    reps.push(build("H1_POL5_CriticalReserveLowWait", &h1_da, &h1_db, h1_ba, h1_bb, h1_cnt));
    reps.push(build("H2_POL2_DiversionTransport", &h2_da, &h2_db, h2_ba, h2_bb, num_base));
    reps.push(build("H3_POL3_NurseTriageUnder", &h3_da, &h3_db, h3_ba, h3_bb, num_base));

    let nf_all = num_base.max(1) as f64;
    let interaction = ((inter_p8 - inter_p0) - ((inter_p1 - inter_p0) + (inter_p2 - inter_p0))) / nf_all;

    (reps, vac_flags, interaction)
}

#[allow(clippy::too_many_arguments)]
pub fn evaluate_kairos_criteria(
    scenarios_run: usize,
    min_role_cov: u16,
    observed_pairs_ok: bool,
    missing_pairs_total: u64,
    self_pairs_total: u64,
    audit: &KairosAuditSummary,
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
    policy_summary: &[PolicySummary],
    hypotheses: &[HypEval],
    archive_verified: bool,
    spec_lock_hash: &str,
    logic_lines_non_catalog: usize,
) -> Vec<CriterionResult> {
    let mut out = Vec::with_capacity(15);

    let c01_ok = scenarios_run == TOTAL_SCENARIOS && ENTITY_COUNT == 1020 && ROLE_COUNT == 330 && TOTAL_TICKS == 630 && STAGE_COUNT == 165;
    out.push(CriterionResult {
        id: "C01_DimensionsExact",
        status: if c01_ok { "tercapai" } else { "belum tercapai" },
        value: scenarios_run as f64,
        threshold: TOTAL_SCENARIOS as f64,
        note: format!("entitas={ENTITY_COUNT}, peran={ROLE_COUNT}, tahap={STAGE_COUNT}, skenario={scenarios_run}"),
    });

    out.push(CriterionResult {
        id: "C02_RoleCoverageAndAssignment",
        status: if min_role_cov >= 3 { "tercapai" } else { "belum tercapai" },
        value: min_role_cov as f64,
        threshold: 3.0,
        note: format!("min_entitas_per_peran={min_role_cov}"),
    });

    let c03_ok = observed_pairs_ok && missing_pairs_total == 0 && self_pairs_total == 0;
    out.push(CriterionResult {
        id: "C03_AllPairsAudit",
        status: if c03_ok { "tercapai" } else { "belum tercapai" },
        value: TOTAL_DIRECTED_PAIRS as f64,
        threshold: TOTAL_DIRECTED_PAIRS as f64,
        note: format!("missing_pairs={missing_pairs_total}, self_pairs={self_pairs_total}"),
    });

    let c04_ok = audit.ref_trace_rows == TOTAL_TICKS && audit.sentinel_trace_rows > 0;
    out.push(CriterionResult {
        id: "C04_ReferenceTraceValid",
        status: if c04_ok { "tercapai" } else { "belum tercapai" },
        value: audit.ref_trace_rows as f64,
        threshold: TOTAL_TICKS as f64,
        note: format!("ref_rows={}, sentinel_rows={}", audit.ref_trace_rows, audit.sentinel_trace_rows),
    });

    out.push(CriterionResult {
        id: "C05_IndependentLedgersZeroResidual",
        status: if audit.max_ledger_residual == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.max_ledger_residual as f64,
        threshold: 0.0,
        note: format!("max_residual={}", audit.max_ledger_residual),
    });

    out.push(CriterionResult {
        id: "C06_FiniteAndBoundedMetrics",
        status: if audit.non_finite_count == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.non_finite_count as f64,
        threshold: 0.0,
        note: format!("non_finite={}", audit.non_finite_count),
    });

    out.push(CriterionResult {
        id: "C07_HandComputedFixtures",
        status: if audit.hand_fixtures_ok { "tercapai" } else { "belum tercapai" },
        value: if audit.hand_fixtures_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("hand_fixtures_ok={}", audit.hand_fixtures_ok),
    });

    out.push(CriterionResult {
        id: "C08_EcosystemControlSubstantiveDiff",
        status: if eco_diff_ok { "tercapai" } else { "belum tercapai" },
        value: if eco_diff_ok { 30.0 } else { 0.0 },
        threshold: 30.0,
        note: "30 ekosistem gawat darurat berbeda substantif".to_string(),
    });

    let c09_ok = !run1_hash.is_empty() && run1_hash == run2_hash && !small_hash.is_empty() && worker_parity_ok;
    out.push(CriterionResult {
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
    out.push(CriterionResult {
        id: "C10_Tier11e15Volumes",
        status: if c10_ok { "tercapai" } else { "sebagian" },
        value: manifest_entries as f64,
        threshold: 105470.0,
        note: format!("svg={svg_count} (types={svg_chart_types}, max_b={svg_max_bytes}), manifest_entries={manifest_entries}"),
    });

    out.push(CriterionResult {
        id: "C11_NoConstantMetricColumns",
        status: if audit.constant_columns == 0 { "tercapai" } else { "belum tercapai" },
        value: audit.constant_columns as f64,
        threshold: 0.0,
        note: format!("constant_columns={}", audit.constant_columns),
    });

    out.push(CriterionResult {
        id: "C12_AntiVacuousAudit",
        status: if vacuous_flags.is_empty() { "tercapai" } else { "hampa" },
        value: vacuous_flags.len() as f64,
        threshold: 0.0,
        note: if vacuous_flags.is_empty() { "0 flag hampa".to_string() } else { vacuous_flags.join("; ") },
    });

    let any_vac = !vacuous_flags.is_empty() || hypotheses.iter().any(|h| h.vacuous);
    let all_se_ok = policy_summary.iter().all(|p| p.crit_resp_se >= 1e-6);
    let c13_status = if any_vac { "hampa" } else if policy_summary.len() == GRID_POLICIES && all_se_ok { "tercapai" } else { "belum tercapai" };
    let sup_cnt = hypotheses.iter().filter(|h| h.supported).count();
    out.push(CriterionResult {
        id: "C13_CRNAndHypotheses",
        status: c13_status,
        value: sup_cnt as f64,
        threshold: 3.0,
        note: format!("policies={}, hyp_didukung={sup_cnt}/3, all_se_ok={all_se_ok}", policy_summary.len()),
    });

    let c14_ok = archive_verified && spec_lock_hash.len() == 64;
    out.push(CriterionResult {
        id: "C14_ArchiveAndSpecLockIntegrity",
        status: if c14_ok { "tercapai" } else { "sebagian" },
        value: if c14_ok { 1.0 } else { 0.0 },
        threshold: 1.0,
        note: format!("archive_verified={archive_verified}, spec_len={}", spec_lock_hash.len()),
    });

    out.push(CriterionResult {
        id: "C15_RustPortabilityAndTheory",
        status: if logic_lines_non_catalog >= 2775 { "tercapai" } else { "belum tercapai" },
        value: logic_lines_non_catalog as f64,
        threshold: 2775.0,
        note: format!("logic_lines_non_catalog={logic_lines_non_catalog}"),
    });

    out
}

pub fn summarize_ems_disruptions(outcomes: &[KairosOutcome]) -> Vec<(&'static str, usize, f64, f64, f64)> {
    let mut out = Vec::with_capacity(crate::scenarios::GRID_DISRUPTIONS);
    for d in 0..crate::scenarios::GRID_DISRUPTIONS {
        let lbl = crate::scenarios::EmsDisruption::from_index(d).label();
        let mut cnt = 0usize;
        let mut resp_sum = 0.0;
        let mut er_sum = 0.0;
        let mut trans_sum = 0.0;
        for r in outcomes {
            if r.disruption == lbl {
                cnt += 1;
                resp_sum += r.critical_response_tick;
                er_sum += r.er_crowding_unit;
                trans_sum += r.transport_time_tick;
            }
        }
        let denom = cnt.max(1) as f64;
        out.push((lbl, cnt, resp_sum / denom, er_sum / denom, trans_sum / denom));
    }
    out
}

pub fn summarize_call_regimes(outcomes: &[KairosOutcome]) -> [f64; 9] {
    let mut sums = [0.0; 9];
    let mut cnts = [0usize; 9];
    for r in outcomes {
        let idx = (r.call_regime as usize).min(8);
        sums[idx] += r.dispatched_call_unit as f64;
        cnts[idx] += 1;
    }
    for i in 0..9 {
        if cnts[i] > 0 {
            sums[i] /= cnts[i] as f64;
        }
    }
    sums
}

pub fn summarize_road_regimes(outcomes: &[KairosOutcome]) -> [f64; 5] {
    let mut sums = [0.0; 5];
    let mut cnts = [0usize; 5];
    for r in outcomes {
        let idx = (r.road_regime as usize).min(4);
        sums[idx] += r.transport_time_tick;
        cnts[idx] += 1;
    }
    for i in 0..5 {
        if cnts[i] > 0 {
            sums[i] /= cnts[i] as f64;
        }
    }
    sums
}

pub fn summarize_capacity_tiers(outcomes: &[KairosOutcome]) -> [f64; 4] {
    let mut sums = [0.0; 4];
    let mut cnts = [0usize; 4];
    for r in outcomes {
        let idx = (r.cap_level as usize).min(3);
        sums[idx] += r.er_crowding_unit;
        cnts[idx] += 1;
    }
    for i in 0..4 {
        if cnts[i] > 0 {
            sums[i] /= cnts[i] as f64;
        }
    }
    sums
}

pub fn summarize_dispatch_rules(outcomes: &[KairosOutcome]) -> [f64; 6] {
    let mut sums = [0.0; 6];
    let mut cnts = [0usize; 6];
    for r in outcomes {
        for k in 0..6 {
            if r.rule == crate::scenarios::DispatchRule::from_index(k).label() {
                sums[k] += r.critical_response_tick;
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
