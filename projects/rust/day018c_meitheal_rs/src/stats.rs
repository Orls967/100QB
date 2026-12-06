use crate::model::ScenarioResult;
use crate::stock::{DisruptionProfile, PolicyId};

#[derive(Clone, Debug)]
pub struct PolicyCrnSummary {
    pub policy_id: usize,
    pub policy_name: &'static str,
    pub n: usize,
    pub mean_filled_rx: f64,
    pub mean_unfilled_rx: f64,
    pub mean_expired_stock: f64,
    pub mean_shortage_dur: f64,
    pub mean_emergency_prem: f64,
    pub mean_transfer_hand: f64,
    pub se_unfilled_rx: f64,
    pub ci95_low: f64,
    pub ci95_high: f64,
    pub t_stat_vs_control: f64,
    pub cohens_d: f64,
    pub vacuous: bool,
}

#[derive(Clone, Debug)]
pub struct HypothesisEval {
    pub id: &'static str,
    pub description: &'static str,
    pub passed: bool,
    pub metric_a_pct: f64,
    pub metric_b_pct: f64,
    pub falsifier: &'static str,
}

#[derive(Clone, Debug)]
pub struct InteractionEval {
    pub name: &'static str,
    pub pol1_effect: f64,
    pub pol2_effect: f64,
    pub pol8_effect: f64,
    pub expected_additive: f64,
    pub interaction_gap: f64,
}

#[derive(Clone, Debug)]
pub struct PlaceboEval {
    pub mean_diff: f64,
    pub se: f64,
    pub t_stat: f64,
    pub significant: bool,
    pub zero_label_bitwise_equal: bool,
}

pub const POLICY_NAMES: [&str; PolicyId::COUNT] = [
    "POL_0_Control",
    "POL_1_LargerSafetyStock",
    "POL_2_SecondSupplier",
    "POL_3_EmergencyFastTrack",
    "POL_4_InterStoreTransfer",
    "POL_5_FefoRedistribution",
    "POL_6_SubstitutionProtocol",
    "POL_7_ForecastOrdering",
    "POL_8_ComboSafetySecond",
];

pub fn compute_policy_crn(results: &[ScenarioResult]) -> (Vec<PolicyCrnSummary>, Vec<String>) {
    let np = PolicyId::COUNT;
    let mut counts = vec![0usize; np];
    let mut sum_fill = vec![0.0f64; np];
    let mut sum_unfill = vec![0.0f64; np];
    let mut sum_exp = vec![0.0f64; np];
    let mut sum_short = vec![0.0f64; np];
    let mut sum_prem = vec![0.0f64; np];
    let mut sum_hand = vec![0.0f64; np];

    for r in results {
        let p = r.policy;
        counts[p] += 1;
        sum_fill[p] += r.filled_prescription_unit as f64;
        sum_unfill[p] += r.unfilled_prescription_unit as f64;
        sum_exp[p] += r.expired_stock_unit as f64;
        sum_short[p] += r.shortage_duration_tick as f64;
        sum_prem[p] += r.emergency_premium_credit_unit as f64;
        sum_hand[p] += r.transfer_handling_unit as f64;
    }

    let mut diff_sum = vec![0.0f64; np];
    let mut diff_sq = vec![0.0f64; np];
    let mut diff_n = vec![0usize; np];

    let mut i = 0usize;
    while i + np <= results.len() {
        let ctrl = results[i].unfilled_prescription_unit as f64;
        for p in 0..np {
            let d = (results[i + p].unfilled_prescription_unit as f64) - ctrl;
            diff_sum[p] += d;
            diff_sq[p] += d * d;
            diff_n[p] += 1;
        }
        i += np;
    }

    let mut vac_flags = Vec::new();
    let mut out = Vec::with_capacity(np);
    for p in 0..np {
        let n = (counts[p].max(1)) as f64;
        let mean_unfill = sum_unfill[p] / n;
        let dn = (diff_n[p].max(2)) as f64;
        let mean_diff = diff_sum[p] / dn;
        let var = ((diff_sq[p] - dn * mean_diff * mean_diff) / (dn - 1.0)).max(0.0);
        let sd = var.sqrt();
        let se = (sd / dn.sqrt()).max(1e-6);
        let t_stat = if p > 0 { mean_diff / se } else { 0.0 };
        let d_val = if p > 0 && sd > 1e-9 {
            mean_diff / sd
        } else {
            0.0
        };
        let vac = t_stat.abs() > 1e3 || d_val.abs() > 50.0;
        if vac {
            vac_flags.push(format!("{}_vacuous_effect", POLICY_NAMES[p]));
        }
        out.push(PolicyCrnSummary {
            policy_id: p,
            policy_name: POLICY_NAMES[p],
            n: counts[p],
            mean_filled_rx: sum_fill[p] / n,
            mean_unfilled_rx: mean_unfill,
            mean_expired_stock: sum_exp[p] / n,
            mean_shortage_dur: sum_short[p] / n,
            mean_emergency_prem: sum_prem[p] / n,
            mean_transfer_hand: sum_hand[p] / n,
            se_unfilled_rx: se,
            ci95_low: mean_unfill - 1.96 * se,
            ci95_high: mean_unfill + 1.96 * se,
            t_stat_vs_control: t_stat,
            cohens_d: d_val,
            vacuous: vac,
        });
    }
    (out, vac_flags)
}

pub fn evaluate_hypotheses(results: &[ScenarioResult]) -> (Vec<HypothesisEval>, InteractionEval) {
    let mut d1_ctrl_unfill = 0.0f64;
    let mut d1_pol1_unfill = 0.0f64;
    let mut d1_ctrl_exp = 0.0f64;
    let mut d1_pol1_exp = 0.0f64;
    let mut d1_n = 0usize;

    let mut ctrl_short = 0.0f64;
    let mut pol3_short = 0.0f64;
    let mut ctrl_prem = 0.0f64;
    let mut pol3_prem = 0.0f64;
    let mut h2_n = 0usize;

    let mut ctrl_rec_unfill = 0.0f64;
    let mut pol4_rec_unfill = 0.0f64;
    let mut ctrl_don_stockout = 0.0f64;
    let mut pol4_don_stockout = 0.0f64;
    let mut h3_n = 0usize;

    let mut pol0_u = 0.0f64;
    let mut pol1_u = 0.0f64;
    let mut pol2_u = 0.0f64;
    let mut pol8_u = 0.0f64;
    let mut int_n = 0usize;

    for r in results {
        if r.disruption == DisruptionProfile::D1SupplierOutage as usize {
            if r.policy == PolicyId::Pol0Control as usize {
                d1_ctrl_unfill += r.unfilled_prescription_unit as f64;
                d1_ctrl_exp += r.expired_stock_unit as f64;
                d1_n += 1;
            } else if r.policy == PolicyId::Pol1LargerSafetyStock as usize {
                d1_pol1_unfill += r.unfilled_prescription_unit as f64;
                d1_pol1_exp += r.expired_stock_unit as f64;
            }
        }
        if r.policy == PolicyId::Pol0Control as usize {
            ctrl_short += r.shortage_duration_tick as f64;
            ctrl_prem += r.emergency_premium_credit_unit as f64;
            ctrl_rec_unfill += r.recipient_unfilled_rx as f64;
            ctrl_don_stockout += r.donor_stockout_ticks as f64;
            pol0_u += r.unfilled_prescription_unit as f64;
            h2_n += 1;
            h3_n += 1;
            int_n += 1;
        } else if r.policy == PolicyId::Pol3EmergencyFastTrack as usize {
            pol3_short += r.shortage_duration_tick as f64;
            pol3_prem += r.emergency_premium_credit_unit as f64;
        } else if r.policy == PolicyId::Pol4InterStoreTransfer as usize {
            pol4_rec_unfill += r.recipient_unfilled_rx as f64;
            pol4_don_stockout += r.donor_stockout_ticks as f64;
        } else if r.policy == PolicyId::Pol1LargerSafetyStock as usize {
            pol1_u += r.unfilled_prescription_unit as f64;
        } else if r.policy == PolicyId::Pol2SecondSupplier as usize {
            pol2_u += r.unfilled_prescription_unit as f64;
        } else if r.policy == PolicyId::Pol8ComboSafetySecond as usize {
            pol8_u += r.unfilled_prescription_unit as f64;
        }
    }

    let pct_change = |new_val: f64, base_val: f64| -> f64 {
        if base_val <= 1e-12 {
            if new_val > 0.0 {
                100.0
            } else {
                0.0
            }
        } else {
            (new_val - base_val) / base_val * 100.0
        }
    };

    let h1_a = pct_change(d1_pol1_unfill, d1_ctrl_unfill);
    let h1_b = pct_change(d1_pol1_exp, d1_ctrl_exp);
    let h1_pass = d1_n > 0 && h1_a <= -5.0 && h1_b >= 3.0;

    let h2_a = pct_change(pol3_short, ctrl_short);
    let h2_b = pct_change(pol3_prem, ctrl_prem);
    let h2_pass = h2_n > 0 && h2_a <= -10.0 && h2_b >= 3.0;

    let h3_a = pct_change(pol4_rec_unfill, ctrl_rec_unfill);
    let h3_b = pct_change(pol4_don_stockout, ctrl_don_stockout);
    let h3_pass = h3_n > 0 && h3_a <= -5.0 && h3_b >= 3.0;

    let hyps = vec![
        HypothesisEval {
            id: "H1_POL1_BufferExpiry",
            description: "On D1, POL_1 lowers unfilled_prescription_unit >= 5% and raises expired_stock_unit >= 3%",
            passed: h1_pass,
            metric_a_pct: h1_a,
            metric_b_pct: h1_b,
            falsifier: "unfilled_pct > -5.0 or expired_pct < 3.0",
        },
        HypothesisEval {
            id: "H2_POL3_EmergencyPremium",
            description: "POL_3 lowers shortage_duration_tick >= 10% and raises emergency_premium_credit_unit >= 3%",
            passed: h2_pass,
            metric_a_pct: h2_a,
            metric_b_pct: h2_b,
            falsifier: "shortage_pct > -10.0 or premium_pct < 3.0",
        },
        HypothesisEval {
            id: "H3_POL4_TransferDepletion",
            description: "POL_4 lowers recipient unfilled_prescription_unit >= 5% and raises donor stockout_tick >= 3%",
            passed: h3_pass,
            metric_a_pct: h3_a,
            metric_b_pct: h3_b,
            falsifier: "recipient_unfilled_pct > -5.0 or donor_stockout_pct < 3.0",
        },
    ];

    let denom = int_n.max(1) as f64;
    let e1 = (pol1_u - pol0_u) / denom;
    let e2 = (pol2_u - pol0_u) / denom;
    let e8 = (pol8_u - pol0_u) / denom;
    let inter = InteractionEval {
        name: "POL_1_x_POL_2_Substitutability",
        pol1_effect: e1,
        pol2_effect: e2,
        pol8_effect: e8,
        expected_additive: e1 + e2,
        interaction_gap: e8 - (e1 + e2),
    };
    (hyps, inter)
}

pub fn count_constant_columns(results: &[ScenarioResult]) -> usize {
    if results.len() < 2 {
        return 13;
    }
    let r0 = &results[0];
    let mut same = [true; 13];
    for r in &results[1..] {
        if r.filled_prescription_unit != r0.filled_prescription_unit {
            same[0] = false;
        }
        if r.unfilled_prescription_unit != r0.unfilled_prescription_unit {
            same[1] = false;
        }
        if r.expired_stock_unit != r0.expired_stock_unit {
            same[2] = false;
        }
        if r.stockout_tick != r0.stockout_tick {
            same[3] = false;
        }
        if r.shortage_duration_tick != r0.shortage_duration_tick {
            same[4] = false;
        }
        if r.emergency_premium_credit_unit != r0.emergency_premium_credit_unit {
            same[5] = false;
        }
        if (r.order_lead_time_tick - r0.order_lead_time_tick).abs() > 1e-12 {
            same[6] = false;
        }
        if (r.buffer_stock_utilization_ratio - r0.buffer_stock_utilization_ratio).abs() > 1e-12 {
            same[7] = false;
        }
        if (r.supplier_dependence_ratio - r0.supplier_dependence_ratio).abs() > 1e-12 {
            same[8] = false;
        }
        if r.transfer_handling_unit != r0.transfer_handling_unit {
            same[9] = false;
        }
        if (r.fill_rate_equity_gap_ratio - r0.fill_rate_equity_gap_ratio).abs() > 1e-12 {
            same[10] = false;
        }
        if (r.median_recovery_tick - r0.median_recovery_tick).abs() > 1e-12 {
            same[11] = false;
        }
        if (r.pair_interaction_score - r0.pair_interaction_score).abs() > 1e-12 {
            same[12] = false;
        }
    }
    same.iter().filter(|&&s| s).count()
}
