use crate::rng::splitmix64_hash;
use crate::stock::{
    CapacityLevel, DemandRegime, DisruptionProfile, OperationRule, PolicyId, SupplyReliability,
};

pub const TOTAL_SCENARIOS: usize = DisruptionProfile::COUNT
    * DemandRegime::COUNT
    * SupplyReliability::COUNT
    * CapacityLevel::COUNT
    * OperationRule::COUNT
    * PolicyId::COUNT; // 97,200

#[derive(Clone, Debug)]
pub struct ScenarioSpec {
    pub id: usize,
    pub code: String,
    pub base_cell_id: usize,
    pub crn_seed: u64,
    pub disruption: DisruptionProfile,
    pub demand: DemandRegime,
    pub supply: SupplyReliability,
    pub cap_level: CapacityLevel,
    pub rule: OperationRule,
    pub policy: PolicyId,
}

pub fn decode_scenario(id: usize) -> ScenarioSpec {
    let mut rem = id;
    let pol = PolicyId::from_usize(rem % PolicyId::COUNT);
    rem /= PolicyId::COUNT;
    let rule = OperationRule::from_usize(rem % OperationRule::COUNT);
    rem /= OperationRule::COUNT;
    let cap_level = CapacityLevel::from_usize(rem % CapacityLevel::COUNT);
    rem /= CapacityLevel::COUNT;
    let supply = SupplyReliability::from_usize(rem % SupplyReliability::COUNT);
    rem /= SupplyReliability::COUNT;
    let demand = DemandRegime::from_usize(rem % DemandRegime::COUNT);
    rem /= DemandRegime::COUNT;
    let disruption = DisruptionProfile::from_usize(rem % DisruptionProfile::COUNT);

    let base_cell_id = id / PolicyId::COUNT;
    let crn_seed = splitmix64_hash(((base_cell_id as u64) + 1) ^ 0x9e37_79b9_7f4a_7c15);

    ScenarioSpec {
        id,
        code: format!("sc_{id:05}"),
        base_cell_id,
        crn_seed,
        disruption,
        demand,
        supply,
        cap_level,
        rule,
        policy: pol,
    }
}

pub fn small_grid() -> Vec<ScenarioSpec> {
    let disrs = [
        DisruptionProfile::D0Nominal,
        DisruptionProfile::D1SupplierOutage,
        DisruptionProfile::D4ColdChainFailure,
    ];
    let dems = [DemandRegime::LowStable, DemandRegime::RuralDominant];
    let rules = [OperationRule::FillRateFirst, OperationRule::ShelfLifeFirst];
    let mut out = Vec::with_capacity(disrs.len() * dems.len() * rules.len() * PolicyId::COUNT);
    let mut id = 0usize;
    for &d in &disrs {
        for &dem in &dems {
            for &r in &rules {
                let base_cell_id = (d as usize) * 100 + (dem as usize) * 10 + (r as usize);
                let crn_seed =
                    splitmix64_hash(((base_cell_id as u64) + 1) ^ 0x9e37_79b9_7f4a_7c15);
                for p in 0..PolicyId::COUNT {
                    out.push(ScenarioSpec {
                        id,
                        code: format!("sc_{id:05}"),
                        base_cell_id,
                        crn_seed,
                        disruption: d,
                        demand: dem,
                        supply: SupplyReliability::ClusteredSupplier,
                        cap_level: CapacityLevel::Baseline,
                        rule: r,
                        policy: PolicyId::from_usize(p),
                    });
                    id += 1;
                }
            }
        }
    }
    out
}
