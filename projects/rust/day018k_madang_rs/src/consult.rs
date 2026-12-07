use crate::connectivity::TickEnvironment;
use crate::registry::NUM_CLUSTERS;
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, ScenarioConfig};

#[derive(Clone, Debug)]
pub struct ConsultOutcome {
    pub arriving_cases: i64,
    pub resolved_local: i64,
    pub escalated_cases: i64,
    pub abandoned_cases: i64,
    pub escalated_severe: i64,
    pub escalated_mild: i64,
    pub connectivity_load: f64,
    pub triage_error_events: i64,
}

pub fn triage_and_consult_remotely(
    tick: usize,
    sc: &ScenarioConfig,
    env: &TickEnvironment,
    waiting_cases: &mut [i64; NUM_CLUSTERS],
    rng: &mut Xoshiro256Pp,
) -> ConsultOutcome {
    let cap = capacity_spec(sc.cap_level);
    let mut spec_budget = cap.specialist_cap;
    if sc.disruption == 4 && (210..420).contains(&tick) {
        spec_budget = (spec_budget * 55) / 100;
    }
    if sc.disruption == 8 && (420..630).contains(&tick) {
        spec_budget = (spec_budget * 72) / 100;
    }
    if sc.policy == 1 || sc.policy == 8 {
        spec_budget = (spec_budget * 135) / 100;
    }

    let mut arriving_tot = 0i64;
    let mut resolved_tot = 0i64;
    let mut escalated_tot = 0i64;
    let mut abandoned_tot = 0i64;
    let mut esc_sev_tot = 0i64;
    let mut esc_mild_tot = 0i64;
    let mut conn_load = 0.0_f64;
    let mut triage_err = 0i64;

    let per_cluster_spec = (spec_budget / (NUM_CLUSTERS as i64)).max(1);

    for (c, wait_c) in waiting_cases.iter_mut().enumerate().take(NUM_CLUSTERS) {
        let arr = env.arrivals_per_cluster[c];
        arriving_tot += arr;
        *wait_c += arr;

        let mut eff_link = env.link_quality[c];
        // POL_6 / POL_8: store-and-forward offline resilience against connectivity drops
        if sc.policy == 6 || sc.policy == 8 {
            eff_link = (eff_link + 0.25).min(0.96);
        }

        let consult_cap = ((per_cluster_spec as f64) * (0.65 + 0.55 * eff_link)).round() as i64;
        let mobile_bonus = if sc.policy == 5 {
            (2.0 * env.road_passability[c]).round() as i64
        } else {
            0
        };
        let serviced = (*wait_c).min((consult_cap + mobile_bonus).max(1));

        // Base local resolution probability via Beta-like draw
        let mut p_local = rng.sample_beta_approx(4.5, 3.2) * (0.75 + 0.25 * eff_link);
        if sc.policy == 1 || sc.policy == 8 {
            // POL_1 reduces escalations via teleconsult, but raises connectivity load & triage error
            p_local = (p_local + 0.14).min(0.92);
            conn_load += (serviced as f64) * 1.48;
            if rng.next_f64() < 0.08 {
                triage_err += 1;
            }
        } else {
            conn_load += (serviced as f64) * 0.92;
        }
        if sc.policy == 2 {
            // POL_2 CHW triage increases local resolution, slightly lowers complex-case quality
            p_local = (p_local + 0.11).min(0.90);
            if rng.next_f64() < 0.06 {
                triage_err += 1;
            }
        }

        let res_local = ((serviced as f64) * p_local).round() as i64;
        let res_local = res_local.min(serviced);
        let esc = serviced - res_local;
        *wait_c -= serviced;

        // Abandonment when waiting queue exceeds threshold
        let ab_thresh = if sc.policy == 5 { 18 } else { 14 };
        let ab = if *wait_c > ab_thresh {
            ((*wait_c - ab_thresh + 1) / 3).min(*wait_c)
        } else {
            0
        };
        *wait_c -= ab;

        let sev_frac = env.severe_share_per_cluster[c];
        let esc_sev = ((esc as f64) * (sev_frac + 0.18).min(0.85)).round() as i64;
        let esc_sev = esc_sev.min(esc);
        let esc_mild = esc - esc_sev;

        resolved_tot += res_local;
        escalated_tot += esc;
        abandoned_tot += ab;
        esc_sev_tot += esc_sev;
        esc_mild_tot += esc_mild;
    }

    ConsultOutcome {
        arriving_cases: arriving_tot,
        resolved_local: resolved_tot,
        escalated_cases: escalated_tot,
        abandoned_cases: abandoned_tot,
        escalated_severe: esc_sev_tot,
        escalated_mild: esc_mild_tot,
        connectivity_load: conn_load,
        triage_error_events: triage_err,
    }
}
