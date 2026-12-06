pub const NUM_ENTITIES: usize = 1020;
pub const NUM_ROLES: usize = 330;
pub const NUM_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;
pub const DIRECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,039,380
pub const NUM_TIME_STEPS: usize = 630;
pub const NUM_STAGES: usize = 165;
pub const NUM_SUPPLY_CLUSTERS: usize = 10;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum PairRelation {
    NoProcessRoute = 0,
    SharedSupplier = 1,
    AllocationQuota = 2,
    TransferRoute = 3,
    EmergencyLane = 4,
    ExpiryDependency = 5,
}

impl PairRelation {
    pub fn as_str(self) -> &'static str {
        match self {
            Self::NoProcessRoute => "no_process_route",
            Self::SharedSupplier => "shared_supplier",
            Self::AllocationQuota => "allocation_quota",
            Self::TransferRoute => "transfer_route",
            Self::EmergencyLane => "emergency_lane",
            Self::ExpiryDependency => "expiry_dependency",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EcoTier {
    UpstreamSupplier,
    DistributorHub,
    DownstreamDispensing,
    LogisticsEmergency,
    GovernanceAudit,
}

#[derive(Clone, Debug)]
pub struct Role {
    pub id: usize,
    pub code: String,
    pub family: String,
    pub name: String,
    pub jobdesk: String,
    pub authorization: String,
    pub action: String,
}

#[derive(Clone, Debug)]
pub struct EcosystemSpec {
    pub id: usize,
    pub name: String,
    pub tier: EcoTier,
    pub cluster_id: usize,
    pub base_capacity: i64,
    pub base_shelf_life: f64,
    pub target_util: f64,
    pub objective: String,
    pub primary_metric: String,
    pub process_rule: String,
    pub demand_dist: String,
    pub batch_dist: String,
    pub shelf_life_dist: String,
    pub util_dist: String,
    pub drug_class_dist: String,
    pub control_benchmark: f64,
    pub fixture_target: f64,
}

#[derive(Clone, Debug)]
pub struct Entity {
    pub id: usize,
    pub code: String,
    pub role_id: usize,
    pub ecosystem_id: usize,
    pub cluster_id: usize,
    pub supplier_dep: f64,
    pub cold_sensitivity: f64,
    pub base_capacity: i64,
    pub initial_stock: i64,
    pub demand_weight: f64,
}

pub struct Registry {
    pub roles: Vec<Role>,
    pub ecosystems: Vec<EcosystemSpec>,
    pub entities: Vec<Entity>,
    pub eco_graph: [[PairRelation; NUM_ECOSYSTEMS]; NUM_ECOSYSTEMS],
    pub role_counts: [usize; NUM_ROLES],
    pub eco_counts: [usize; NUM_ECOSYSTEMS],
}

pub const ECOSYSTEM_NAMES: [&str; NUM_ECOSYSTEMS] = [
    "RuralPharmacies",
    "ClinicStores",
    "HospitalWards",
    "DistributorHubs",
    "SingleSourceSuppliers",
    "ManufacturingBatches",
    "ColdChainStores",
    "ColdChainVans",
    "EmergencyOrderDesks",
    "PrescriptionQueues",
    "ShortageMonitors",
    "RegionalWarehouses",
    "CustomsClearance",
    "QualityReleaseLabs",
    "SubstitutionPanels",
    "PharmacistRosters",
    "ClinicDemandForecasters",
    "HospitalFormularies",
    "PriceControlDesks",
    "ImportPermits",
    "ShelfLifeAuditors",
    "DonationPools",
    "LastMileCouriers",
    "StockTransferDesks",
    "RecallManagers",
    "MobileClinicTeams",
    "BufferStockReserves",
    "OutbreakSignals",
    "TenderCommittees",
    "PaymentSettlementDesks",
];

const FAMILY_NAMES: [&str; NUM_FAMILIES] = [
    "RuralDispensing",
    "ClinicPharmacy",
    "WardSupply",
    "HubAllocation",
    "SingleSourceOps",
    "BatchRelease",
    "ColdChainStorage",
    "ColdVanTransit",
    "EmergencyProcurement",
    "QueueTriage",
    "ShortageAlerting",
    "RegionalBuffering",
    "CustomsImport",
    "QualityAssurance",
    "TherapeuticSubstitution",
    "PharmacistScheduling",
    "DemandForecasting",
    "FormularyControl",
    "ExpiryAuditing",
    "LastMileDelivery",
    "InterStoreTransfer",
    "TenderSettlement",
];

const ROLE_ACTIONS: [&str; ROLES_PER_FAMILY] = [
    "reorder",
    "allocate",
    "dispense",
    "chill",
    "expedite",
    "transfer",
    "audit",
    "quarantine",
    "substitute",
    "forecast",
    "clear",
    "release",
    "monitor",
    "settle",
    "escalate",
];

fn classify_tier(id: usize) -> EcoTier {
    match id {
        4 | 5 | 12 | 13 | 19 | 28 => EcoTier::UpstreamSupplier,
        3 | 6 | 11 | 21 | 26 => EcoTier::DistributorHub,
        0 | 1 | 2 | 9 | 17 | 25 => EcoTier::DownstreamDispensing,
        7 | 8 | 22 | 23 => EcoTier::LogisticsEmergency,
        _ => EcoTier::GovernanceAudit,
    }
}

impl Registry {
    pub fn build() -> Self {
        let mut roles = Vec::with_capacity(NUM_ROLES);
        for (f, fam) in FAMILY_NAMES.iter().enumerate() {
            for (r, act) in ROLE_ACTIONS.iter().enumerate() {
                let id = f * ROLES_PER_FAMILY + r;
                roles.push(Role {
                    id,
                    code: format!("ROLE_{id:03}"),
                    family: (*fam).to_string(),
                    name: format!("{fam}_{act}"),
                    jobdesk: format!("Execute {act} protocol within {fam} medicine federation"),
                    authorization: format!("AUTH_{fam}_L{}", (r % 3) + 1),
                    action: (*act).to_string(),
                });
            }
        }

        let shelf_lives: [f64; NUM_ECOSYSTEMS] = [
            24.0, 28.0, 22.0, 36.0, 48.0, 52.0, 40.0, 26.0, 30.0, 20.0, 32.0, 38.0, 44.0, 42.0,
            34.0, 28.0, 30.0, 32.0, 40.0, 45.0, 25.0, 22.0, 24.0, 26.0, 18.0, 20.0, 46.0, 24.0,
            40.0, 36.0,
        ];

        let mut ecosystems = Vec::with_capacity(NUM_ECOSYSTEMS);
        for (e, name) in ECOSYSTEM_NAMES.iter().enumerate() {
            let tier = classify_tier(e);
            let cluster_id = e % NUM_SUPPLY_CLUSTERS;
            let base_cap = 32 + ((e * 7) % 29) as i64;
            let util = 0.50 + (((e * 5) % 25) as f64) * 0.01;
            ecosystems.push(EcosystemSpec {
                id: e,
                name: (*name).to_string(),
                tier,
                cluster_id,
                base_capacity: base_cap,
                base_shelf_life: shelf_lives[e],
                target_util: util,
                objective: format!("Prevent cascading stockouts and expiry in {name}"),
                primary_metric: format!("{name}_fill_rate"),
                process_rule: format!("RULE_MEITHEAL_{e:02}"),
                demand_dist: "Poisson(lambda_rx)".to_string(),
                batch_dist: "LogNormal(mu_batch, sigma_batch)".to_string(),
                shelf_life_dist: "Weibull(shape_shelf, scale_ticks)".to_string(),
                util_dist: "Beta(alpha_util, beta_util)".to_string(),
                drug_class_dist: "Categorical(critical, chronic, cold_chain, general)".to_string(),
                control_benchmark: 110.0 + (e as f64) * 7.8 + (cluster_id as f64) * 3.4,
                fixture_target: (base_cap as f64) * util,
            });
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        let mut role_counts = [0usize; NUM_ROLES];
        let mut eco_counts = [0usize; NUM_ECOSYSTEMS];

        for i in 0..NUM_ENTITIES {
            let eco_id = i / ENTITIES_PER_ECO;
            let local_idx = i % ENTITIES_PER_ECO;
            let role_id = i % NUM_ROLES;
            let eco = &ecosystems[eco_id];
            let cap = eco.base_capacity + (local_idx % 9) as i64;
            let init_stock = ((cap as f64) * (0.42 + ((local_idx % 5) as f64) * 0.08)) as i64;
            let init_stock = init_stock.min(cap).max(4);
            let supplier_dep = 0.55 + ((i % 7) as f64) * 0.06;
            let cold_sens = if eco_id == 6 || eco_id == 7 || (i % 4 == 0) {
                0.85
            } else {
                0.35
            };
            entities.push(Entity {
                id: i,
                code: format!("ENT_{i:04}"),
                role_id,
                ecosystem_id: eco_id,
                cluster_id: eco.cluster_id,
                supplier_dep,
                cold_sensitivity: cold_sens,
                base_capacity: cap,
                initial_stock: init_stock,
                demand_weight: 0.70 + (((i * 11) % 35) as f64) * 0.015,
            });
            role_counts[role_id] += 1;
            eco_counts[eco_id] += 1;
        }

        let mut eco_graph = [[PairRelation::NoProcessRoute; NUM_ECOSYSTEMS]; NUM_ECOSYSTEMS];
        for (a, row) in eco_graph.iter_mut().enumerate() {
            let ta = ecosystems[a].tier;
            let ca = ecosystems[a].cluster_id;
            for (b, cell) in row.iter_mut().enumerate() {
                if a == b {
                    *cell = PairRelation::SharedSupplier;
                    continue;
                }
                let tb = ecosystems[b].tier;
                let cb = ecosystems[b].cluster_id;
                let rel = if ta == EcoTier::UpstreamSupplier && tb == EcoTier::DistributorHub {
                    PairRelation::AllocationQuota
                } else if ta == EcoTier::DistributorHub && tb == EcoTier::DownstreamDispensing {
                    PairRelation::AllocationQuota
                } else if ta == EcoTier::LogisticsEmergency
                    && (tb == EcoTier::DownstreamDispensing || tb == EcoTier::DistributorHub)
                {
                    if a == 8 {
                        PairRelation::EmergencyLane
                    } else {
                        PairRelation::TransferRoute
                    }
                } else if (a == 6 || a == 20 || a == 24)
                    && (tb == EcoTier::DownstreamDispensing || tb == EcoTier::DistributorHub)
                {
                    PairRelation::ExpiryDependency
                } else if ca == cb {
                    PairRelation::SharedSupplier
                } else {
                    PairRelation::NoProcessRoute
                };
                *cell = rel;
            }
        }

        Self {
            roles,
            ecosystems,
            entities,
            eco_graph,
            role_counts,
            eco_counts,
        }
    }
}
