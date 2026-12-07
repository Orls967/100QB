//! Mekanisme triase & perawatan IGD (`triage_and_treat_patients`) dan neraca pasien independen.

use crate::scenarios::{EmsDisruption, KairosScenario};

#[derive(Clone, Copy, Debug, Default)]
pub struct PatientLedger {
    pub initial_waiting_patient_unit: i64,
    pub arriving_patient_unit: i64,
    pub treated_patient_unit: i64,
    pub left_without_treatment_unit: i64,
    pub final_waiting_patient_unit: i64,
    pub internal_transfer_patient_unit: i64,
}

impl PatientLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_waiting_patient_unit + self.arriving_patient_unit)
            - (self.treated_patient_unit
                + self.left_without_treatment_unit
                + self.final_waiting_patient_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct TriageState {
    pub waiting_critical: i64,
    pub waiting_low_acuity: i64,
    pub er_crowding_sum: f64,
    pub low_acuity_wait_sum: f64,
    pub current_er_occupancy_ratio: f64,
    pub ledger: PatientLedger,
}

impl TriageState {
    pub fn new(initial_waiting: i64) -> Self {
        let crit = initial_waiting / 3;
        let low = initial_waiting - crit;
        Self {
            waiting_critical: crit,
            waiting_low_acuity: low,
            er_crowding_sum: 0.0,
            low_acuity_wait_sum: 0.0,
            current_er_occupancy_ratio: 0.5,
            ledger: PatientLedger {
                initial_waiting_patient_unit: initial_waiting,
                final_waiting_patient_unit: initial_waiting,
                ..Default::default()
            },
        }
    }
}

pub fn triage_and_treat_patients(
    state: &mut TriageState,
    sc: &KairosScenario,
    tick: usize,
    arriving_critical: i64,
    arriving_low: i64,
    noise_factor: f64,
) {
    let ac = arriving_critical.max(0);
    let al = arriving_low.max(0);
    state.waiting_critical += ac;
    state.waiting_low_acuity += al;
    state.ledger.arriving_patient_unit += ac + al;

    // Pengalihan antar-IGD internal federasi tidak dihitung ganda sebagai kedatangan sistem
    let total_q = state.waiting_critical + state.waiting_low_acuity;
    state.ledger.internal_transfer_patient_unit += if sc.policy == 2 { (total_q / 18).min(3) } else { (total_q / 35).min(1) };

    let staff_mult = match sc.disruption {
        EmsDisruption::D7StaffSickWave if (210..420).contains(&tick) => 0.74,
        EmsDisruption::D3ERBoarding if (180..220).contains(&tick) => 0.70,
        _ => 1.00,
    };

    // POL_2 (pengalihan antar-IGD) menurunkan kepadatan IGD penuh secara efektif
    let diversion_relief = if sc.policy == 2 { 1.24 } else { 1.00 };
    let bed_cap = ((11.0 * sc.capacity_scale() * staff_mult * diversion_relief * noise_factor).round() as i64).max(1);

    // POL_4 jalur cepat akuitas rendah; POL_5 cadangan kasus kritis (memperpanjang tunggu akuitas rendah)
    let crit_share = match sc.policy {
        4 => 0.35,
        5 => 0.78,
        _ => 0.58,
    };
    let want_crit = ((bed_cap as f64) * crit_share).round() as i64;
    let treat_crit = want_crit.min(state.waiting_critical).min(bed_cap);
    let rem_beds = bed_cap - treat_crit;

    // Pada POL_5, sebagian slot ditahan untuk kasus kritis sehingga tunggu akuitas rendah lebih panjang
    let low_cap = if sc.policy == 5 { (rem_beds * 2) / 3 } else { rem_beds };
    let treat_low = low_cap.min(state.waiting_low_acuity);
    let extra_crit = (bed_cap - treat_crit - treat_low).min(state.waiting_critical - treat_crit);
    let total_treated = treat_crit + extra_crit + treat_low;

    state.waiting_critical -= treat_crit + extra_crit;
    state.waiting_low_acuity -= treat_low;
    state.ledger.treated_patient_unit += total_treated;

    // Pasien pergi tanpa dirawat (LWOT) bila antrean terlalu panjang
    let lwot_crit = (state.waiting_critical / 45).min(state.waiting_critical);
    let lwot_low = (state.waiting_low_acuity / 22).min(state.waiting_low_acuity);
    state.waiting_critical -= lwot_crit;
    state.waiting_low_acuity -= lwot_low;
    state.ledger.left_without_treatment_unit += lwot_crit + lwot_low;

    let final_q = state.waiting_critical + state.waiting_low_acuity;
    state.ledger.final_waiting_patient_unit = final_q;

    let crowding_factor = if sc.policy == 2 { 0.76 } else { 1.00 };
    let tick_crowd = (final_q as f64) * crowding_factor * noise_factor;
    state.er_crowding_sum += tick_crowd;
    state.low_acuity_wait_sum += (state.waiting_low_acuity as f64) * (if sc.policy == 4 { 0.65 } else { 1.00 });
    state.current_er_occupancy_ratio = (tick_crowd / (18.0 * sc.capacity_scale()).max(1.0)).clamp(0.10, 2.50);
}

pub fn compute_acuity_mix_metrics(state: &TriageState) -> (f64, f64, bool) {
    let total_in = (state.ledger.initial_waiting_patient_unit + state.ledger.arriving_patient_unit).max(1) as f64;
    let treated_rate = (state.ledger.treated_patient_unit as f64) / total_in;
    let lwot_rate = (state.ledger.left_without_treatment_unit as f64) / total_in;
    let balanced = state.ledger.residual() == 0;
    (treated_rate.clamp(0.0, 1.0), lwot_rate.clamp(0.0, 1.0), balanced)
}

pub fn estimate_boarding_pressure(state: &TriageState, cap_scale: f64) -> f64 {
    let q = (state.waiting_critical + state.waiting_low_acuity) as f64;
    let cap = (18.0 * cap_scale).max(1.0);
    (q / cap).clamp(0.0, 4.0)
}
