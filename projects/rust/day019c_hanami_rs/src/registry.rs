//! Registry S32: 330 peran kanonis (22 x 15), 1.020 entitas (30 ekosistem x 34),
//! 10 klaster lokasi deterministik, dan graf kawasan wisata eksplisit.

use crate::catalogs::ROLE_QUOTA_FACTORS;
use crate::ecosystems::{EcoDomain, ECOSYSTEMS, ENTITIES_PER_ECOSYSTEM, NUM_ECOSYSTEMS};

pub const NUM_ROLE_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = NUM_ROLE_FAMILIES * ROLES_PER_FAMILY; // 330
pub const NUM_ENTITIES: usize = NUM_ECOSYSTEMS * ENTITIES_PER_ECOSYSTEM; // 1020
pub const NUM_CLUSTERS: usize = 10;

const FAMILY_NAMES: [&str; NUM_ROLE_FAMILIES] = [
    "GateIntake", "QuotaControl", "ReservationDesk", "TrailDispatch",
    "CrowdMonitoring", "ShuttleRouting", "ParkingControl", "GuideDispatch",
    "TempleStewardship", "BeachProtection", "AlpineSafety", "WildlifePatrol",
    "HabitatRestoration", "TrailRepair", "WasteSanitation", "WeatherAlert",
    "EmergencyResponse", "VillageLiaison", "VendorCoordination", "LodgingSupport",
    "GrantAllocation", "ClusterGovernance",
];

const TIER_VERBS: [&str; ROLES_PER_FAMILY] = [
    "Coordinator", "Specialist", "Planner", "Analyst", "Navigator",
    "Verifier", "Steward", "Ranger", "Scheduler", "Auditor",
    "Monitor", "Advisor", "Dispatcher", "Inspector", "Lead",
];

#[derive(Clone, Debug)]
pub struct RoleSpec {
    pub id: u16,
    pub code: String,
    pub family: &'static str,
    pub name: String,
    pub jobdesk: String,
    pub authority_level: u8,
    pub primary_action: &'static str,
    pub quota_weight: f64,
}

#[derive(Clone, Debug)]
pub struct EntitySpec {
    pub id: u16,
    pub code: String,
    pub role_id: u16,
    pub ecosystem_id: u8,
    pub cluster_id: u8,
    pub domain: EcoDomain,
    pub capacity_units: f64,
    pub attraction_score: f64,
    pub fragility_score: f64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RouteKind {
    QuotaLink,
    CrowdFlow,
    ImpactLink,
    SharedRoute,
    CapacityConflict,
    NoProcessRoute,
}

impl RouteKind {
    pub fn as_str(self) -> &'static str {
        match self {
            RouteKind::QuotaLink => "quota_link",
            RouteKind::CrowdFlow => "crowd_flow",
            RouteKind::ImpactLink => "impact_link",
            RouteKind::SharedRoute => "shared_route",
            RouteKind::CapacityConflict => "capacity_conflict",
            RouteKind::NoProcessRoute => "no_process_route",
        }
    }
}

pub struct Registry {
    pub roles: Vec<RoleSpec>,
    pub entities: Vec<EntitySpec>,
    pub role_counts: [u16; NUM_ROLES],
    pub eco_counts: [u16; NUM_ECOSYSTEMS],
}

impl Registry {
    pub fn build() -> Self {
        let mut roles = Vec::with_capacity(NUM_ROLES);
        for (fam_idx, &fam) in FAMILY_NAMES.iter().enumerate() {
            for (tier_idx, &tier) in TIER_VERBS.iter().enumerate() {
                let id = (fam_idx * ROLES_PER_FAMILY + tier_idx) as u16;
                let auth = ((tier_idx % 5) + 1) as u8;
                let action = match fam_idx % 4 {
                    0 => "issue_quota",
                    1 => "route_crowd",
                    2 => "recover_habitat",
                    _ => "monitor_site",
                };
                let qw = ROLE_QUOTA_FACTORS[id as usize].quota_weight;
                roles.push(RoleSpec {
                    id,
                    code: format!("ROLE_{id:03}"),
                    family: fam,
                    name: format!("{fam}{tier}"),
                    jobdesk: format!("S32-{fam}: fungsi {tier} tingkat-{auth} ({action})"),
                    authority_level: auth,
                    primary_action: action,
                    quota_weight: qw,
                });
            }
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        let mut role_counts = [0u16; NUM_ROLES];
        let mut eco_counts = [0u16; NUM_ECOSYSTEMS];

        for ent_idx in 0..NUM_ENTITIES {
            let eco_idx = ent_idx / ENTITIES_PER_ECOSYSTEM;
            let local_idx = ent_idx % ENTITIES_PER_ECOSYSTEM;
            let role_idx = ent_idx % NUM_ROLES;
            let cluster_id = ((eco_idx + local_idx / 4) % NUM_CLUSTERS) as u8;
            let eco = &ECOSYSTEMS[eco_idx];
            let cap = eco.base_capacity / (ENTITIES_PER_ECOSYSTEM as f64)
                * (0.85 + 0.01 * (local_idx as f64));

            role_counts[role_idx] += 1;
            eco_counts[eco_idx] += 1;

            entities.push(EntitySpec {
                id: ent_idx as u16,
                code: format!("ENT_{ent_idx:04}"),
                role_id: role_idx as u16,
                ecosystem_id: eco_idx as u8,
                cluster_id,
                domain: eco.domain,
                capacity_units: cap,
                attraction_score: eco.attraction_weight * (0.9 + 0.01 * (local_idx as f64)),
                fragility_score: eco.fragility_weight * (0.9 + 0.01 * (local_idx as f64)),
            });
        }

        Self {
            roles,
            entities,
            role_counts,
            eco_counts,
        }
    }

    pub fn min_role_coverage(&self) -> u16 {
        self.role_counts.iter().copied().min().unwrap_or(0)
    }

    #[inline]
    pub fn classify_route(&self, i: usize, j: usize) -> RouteKind {
        let a = &self.entities[i];
        let b = &self.entities[j];
        match (a.domain, b.domain) {
            (EcoDomain::EntryGate, EcoDomain::Attraction)
            | (EcoDomain::EntryGate, EcoDomain::TransitParking) => RouteKind::QuotaLink,
            (EcoDomain::TransitParking, EcoDomain::Attraction)
            | (EcoDomain::Attraction, EcoDomain::LocalEconomy)
            | (EcoDomain::Monitoring, EcoDomain::Attraction) => RouteKind::CrowdFlow,
            (EcoDomain::Attraction, EcoDomain::Restoration)
            | (EcoDomain::Restoration, EcoDomain::Attraction)
            | (EcoDomain::Stewardship, EcoDomain::Restoration) => RouteKind::ImpactLink,
            (EcoDomain::Attraction, EcoDomain::Attraction) if a.cluster_id == b.cluster_id => {
                RouteKind::CapacityConflict
            }
            _ if a.cluster_id == b.cluster_id => RouteKind::SharedRoute,
            _ => RouteKind::NoProcessRoute,
        }
    }

    pub fn cluster_summary(&self) -> [(usize, f64, f64); NUM_CLUSTERS] {
        let mut out = [(0usize, 0.0, 0.0); NUM_CLUSTERS];
        for e in &self.entities {
            let slot = &mut out[(e.cluster_id as usize) % NUM_CLUSTERS];
            slot.0 += 1;
            slot.1 += e.capacity_units;
            slot.2 += e.fragility_score;
        }
        out
    }
}
