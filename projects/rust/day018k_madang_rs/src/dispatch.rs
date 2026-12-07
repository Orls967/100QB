use crate::connectivity::TickEnvironment;
use crate::referral::ReferralOutcome;
use crate::registry::NUM_CLUSTERS;
use crate::scenarios::{capacity_spec, ScenarioConfig};

#[derive(Clone, Debug)]
pub struct DispatchOutcome {
    pub replenished_amb_hours: i64,
    pub used_amb_hours: i64,
    pub idle_lost_amb_hours: i64,
    pub transfer_delay_tick: f64,
}

pub fn dispatch_ambulances_and_transfer(
    tick: usize,
    sc: &ScenarioConfig,
    env: &TickEnvironment,
    ref_out: &ReferralOutcome,
    avail_amb_hours: &mut i64,
) -> DispatchOutcome {
    let cap = capacity_spec(sc.cap_level);
    let mut rep = cap.amb_hours_per_tick;
    if sc.disruption == 5 && (210..420).contains(&tick) {
        rep = (rep * 55) / 100;
    }
    if sc.disruption == 8 && (420..630).contains(&tick) {
        rep = (rep * 78) / 100;
    }
    if sc.policy == 3 {
        // POL_3_AmbulancePreposition deploys extra standby hours, cutting transfer delay but raising idle lost hours
        rep = (rep * 145) / 100;
    }
    if sc.policy == 7 {
        // POL_7_RegionalBedPool requires more inter-facility transfer hours
        rep = (rep * 112) / 100;
    }

    *avail_amb_hours += rep;

    let avg_road = env.road_passability.iter().sum::<f64>() / (NUM_CLUSTERS as f64);
    let hours_per_transfer = if sc.policy == 7 { 2.4 } else { 1.8 } / avg_road.max(0.25);
    let needed_hours = ((ref_out.pending_transfers as f64) * hours_per_transfer).round() as i64;

    let used = (*avail_amb_hours).min(needed_hours.max(0));
    *avail_amb_hours -= used;

    // Standby/idle hours that expire at end of shift (higher under prepositioning POL_3)
    let idle_cap = if sc.policy == 3 { 10 } else { 26 };
    let idle_lost = if *avail_amb_hours > idle_cap {
        let excess = *avail_amb_hours - idle_cap;
        let decay = if sc.policy == 3 { (excess * 3) / 4 } else { excess / 2 };
        decay.max(1).min(*avail_amb_hours)
    } else {
        0
    };
    *avail_amb_hours -= idle_lost;

    let unmet_transfer = (needed_hours - used).max(0) as f64;
    let mut delay = 1.15 + 0.14 * unmet_transfer + (1.0 - avg_road) * 1.8;
    if sc.policy == 3 {
        delay *= 0.68;
    }
    if sc.policy == 6 || sc.policy == 8 {
        // Store-and-forward adds consultation/routing latency
        delay += 0.45;
    }

    DispatchOutcome {
        replenished_amb_hours: rep,
        used_amb_hours: used,
        idle_lost_amb_hours: idle_lost,
        transfer_delay_tick: delay,
    }
}
