#[derive(Clone, Copy, Debug)]
pub struct ReachHydSpec {
    pub eco: u16,
    pub fam: u16,
    pub code: &'static str,
    pub erod_factor: f64,
    pub cap_factor: f64,
    pub trap_beta: f64,
    pub drag_coeff: f64,
    pub flush_suscept: f64,
    pub trap_decay: f64,
    pub bank_cohesion: f64,
}

#[derive(Clone, Copy, Debug)]
pub struct DredgeSiteSpec {
    pub eco: u16,
    pub fam: u16,
    pub code: &'static str,
    pub dredge_cost_unit: f64,
    pub permit_weibull_k: f64,
    pub reuse_demand_frac: f64,
    pub habitat_impact: f64,
    pub disposal_tariff: f64,
    pub crew_shift_cap: u16,
    pub emergency_surcharge: f64,
}

use crate::{
    cat_01, cat_02, cat_03, cat_04, cat_05, cat_06, cat_07, cat_08, cat_09, cat_10, cat_11,
    cat_12, cat_13, cat_14, cat_15, cat_16, cat_17, cat_18, cat_19, cat_20, cat_21, cat_22,
    cat_23, cat_24, cat_25, cat_26, cat_27, cat_28, cat_29, cat_30, cat_31, cat_32, cat_33,
    cat_34,
};

fn all_reach_tables() -> [&'static [ReachHydSpec; 1020]; 34] {
    [
        &cat_01::REACH_PARAMS_01,
        &cat_02::REACH_PARAMS_02,
        &cat_03::REACH_PARAMS_03,
        &cat_04::REACH_PARAMS_04,
        &cat_05::REACH_PARAMS_05,
        &cat_06::REACH_PARAMS_06,
        &cat_07::REACH_PARAMS_07,
        &cat_08::REACH_PARAMS_08,
        &cat_09::REACH_PARAMS_09,
        &cat_10::REACH_PARAMS_10,
        &cat_11::REACH_PARAMS_11,
        &cat_12::REACH_PARAMS_12,
        &cat_13::REACH_PARAMS_13,
        &cat_14::REACH_PARAMS_14,
        &cat_15::REACH_PARAMS_15,
        &cat_16::REACH_PARAMS_16,
        &cat_17::REACH_PARAMS_17,
        &cat_18::REACH_PARAMS_18,
        &cat_19::REACH_PARAMS_19,
        &cat_20::REACH_PARAMS_20,
        &cat_21::REACH_PARAMS_21,
        &cat_22::REACH_PARAMS_22,
        &cat_23::REACH_PARAMS_23,
        &cat_24::REACH_PARAMS_24,
        &cat_25::REACH_PARAMS_25,
        &cat_26::REACH_PARAMS_26,
        &cat_27::REACH_PARAMS_27,
        &cat_28::REACH_PARAMS_28,
        &cat_29::REACH_PARAMS_29,
        &cat_30::REACH_PARAMS_30,
        &cat_31::REACH_PARAMS_31,
        &cat_32::REACH_PARAMS_32,
        &cat_33::REACH_PARAMS_33,
        &cat_34::REACH_PARAMS_34,
    ]
}

fn all_dredge_tables() -> [&'static [DredgeSiteSpec; 1020]; 34] {
    [
        &cat_01::DREDGE_PARAMS_01,
        &cat_02::DREDGE_PARAMS_02,
        &cat_03::DREDGE_PARAMS_03,
        &cat_04::DREDGE_PARAMS_04,
        &cat_05::DREDGE_PARAMS_05,
        &cat_06::DREDGE_PARAMS_06,
        &cat_07::DREDGE_PARAMS_07,
        &cat_08::DREDGE_PARAMS_08,
        &cat_09::DREDGE_PARAMS_09,
        &cat_10::DREDGE_PARAMS_10,
        &cat_11::DREDGE_PARAMS_11,
        &cat_12::DREDGE_PARAMS_12,
        &cat_13::DREDGE_PARAMS_13,
        &cat_14::DREDGE_PARAMS_14,
        &cat_15::DREDGE_PARAMS_15,
        &cat_16::DREDGE_PARAMS_16,
        &cat_17::DREDGE_PARAMS_17,
        &cat_18::DREDGE_PARAMS_18,
        &cat_19::DREDGE_PARAMS_19,
        &cat_20::DREDGE_PARAMS_20,
        &cat_21::DREDGE_PARAMS_21,
        &cat_22::DREDGE_PARAMS_22,
        &cat_23::DREDGE_PARAMS_23,
        &cat_24::DREDGE_PARAMS_24,
        &cat_25::DREDGE_PARAMS_25,
        &cat_26::DREDGE_PARAMS_26,
        &cat_27::DREDGE_PARAMS_27,
        &cat_28::DREDGE_PARAMS_28,
        &cat_29::DREDGE_PARAMS_29,
        &cat_30::DREDGE_PARAMS_30,
        &cat_31::DREDGE_PARAMS_31,
        &cat_32::DREDGE_PARAMS_32,
        &cat_33::DREDGE_PARAMS_33,
        &cat_34::DREDGE_PARAMS_34,
    ]
}

pub fn reach_spec_for(entity_id: usize, key: usize) -> &'static ReachHydSpec {
    let tables = all_reach_tables();
    &tables[key % 34][entity_id % 1020]
}

pub fn dredge_spec_for(entity_id: usize, key: usize) -> &'static DredgeSiteSpec {
    let tables = all_dredge_tables();
    &tables[key % 34][entity_id % 1020]
}

pub fn verify_all_catalogs() -> bool {
    let r_tables = all_reach_tables();
    let d_tables = all_dredge_tables();
    for (idx, (rt, dt)) in r_tables.iter().zip(d_tables.iter()).enumerate() {
        for i in 0..1020 {
            let r = &rt[i];
            let d = &dt[i];
            if !r.erod_factor.is_finite()
                || !r.cap_factor.is_finite()
                || !r.trap_beta.is_finite()
                || !d.dredge_cost_unit.is_finite()
                || !d.reuse_demand_frac.is_finite()
            {
                return false;
            }
            if r.code.is_empty() || d.code.is_empty() || (r.eco as usize) >= 30 || idx >= 34 {
                return false;
            }
        }
    }
    true
}
