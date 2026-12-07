use crate::consult::ConsultOutcome;
use crate::registry::NUM_CLUSTERS;
use crate::scenarios::{capacity_spec, ScenarioConfig};

#[derive(Clone, Debug)]
pub struct ReferralOutcome {
    pub submitted_referrals: i64,
    pub admitted_referrals: i64,
    pub expired_referrals: i64,
    pub severe_wait_tick: f64,
    pub mild_wait_tick: f64,
    pub pending_transfers: i64,
}

pub fn route_and_queue_referrals(
    tick: usize,
    sc: &ScenarioConfig,
    consult: &ConsultOutcome,
    ref_queue_sev: &mut [i64; NUM_CLUSTERS],
    ref_queue_mild: &mut [i64; NUM_CLUSTERS],
) -> ReferralOutcome {
    let cap = capacity_spec(sc.cap_level);
    let mut bed_cap = cap.bed_cap;
    if sc.disruption == 6 && (210..420).contains(&tick) {
        bed_cap = (bed_cap * 60) / 100;
    }
    if sc.disruption == 8 && (420..630).contains(&tick) {
        bed_cap = (bed_cap * 75) / 100;
    }
    if sc.policy == 7 {
        // POL_7_RegionalBedPool increases referral admission capacity
        bed_cap = (bed_cap * 128) / 100;
    }

    let per_cluster_beds = (bed_cap / (NUM_CLUSTERS as i64)).max(1);

    let mut submitted_tot = 0i64;
    let mut admitted_tot = 0i64;
    let mut expired_tot = 0i64;
    let mut sev_wait_acc = 0.0_f64;
    let mut mild_wait_acc = 0.0_f64;

    // Distribute severe & mild escalations across clusters proportionally
    let base_sev = consult.escalated_severe / (NUM_CLUSTERS as i64);
    let rem_sev = consult.escalated_severe % (NUM_CLUSTERS as i64);
    let base_mild = consult.escalated_mild / (NUM_CLUSTERS as i64);
    let rem_mild = consult.escalated_mild % (NUM_CLUSTERS as i64);

    for c in 0..NUM_CLUSTERS {
        let add_s = base_sev + if (c as i64) < rem_sev { 1 } else { 0 };
        let add_m = base_mild + if (c as i64) < rem_mild { 1 } else { 0 };
        ref_queue_sev[c] += add_s;
        ref_queue_mild[c] += add_m;
        submitted_tot += add_s + add_m;

        // Priority fraction for severe cases depends on RULE and POL_4
        let mut sev_share_cap = match sc.rule {
            0 => 0.78, // SeverityFirst
            1 => 0.60, // WaitFirst
            2 => 0.55, // CostFirst
            3 => 0.65, // EquityFirst
            4 => 0.62, // ContinuityFirst
            _ => 0.70, // AdaptiveTriage
        };
        if sc.policy == 4 {
            // POL_4_SeverityReferral strongly prioritizes severe referrals, extending mild waits
            sev_share_cap = 0.92;
        }

        let sev_slots = ((per_cluster_beds as f64) * sev_share_cap).round().max(1.0) as i64;
        let mild_slots = (per_cluster_beds - sev_slots).max(0);

        let adm_s = ref_queue_sev[c].min(sev_slots);
        ref_queue_sev[c] -= adm_s;
        let leftover_beds = (per_cluster_beds - adm_s).max(0);
        let adm_m = ref_queue_mild[c].min(mild_slots.max(leftover_beds));
        ref_queue_mild[c] -= adm_m;

        admitted_tot += adm_s + adm_m;

        // Expiration if referral queue backs up
        let exp_s = if ref_queue_sev[c] > 8 {
            ((ref_queue_sev[c] - 8) / 4).min(ref_queue_sev[c])
        } else {
            0
        };
        let exp_m = if ref_queue_mild[c] > 10 {
            ((ref_queue_mild[c] - 10) / 4).min(ref_queue_mild[c])
        } else {
            0
        };
        ref_queue_sev[c] -= exp_s;
        ref_queue_mild[c] -= exp_m;
        expired_tot += exp_s + exp_m;

        sev_wait_acc += (ref_queue_sev[c] as f64) * if sc.policy == 4 { 0.72 } else { 1.0 };
        mild_wait_acc += (ref_queue_mild[c] as f64) * if sc.policy == 4 { 1.38 } else { 1.0 };
    }

    ReferralOutcome {
        submitted_referrals: submitted_tot,
        admitted_referrals: admitted_tot,
        expired_referrals: expired_tot,
        severe_wait_tick: sev_wait_acc / (NUM_CLUSTERS as f64),
        mild_wait_tick: mild_wait_acc / (NUM_CLUSTERS as f64),
        pending_transfers: admitted_tot,
    }
}
