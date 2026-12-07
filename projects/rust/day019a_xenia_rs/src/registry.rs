//! Registry S30: 330 peran kanonis (22 keluarga x 15), 1.020 entitas (30 ekosistem x 34),
//! 10 klaster lokasi deterministik, dan graf rute penerimaan eksplisit.

use crate::ecosystems::{EcoDomain, ECOSYSTEMS, ENTITIES_PER_ECOSYSTEM, NUM_ECOSYSTEMS};

pub const NUM_ROLE_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = NUM_ROLE_FAMILIES * ROLES_PER_FAMILY; // 330
pub const NUM_ENTITIES: usize = NUM_ECOSYSTEMS * ENTITIES_PER_ECOSYSTEM; // 1020
pub const NUM_CLUSTERS: usize = 10;

const FAMILY_NAMES: [&str; NUM_ROLE_FAMILIES] = [
    "IntakeTriage",
    "ShelterAllocation",
    "HostMatching",
    "LeaseBrokerage",
    "LanguageInstruction",
    "InterpreterDispatch",
    "SchoolPlacement",
    "ChildcareCoordination",
    "YouthMentoring",
    "SkillAssessment",
    "JobPlacement",
    "EmployerLiaison",
    "SponsorOnboarding",
    "SponsorRetention",
    "TransportRouting",
    "LegalOrientation",
    "DocumentVerification",
    "HealthScreening",
    "NutritionSupport",
    "FinancialAccess",
    "GrantStewardship",
    "ClusterGovernance",
];

const TIER_VERBS: [&str; ROLES_PER_FAMILY] = [
    "Coordinator",
    "Specialist",
    "Planner",
    "Analyst",
    "Navigator",
    "Verifier",
    "Facilitator",
    "Liaison",
    "Scheduler",
    "Auditor",
    "Steward",
    "Advisor",
    "Dispatcher",
    "Monitor",
    "Lead",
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
    pub language_band: u8, // L0..L5
    pub skill_level: f64,
    pub peripheral_flag: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RouteKind {
    HousingRoute,
    LanguageRoute,
    JobRoute,
    SharedCluster,
    CapacityConflict,
    NoProcessRoute,
}

impl RouteKind {
    pub fn as_str(self) -> &'static str {
        match self {
            RouteKind::HousingRoute => "housing_route",
            RouteKind::LanguageRoute => "language_route",
            RouteKind::JobRoute => "job_route",
            RouteKind::SharedCluster => "shared_cluster",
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
                    0 => "allocate_capacity",
                    1 => "advance_language",
                    2 => "match_employment",
                    _ => "stabilize_sponsor",
                };
                roles.push(RoleSpec {
                    id,
                    code: format!("ROLE_{id:03}"),
                    family: fam,
                    name: format!("{fam}{tier}"),
                    jobdesk: format!("S30-{fam}: melaksanakan fungsi {tier} tingkat-{auth} pada jalur {action}"),
                    authority_level: auth,
                    primary_action: action,
                });
            }
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        let mut role_counts = [0u16; NUM_ROLES];
        let mut eco_counts = [0u16; NUM_ECOSYSTEMS];

        for ent_idx in 0..NUM_ENTITIES {
            let eco_idx = ent_idx / ENTITIES_PER_ECOSYSTEM;
            let local_idx = ent_idx % ENTITIES_PER_ECOSYSTEM;
            // Pastikan semua 330 peran terpakai minimal 3 entitas (1020 = 3 * 330 + 30)
            let role_idx = ent_idx % NUM_ROLES;
            // Penugasan klaster deterministik (bukan hash)
            let cluster_id = ((eco_idx + local_idx / 4) % NUM_CLUSTERS) as u8;
            let eco = &ECOSYSTEMS[eco_idx];
            let lang_band = ((ent_idx + eco_idx * 2) % 6) as u8;
            let cap = eco.base_capacity / (ENTITIES_PER_ECOSYSTEM as f64)
                * (0.85 + 0.01 * (local_idx as f64));
            let skill = 0.30 + 0.02 * ((local_idx + eco_idx) % 30) as f64;
            let peripheral_flag = cluster_id >= 6;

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
                language_band: lang_band,
                skill_level: skill,
                peripheral_flag,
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
            (EcoDomain::Reception, EcoDomain::Housing)
            | (EcoDomain::Housing, EcoDomain::Sponsorship)
            | (EcoDomain::Sponsorship, EcoDomain::Housing) => RouteKind::HousingRoute,
            (EcoDomain::Reception, EcoDomain::Language)
            | (EcoDomain::Language, EcoDomain::Schooling)
            | (EcoDomain::Sponsorship, EcoDomain::Language) => RouteKind::LanguageRoute,
            (EcoDomain::Language, EcoDomain::Employment)
            | (EcoDomain::Employment, EcoDomain::Support)
            | (EcoDomain::Support, EcoDomain::Employment) => RouteKind::JobRoute,
            (EcoDomain::Housing, EcoDomain::Housing)
            | (EcoDomain::Employment, EcoDomain::Employment)
                if a.cluster_id == b.cluster_id =>
            {
                RouteKind::CapacityConflict
            }
            _ if a.cluster_id == b.cluster_id => RouteKind::SharedCluster,
            _ => RouteKind::NoProcessRoute,
        }
    }
}
