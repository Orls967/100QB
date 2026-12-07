//! Registry S33: 330 peran kanonis (22 keluarga x 15), 1.020 entitas (30 ekosistem x 34),
//! 10 klaster wilayah deterministik, dan graf gawat darurat eksplisit.

use crate::capacity::{EmsRoleGroup, ECO_COUNT, ENTITIES_PER_ECO, KAIROS_ECOSYSTEMS};

pub const ROLE_FAMILY_COUNT: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const ROLE_COUNT: usize = ROLE_FAMILY_COUNT * ROLES_PER_FAMILY; // 330
pub const ENTITY_COUNT: usize = ECO_COUNT * ENTITIES_PER_ECO; // 1020
pub const CLUSTER_COUNT: usize = 10;

const EMS_FAMILIES: [&str; ROLE_FAMILY_COUNT] = [
    "CallIntake", "NurseTriage", "CadDispatch", "UnitStaging",
    "RoadRouting", "AirMedevac", "FireRescue", "PoliceEscort",
    "TrafficPreempt", "ErTriage", "TraumaBay", "ObsWard",
    "OperatingSuite", "IcuCare", "ImagingDiag", "BloodSupply",
    "PharmacyStat", "DiversionCoord", "HandoverDesk", "FleetMaint",
    "MassCasualtyCmd", "SurveillanceDesk",
];

const EMS_TIERS: [&str; ROLES_PER_FAMILY] = [
    "Officer", "Specialist", "Lead", "Coordinator", "Dispatcher",
    "Clinician", "Technician", "Navigator", "Controller", "Auditor",
    "Supervisor", "Planner", "Operator", "Analyst", "Director",
];

#[derive(Clone, Debug)]
pub struct KairosRole {
    pub id: u16,
    pub code: String,
    pub family: &'static str,
    pub title: String,
    pub jobdesk: String,
    pub auth_tier: u8,
    pub action: &'static str,
}

#[derive(Clone, Debug)]
pub struct KairosEntity {
    pub id: u16,
    pub code: String,
    pub role_id: u16,
    pub eco_id: u8,
    pub cluster_id: u8,
    pub group: EmsRoleGroup,
    pub cap_units: f64,
    pub road_weight: f64,
    pub er_weight: f64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EmsRoute {
    DispatchLink,
    HandoverLink,
    TriageLink,
    SharedRoad,
    CapacityConflict,
    NoProcessRoute,
}

impl EmsRoute {
    pub fn label(self) -> &'static str {
        match self {
            EmsRoute::DispatchLink => "dispatch_link",
            EmsRoute::HandoverLink => "handover_link",
            EmsRoute::TriageLink => "triage_link",
            EmsRoute::SharedRoad => "shared_road",
            EmsRoute::CapacityConflict => "capacity_conflict",
            EmsRoute::NoProcessRoute => "no_process_route",
        }
    }
}

pub struct KairosRegistry {
    pub roles: Vec<KairosRole>,
    pub entities: Vec<KairosEntity>,
    pub role_usage: [u16; ROLE_COUNT],
    pub eco_usage: [u16; ECO_COUNT],
}

impl KairosRegistry {
    pub fn construct() -> Self {
        let mut roles = Vec::with_capacity(ROLE_COUNT);
        for (fi, &fam) in EMS_FAMILIES.iter().enumerate() {
            for (ti, &tier) in EMS_TIERS.iter().enumerate() {
                let id = (fi * ROLES_PER_FAMILY + ti) as u16;
                let auth = ((ti % 5) + 1) as u8;
                let action = match fi % 4 {
                    0 => "dispatch_unit",
                    1 => "triage_patient",
                    2 => "handover_er",
                    _ => "coordinate_diversion",
                };
                roles.push(KairosRole {
                    id,
                    code: format!("ROLE_{id:03}"),
                    family: fam,
                    title: format!("{fam}{tier}"),
                    jobdesk: format!("S33-{fam}: tugas {tier} otoritas-{auth} ({action})"),
                    auth_tier: auth,
                    action,
                });
            }
        }

        let mut entities = Vec::with_capacity(ENTITY_COUNT);
        let mut role_usage = [0u16; ROLE_COUNT];
        let mut eco_usage = [0u16; ECO_COUNT];

        for eid in 0..ENTITY_COUNT {
            let eco_id = eid / ENTITIES_PER_ECO;
            let loc_id = eid % ENTITIES_PER_ECO;
            let role_id = eid % ROLE_COUNT;
            let cluster_id = ((eco_id + loc_id / 4) % CLUSTER_COUNT) as u8;
            let eco = &KAIROS_ECOSYSTEMS[eco_id];
            let cap = eco.bed_or_unit_cap / (ENTITIES_PER_ECO as f64) * (0.85 + 0.01 * (loc_id as f64));

            role_usage[role_id] += 1;
            eco_usage[eco_id] += 1;

            entities.push(KairosEntity {
                id: eid as u16,
                code: format!("ENT_{eid:04}"),
                role_id: role_id as u16,
                eco_id: eco_id as u8,
                cluster_id,
                group: eco.group,
                cap_units: cap,
                road_weight: eco.road_sensitivity * (0.9 + 0.01 * (loc_id as f64)),
                er_weight: eco.er_load_weight * (0.9 + 0.01 * (loc_id as f64)),
            });
        }

        Self {
            roles,
            entities,
            role_usage,
            eco_usage,
        }
    }

    pub fn min_role_usage(&self) -> u16 {
        self.role_usage.iter().copied().min().unwrap_or(0)
    }

    #[inline]
    pub fn route_between(&self, src: usize, dst: usize) -> EmsRoute {
        let a = &self.entities[src];
        let b = &self.entities[dst];
        match (a.group, b.group) {
            (EmsRoleGroup::CallDispatch, EmsRoleGroup::PrehospitalFleet)
            | (EmsRoleGroup::TelemetryAlert, EmsRoleGroup::PrehospitalFleet) => EmsRoute::DispatchLink,
            (EmsRoleGroup::PrehospitalFleet, EmsRoleGroup::HospitalER)
            | (EmsRoleGroup::CoordinationOps, EmsRoleGroup::HospitalER) => EmsRoute::HandoverLink,
            (EmsRoleGroup::HospitalER, EmsRoleGroup::ClinicalSupport)
            | (EmsRoleGroup::ClinicalSupport, EmsRoleGroup::HospitalER) => EmsRoute::TriageLink,
            (EmsRoleGroup::HospitalER, EmsRoleGroup::HospitalER)
            | (EmsRoleGroup::PrehospitalFleet, EmsRoleGroup::PrehospitalFleet)
                if a.cluster_id == b.cluster_id =>
            {
                EmsRoute::CapacityConflict
            }
            _ if a.cluster_id == b.cluster_id => EmsRoute::SharedRoad,
            _ => EmsRoute::NoProcessRoute,
        }
    }

    pub fn summarize_clusters(&self) -> [(usize, f64, f64, f64); CLUSTER_COUNT] {
        let mut out = [(0usize, 0.0, 0.0, 0.0); CLUSTER_COUNT];
        for e in &self.entities {
            let slot = &mut out[(e.cluster_id as usize) % CLUSTER_COUNT];
            slot.0 += 1;
            slot.1 += e.cap_units;
            slot.2 += e.road_weight;
            slot.3 += e.er_weight;
        }
        out
    }

    pub fn count_by_group(&self) -> [usize; 7] {
        let mut counts = [0usize; 7];
        for e in &self.entities {
            let gid = match e.group {
                EmsRoleGroup::HospitalER => 0,
                EmsRoleGroup::PrehospitalFleet => 1,
                EmsRoleGroup::CallDispatch => 2,
                EmsRoleGroup::ClinicalSupport => 3,
                EmsRoleGroup::CoordinationOps => 4,
                EmsRoleGroup::FleetLogistics => 5,
                EmsRoleGroup::TelemetryAlert => 6,
            };
            counts[gid] += 1;
        }
        counts
    }
}
