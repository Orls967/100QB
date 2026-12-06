use crate::registry::{EcoTier, PairRelation, Registry, NUM_ECOSYSTEMS};
use crate::stock::{CapacityLevel, DisruptionProfile};

#[derive(Clone, Debug)]
pub struct EcoDomainDef {
    pub id: usize,
    pub name: &'static str,
    pub objective: &'static str,
    pub primary_metric: &'static str,
    pub process_rule: &'static str,
    pub demand_dist: &'static str,
    pub batch_dist: &'static str,
    pub shelf_life_dist: &'static str,
    pub util_dist: &'static str,
    pub drug_class_dist: &'static str,
    pub single_source_exposure: f64,
    pub cold_chain_share: f64,
    pub safety_buffer_target: f64,
    pub emergency_elasticity: f64,
    pub expiry_decay_rate: f64,
    pub transfer_willingness: f64,
    pub fixture_min_score: f64,
}

#[derive(Clone, Debug)]
pub struct EcoBenchmarkResult {
    pub eco_id: usize,
    pub name: &'static str,
    pub control_score: f64,
    pub fill_rate_est: f64,
    pub expiry_risk: f64,
    pub fixture_valid: bool,
}

pub const DOMAIN_CATALOG: [EcoDomainDef; NUM_ECOSYSTEMS] = [
    EcoDomainDef {
        id: 0,
        name: "RuralPharmacies",
        objective: "Prevent cascading rural pharmacy stockouts under single-source disruption",
        primary_metric: "rural_rx_fill_rate",
        process_rule: "RULE_MEITHEAL_00_RURAL",
        demand_dist: "Poisson(rural_rx_lambda)",
        batch_dist: "LogNormal(rural_lot)",
        shelf_life_dist: "Weibull(1.9, 24.0)",
        util_dist: "Beta(2.5, 2.3)",
        drug_class_dist: "Categorical(critical, chronic, cold_chain, general)",
        single_source_exposure: 0.88,
        cold_chain_share: 0.25,
        safety_buffer_target: 0.55,
        emergency_elasticity: 0.72,
        expiry_decay_rate: 0.042,
        transfer_willingness: 0.80,
        fixture_min_score: 110.0,
    },
    EcoDomainDef {
        id: 1,
        name: "ClinicStores",
        objective: "Maintain outpatient clinic essential medicine continuity",
        primary_metric: "clinic_rx_fill_rate",
        process_rule: "RULE_MEITHEAL_01_CLINIC",
        demand_dist: "Poisson(clinic_rx_lambda)",
        batch_dist: "LogNormal(clinic_lot)",
        shelf_life_dist: "Weibull(1.9, 28.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(critical, chronic, cold_chain, general)",
        single_source_exposure: 0.76,
        cold_chain_share: 0.30,
        safety_buffer_target: 0.52,
        emergency_elasticity: 0.68,
        expiry_decay_rate: 0.036,
        transfer_willingness: 0.78,
        fixture_min_score: 115.0,
    },
    EcoDomainDef {
        id: 2,
        name: "HospitalWards",
        objective: "Protect acute hospital ward critical medicine availability",
        primary_metric: "ward_critical_fill_rate",
        process_rule: "RULE_MEITHEAL_02_WARD",
        demand_dist: "Poisson(ward_rx_lambda)",
        batch_dist: "LogNormal(ward_lot)",
        shelf_life_dist: "Weibull(1.9, 22.0)",
        util_dist: "Beta(2.7, 2.1)",
        drug_class_dist: "Categorical(critical_dominant)",
        single_source_exposure: 0.82,
        cold_chain_share: 0.42,
        safety_buffer_target: 0.65,
        emergency_elasticity: 0.90,
        expiry_decay_rate: 0.045,
        transfer_willingness: 0.64,
        fixture_min_score: 120.0,
    },
    EcoDomainDef {
        id: 3,
        name: "DistributorHubs",
        objective: "Allocate incoming batches across downstream quotas without cascade",
        primary_metric: "hub_quota_fulfillment",
        process_rule: "RULE_MEITHEAL_03_HUB",
        demand_dist: "Poisson(hub_order_lambda)",
        batch_dist: "LogNormal(hub_pallet)",
        shelf_life_dist: "Weibull(2.0, 36.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(mixed_hub)",
        single_source_exposure: 0.92,
        cold_chain_share: 0.35,
        safety_buffer_target: 0.60,
        emergency_elasticity: 0.75,
        expiry_decay_rate: 0.028,
        transfer_willingness: 0.85,
        fixture_min_score: 125.0,
    },
    EcoDomainDef {
        id: 4,
        name: "SingleSourceSuppliers",
        objective: "Model upstream single-supplier uptime and disruption propagation",
        primary_metric: "supplier_uptime_ratio",
        process_rule: "RULE_MEITHEAL_04_SUPPLIER",
        demand_dist: "Poisson(cluster_order_lambda)",
        batch_dist: "LogNormal(plant_batch)",
        shelf_life_dist: "Weibull(2.1, 48.0)",
        util_dist: "Beta(2.9, 1.9)",
        drug_class_dist: "Categorical(api_bulk)",
        single_source_exposure: 0.98,
        cold_chain_share: 0.28,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.40,
        expiry_decay_rate: 0.020,
        transfer_willingness: 0.50,
        fixture_min_score: 130.0,
    },
    EcoDomainDef {
        id: 5,
        name: "ManufacturingBatches",
        objective: "Schedule batch production runs with lead-time and recall risk",
        primary_metric: "batch_release_on_time",
        process_rule: "RULE_MEITHEAL_05_BATCH",
        demand_dist: "Poisson(batch_req_lambda)",
        batch_dist: "LogNormal(lot_size)",
        shelf_life_dist: "Weibull(2.2, 52.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(finished_dose)",
        single_source_exposure: 0.85,
        cold_chain_share: 0.22,
        safety_buffer_target: 0.48,
        emergency_elasticity: 0.45,
        expiry_decay_rate: 0.019,
        transfer_willingness: 0.55,
        fixture_min_score: 135.0,
    },
    EcoDomainDef {
        id: 6,
        name: "ColdChainStores",
        objective: "Preserve temperature-sensitive biologics and prevent thermal expiry",
        primary_metric: "cold_store_integrity_ratio",
        process_rule: "RULE_MEITHEAL_06_COLDSTORE",
        demand_dist: "Poisson(cold_draw_lambda)",
        batch_dist: "LogNormal(chilled_lot)",
        shelf_life_dist: "Weibull(1.8, 40.0)",
        util_dist: "Beta(2.7, 2.1)",
        drug_class_dist: "Categorical(cold_chain_dominant)",
        single_source_exposure: 0.78,
        cold_chain_share: 0.95,
        safety_buffer_target: 0.62,
        emergency_elasticity: 0.82,
        expiry_decay_rate: 0.055,
        transfer_willingness: 0.60,
        fixture_min_score: 140.0,
    },
    EcoDomainDef {
        id: 7,
        name: "ColdChainVans",
        objective: "Dispatch chilled last-mile and hub-to-clinic transport",
        primary_metric: "cold_van_on_time_rate",
        process_rule: "RULE_MEITHEAL_07_COLDVAN",
        demand_dist: "Poisson(van_route_lambda)",
        batch_dist: "LogNormal(van_cargo)",
        shelf_life_dist: "Weibull(1.8, 26.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(chilled_transit)",
        single_source_exposure: 0.65,
        cold_chain_share: 0.90,
        safety_buffer_target: 0.45,
        emergency_elasticity: 0.85,
        expiry_decay_rate: 0.048,
        transfer_willingness: 0.88,
        fixture_min_score: 145.0,
    },
    EcoDomainDef {
        id: 8,
        name: "EmergencyOrderDesks",
        objective: "Execute fast-track emergency orders at premium credit cost",
        primary_metric: "emergency_response_tick",
        process_rule: "RULE_MEITHEAL_08_EMERGENCY",
        demand_dist: "Poisson(emergency_trig_lambda)",
        batch_dist: "LogNormal(air_courier_lot)",
        shelf_life_dist: "Weibull(1.9, 30.0)",
        util_dist: "Beta(2.4, 2.4)",
        drug_class_dist: "Categorical(critical_dominant)",
        single_source_exposure: 0.50,
        cold_chain_share: 0.40,
        safety_buffer_target: 0.40,
        emergency_elasticity: 0.98,
        expiry_decay_rate: 0.033,
        transfer_willingness: 0.90,
        fixture_min_score: 150.0,
    },
    EcoDomainDef {
        id: 9,
        name: "PrescriptionQueues",
        objective: "Process arriving patient prescriptions without multi-tick backlog",
        primary_metric: "queue_fill_rate",
        process_rule: "RULE_MEITHEAL_09_QUEUE",
        demand_dist: "Poisson(rx_arrival_lambda)",
        batch_dist: "LogNormal(dispense_pack)",
        shelf_life_dist: "Weibull(1.8, 20.0)",
        util_dist: "Beta(2.5, 2.3)",
        drug_class_dist: "Categorical(outpatient_mix)",
        single_source_exposure: 0.80,
        cold_chain_share: 0.28,
        safety_buffer_target: 0.54,
        emergency_elasticity: 0.76,
        expiry_decay_rate: 0.044,
        transfer_willingness: 0.74,
        fixture_min_score: 155.0,
    },
    EcoDomainDef {
        id: 10,
        name: "ShortageMonitors",
        objective: "Detect cascading stockout signals across supply clusters",
        primary_metric: "shortage_detection_latency",
        process_rule: "RULE_MEITHEAL_10_MONITOR",
        demand_dist: "Poisson(alert_scan_lambda)",
        batch_dist: "LogNormal(telemetry_window)",
        shelf_life_dist: "Weibull(2.0, 32.0)",
        util_dist: "Beta(2.7, 2.1)",
        drug_class_dist: "Categorical(monitored_all)",
        single_source_exposure: 0.70,
        cold_chain_share: 0.32,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.70,
        expiry_decay_rate: 0.030,
        transfer_willingness: 0.75,
        fixture_min_score: 160.0,
    },
    EcoDomainDef {
        id: 11,
        name: "RegionalWarehouses",
        objective: "Buffer regional multi-cluster inventory against customs delays",
        primary_metric: "regional_buffer_coverage",
        process_rule: "RULE_MEITHEAL_11_WAREHOUSE",
        demand_dist: "Poisson(regional_draw_lambda)",
        batch_dist: "LogNormal(pallet_lot)",
        shelf_life_dist: "Weibull(2.0, 38.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(regional_mix)",
        single_source_exposure: 0.84,
        cold_chain_share: 0.34,
        safety_buffer_target: 0.64,
        emergency_elasticity: 0.62,
        expiry_decay_rate: 0.027,
        transfer_willingness: 0.82,
        fixture_min_score: 165.0,
    },
    EcoDomainDef {
        id: 12,
        name: "CustomsClearance",
        objective: "Clear imported essential medicine batches with delay sensitivity",
        primary_metric: "customs_clearance_tick",
        process_rule: "RULE_MEITHEAL_12_CUSTOMS",
        demand_dist: "Poisson(import_manifest_lambda)",
        batch_dist: "LogNormal(container_lot)",
        shelf_life_dist: "Weibull(2.1, 44.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(imported_api)",
        single_source_exposure: 0.90,
        cold_chain_share: 0.30,
        safety_buffer_target: 0.45,
        emergency_elasticity: 0.55,
        expiry_decay_rate: 0.024,
        transfer_willingness: 0.50,
        fixture_min_score: 170.0,
    },
    EcoDomainDef {
        id: 13,
        name: "QualityReleaseLabs",
        objective: "Verify batch potency and isolate recalled lots before dispatch",
        primary_metric: "qa_batch_pass_rate",
        process_rule: "RULE_MEITHEAL_13_QALAB",
        demand_dist: "Poisson(qa_sample_lambda)",
        batch_dist: "LogNormal(assay_lot)",
        shelf_life_dist: "Weibull(2.0, 42.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(qa_tested)",
        single_source_exposure: 0.72,
        cold_chain_share: 0.36,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.58,
        expiry_decay_rate: 0.025,
        transfer_willingness: 0.60,
        fixture_min_score: 175.0,
    },
    EcoDomainDef {
        id: 14,
        name: "SubstitutionPanels",
        objective: "Authorize therapeutic alternatives during primary stockouts",
        primary_metric: "substitution_approval_rate",
        process_rule: "RULE_MEITHEAL_14_SUBST",
        demand_dist: "Poisson(subst_req_lambda)",
        batch_dist: "LogNormal(alt_dose_lot)",
        shelf_life_dist: "Weibull(1.9, 34.0)",
        util_dist: "Beta(2.5, 2.3)",
        drug_class_dist: "Categorical(therapeutic_alt)",
        single_source_exposure: 0.45,
        cold_chain_share: 0.20,
        safety_buffer_target: 0.48,
        emergency_elasticity: 0.72,
        expiry_decay_rate: 0.029,
        transfer_willingness: 0.76,
        fixture_min_score: 180.0,
    },
    EcoDomainDef {
        id: 15,
        name: "PharmacistRosters",
        objective: "Allocate pharmacist dispensing and verification capacity",
        primary_metric: "roster_dispense_throughput",
        process_rule: "RULE_MEITHEAL_15_ROSTER",
        demand_dist: "Poisson(shift_rx_lambda)",
        batch_dist: "LogNormal(shift_capacity)",
        shelf_life_dist: "Weibull(1.9, 28.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(dispensed_all)",
        single_source_exposure: 0.60,
        cold_chain_share: 0.26,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.74,
        expiry_decay_rate: 0.034,
        transfer_willingness: 0.70,
        fixture_min_score: 185.0,
    },
    EcoDomainDef {
        id: 16,
        name: "ClinicDemandForecasters",
        objective: "Forecast clinic prescription trends while bounding over-order risk",
        primary_metric: "forecast_accuracy_ratio",
        process_rule: "RULE_MEITHEAL_16_FORECAST",
        demand_dist: "Poisson(forecast_horizon_lambda)",
        batch_dist: "LogNormal(forecast_order)",
        shelf_life_dist: "Weibull(1.9, 30.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(forecast_mix)",
        single_source_exposure: 0.74,
        cold_chain_share: 0.28,
        safety_buffer_target: 0.58,
        emergency_elasticity: 0.65,
        expiry_decay_rate: 0.032,
        transfer_willingness: 0.72,
        fixture_min_score: 190.0,
    },
    EcoDomainDef {
        id: 17,
        name: "HospitalFormularies",
        objective: "Enforce formulary compliance and critical drug tiering",
        primary_metric: "formulary_adherence_ratio",
        process_rule: "RULE_MEITHEAL_17_FORMULARY",
        demand_dist: "Poisson(formulary_rx_lambda)",
        batch_dist: "LogNormal(ward_pack)",
        shelf_life_dist: "Weibull(1.9, 32.0)",
        util_dist: "Beta(2.7, 2.1)",
        drug_class_dist: "Categorical(formulary_core)",
        single_source_exposure: 0.78,
        cold_chain_share: 0.34,
        safety_buffer_target: 0.60,
        emergency_elasticity: 0.80,
        expiry_decay_rate: 0.031,
        transfer_willingness: 0.68,
        fixture_min_score: 195.0,
    },
    EcoDomainDef {
        id: 18,
        name: "PriceControlDesks",
        objective: "Regulate emergency procurement premiums and unit credit caps",
        primary_metric: "unit_cost_stability",
        process_rule: "RULE_MEITHEAL_18_PRICE",
        demand_dist: "Poisson(tender_price_lambda)",
        batch_dist: "LogNormal(contract_lot)",
        shelf_life_dist: "Weibull(2.0, 40.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(price_capped)",
        single_source_exposure: 0.82,
        cold_chain_share: 0.22,
        safety_buffer_target: 0.52,
        emergency_elasticity: 0.50,
        expiry_decay_rate: 0.026,
        transfer_willingness: 0.66,
        fixture_min_score: 200.0,
    },
    EcoDomainDef {
        id: 19,
        name: "ImportPermits",
        objective: "Manage import quota permits for secondary suppliers",
        primary_metric: "permit_turnaround_tick",
        process_rule: "RULE_MEITHEAL_19_PERMIT",
        demand_dist: "Poisson(permit_app_lambda)",
        batch_dist: "LogNormal(import_quota)",
        shelf_life_dist: "Weibull(2.1, 45.0)",
        util_dist: "Beta(2.7, 2.1)",
        drug_class_dist: "Categorical(secondary_import)",
        single_source_exposure: 0.60,
        cold_chain_share: 0.25,
        safety_buffer_target: 0.48,
        emergency_elasticity: 0.64,
        expiry_decay_rate: 0.023,
        transfer_willingness: 0.58,
        fixture_min_score: 205.0,
    },
    EcoDomainDef {
        id: 20,
        name: "ShelfLifeAuditors",
        objective: "Audit near-expiry batches for FEFO redistribution",
        primary_metric: "fefo_recovery_ratio",
        process_rule: "RULE_MEITHEAL_20_SHELFLIFE",
        demand_dist: "Poisson(audit_scan_lambda)",
        batch_dist: "LogNormal(batch_age)",
        shelf_life_dist: "Weibull(1.8, 25.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(near_expiry_mix)",
        single_source_exposure: 0.68,
        cold_chain_share: 0.48,
        safety_buffer_target: 0.52,
        emergency_elasticity: 0.62,
        expiry_decay_rate: 0.046,
        transfer_willingness: 0.92,
        fixture_min_score: 210.0,
    },
    EcoDomainDef {
        id: 21,
        name: "DonationPools",
        objective: "Buffer supplemental donated stock for acute rural gaps",
        primary_metric: "donation_pool_fill_share",
        process_rule: "RULE_MEITHEAL_21_DONATION",
        demand_dist: "Poisson(pool_draw_lambda)",
        batch_dist: "LogNormal(donated_lot)",
        shelf_life_dist: "Weibull(1.8, 22.0)",
        util_dist: "Beta(2.4, 2.4)",
        drug_class_dist: "Categorical(donated_mix)",
        single_source_exposure: 0.40,
        cold_chain_share: 0.24,
        safety_buffer_target: 0.46,
        emergency_elasticity: 0.70,
        expiry_decay_rate: 0.045,
        transfer_willingness: 0.86,
        fixture_min_score: 215.0,
    },
    EcoDomainDef {
        id: 22,
        name: "LastMileCouriers",
        objective: "Deliver urgent stock to remote rural pharmacies",
        primary_metric: "last_mile_delivery_rate",
        process_rule: "RULE_MEITHEAL_22_COURIER",
        demand_dist: "Poisson(courier_drop_lambda)",
        batch_dist: "LogNormal(parcel_load)",
        shelf_life_dist: "Weibull(1.9, 24.0)",
        util_dist: "Beta(2.5, 2.3)",
        drug_class_dist: "Categorical(rural_parcel)",
        single_source_exposure: 0.70,
        cold_chain_share: 0.30,
        safety_buffer_target: 0.44,
        emergency_elasticity: 0.88,
        expiry_decay_rate: 0.040,
        transfer_willingness: 0.84,
        fixture_min_score: 220.0,
    },
    EcoDomainDef {
        id: 23,
        name: "StockTransferDesks",
        objective: "Coordinate inter-pharmacy transfers balancing recipient relief and donor depletion",
        primary_metric: "transfer_net_relief",
        process_rule: "RULE_MEITHEAL_23_TRANSFER",
        demand_dist: "Poisson(transfer_req_lambda)",
        batch_dist: "LogNormal(transfer_lot)",
        shelf_life_dist: "Weibull(1.9, 26.0)",
        util_dist: "Beta(2.6, 2.2)",
        drug_class_dist: "Categorical(transfer_mix)",
        single_source_exposure: 0.62,
        cold_chain_share: 0.28,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.78,
        expiry_decay_rate: 0.038,
        transfer_willingness: 0.96,
        fixture_min_score: 225.0,
    },
    EcoDomainDef {
        id: 24,
        name: "RecallManagers",
        objective: "Quarantine defective manufacturing batches across the federation",
        primary_metric: "recall_containment_speed",
        process_rule: "RULE_MEITHEAL_24_RECALL",
        demand_dist: "Poisson(recall_event_lambda)",
        batch_dist: "LogNormal(recalled_lot)",
        shelf_life_dist: "Weibull(1.7, 18.0)",
        util_dist: "Beta(2.3, 2.5)",
        drug_class_dist: "Categorical(quarantined)",
        single_source_exposure: 0.86,
        cold_chain_share: 0.35,
        safety_buffer_target: 0.42,
        emergency_elasticity: 0.82,
        expiry_decay_rate: 0.052,
        transfer_willingness: 0.40,
        fixture_min_score: 230.0,
    },
    EcoDomainDef {
        id: 25,
        name: "MobileClinicTeams",
        objective: "Serve dispersed rural populations with portable medicine kits",
        primary_metric: "mobile_kit_fill_rate",
        process_rule: "RULE_MEITHEAL_25_MOBILE",
        demand_dist: "Poisson(outreach_rx_lambda)",
        batch_dist: "LogNormal(mobile_kit)",
        shelf_life_dist: "Weibull(1.8, 20.0)",
        util_dist: "Beta(2.4, 2.4)",
        drug_class_dist: "Categorical(field_kit)",
        single_source_exposure: 0.75,
        cold_chain_share: 0.32,
        safety_buffer_target: 0.48,
        emergency_elasticity: 0.74,
        expiry_decay_rate: 0.046,
        transfer_willingness: 0.76,
        fixture_min_score: 235.0,
    },
    EcoDomainDef {
        id: 26,
        name: "BufferStockReserves",
        objective: "Hold strategic emergency reserves against prolonged supplier outages",
        primary_metric: "buffer_stock_utilization_ratio",
        process_rule: "RULE_MEITHEAL_26_BUFFER",
        demand_dist: "Poisson(reserve_draw_lambda)",
        batch_dist: "LogNormal(reserve_pallet)",
        shelf_life_dist: "Weibull(2.1, 46.0)",
        util_dist: "Beta(2.9, 1.9)",
        drug_class_dist: "Categorical(strategic_core)",
        single_source_exposure: 0.64,
        cold_chain_share: 0.30,
        safety_buffer_target: 0.78,
        emergency_elasticity: 0.60,
        expiry_decay_rate: 0.022,
        transfer_willingness: 0.88,
        fixture_min_score: 240.0,
    },
    EcoDomainDef {
        id: 27,
        name: "OutbreakSignals",
        objective: "Trigger early demand-surge alerts for epidemic clusters",
        primary_metric: "outbreak_lead_response",
        process_rule: "RULE_MEITHEAL_27_OUTBREAK",
        demand_dist: "Poisson(surge_signal_lambda)",
        batch_dist: "LogNormal(surge_order)",
        shelf_life_dist: "Weibull(1.9, 24.0)",
        util_dist: "Beta(2.5, 2.3)",
        drug_class_dist: "Categorical(outbreak_kit)",
        single_source_exposure: 0.80,
        cold_chain_share: 0.38,
        safety_buffer_target: 0.62,
        emergency_elasticity: 0.92,
        expiry_decay_rate: 0.041,
        transfer_willingness: 0.82,
        fixture_min_score: 245.0,
    },
    EcoDomainDef {
        id: 28,
        name: "TenderCommittees",
        objective: "Qualify primary and secondary suppliers under tender rules",
        primary_metric: "tender_award_resilience",
        process_rule: "RULE_MEITHEAL_28_TENDER",
        demand_dist: "Poisson(tender_cycle_lambda)",
        batch_dist: "LogNormal(contract_volume)",
        shelf_life_dist: "Weibull(2.0, 40.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(tender_all)",
        single_source_exposure: 0.70,
        cold_chain_share: 0.24,
        safety_buffer_target: 0.54,
        emergency_elasticity: 0.56,
        expiry_decay_rate: 0.025,
        transfer_willingness: 0.62,
        fixture_min_score: 250.0,
    },
    EcoDomainDef {
        id: 29,
        name: "PaymentSettlementDesks",
        objective: "Settle replenishment and emergency order credits across hubs",
        primary_metric: "settlement_clearance_rate",
        process_rule: "RULE_MEITHEAL_29_SETTLE",
        demand_dist: "Poisson(invoice_lambda)",
        batch_dist: "LogNormal(credit_amount)",
        shelf_life_dist: "Weibull(2.0, 36.0)",
        util_dist: "Beta(2.8, 2.0)",
        drug_class_dist: "Categorical(settled_orders)",
        single_source_exposure: 0.55,
        cold_chain_share: 0.20,
        safety_buffer_target: 0.50,
        emergency_elasticity: 0.66,
        expiry_decay_rate: 0.027,
        transfer_willingness: 0.70,
        fixture_min_score: 255.0,
    },
];

pub fn evaluate_ecosystem_benchmarks(reg: &Registry) -> Vec<EcoBenchmarkResult> {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    for (e, def) in DOMAIN_CATALOG.iter().enumerate() {
        let spec = &reg.ecosystems[e];
        let fill_est = (0.94 - def.single_source_exposure * 0.14 + def.safety_buffer_target * 0.12)
            .clamp(0.45, 0.99);
        let exp_risk = def.expiry_decay_rate * (1.0 + def.cold_chain_share * 0.35);
        let score = spec.control_benchmark + fill_est * 30.0 - exp_risk * 45.0;
        let valid = score >= def.fixture_min_score * 0.8 && fill_est > 0.0 && exp_risk > 0.0;
        out.push(EcoBenchmarkResult {
            eco_id: e,
            name: def.name,
            control_score: score,
            fill_rate_est: fill_est,
            expiry_risk: exp_risk,
            fixture_valid: valid,
        });
    }
    out
}

pub fn verify_ecosystem_distinctness(benches: &[EcoBenchmarkResult]) -> Result<usize, String> {
    let mut seen = std::collections::HashSet::with_capacity(benches.len());
    for b in benches {
        seen.insert(format!("{:.4}", b.control_score));
    }
    if seen.len() < 20 {
        return Err(format!("insufficient distinct benchmarks: {}", seen.len()));
    }
    Ok(seen.len())
}

pub fn verify_all_ecosystem_fixtures(reg: &Registry) -> Result<usize, String> {
    let benches = evaluate_ecosystem_benchmarks(reg);
    let mut passed = 0usize;
    for (e, b) in benches.iter().enumerate() {
        if DOMAIN_CATALOG[e].name != reg.ecosystems[e].name {
            return Err(format!("ecosystem name mismatch at {e}"));
        }
        if !b.fixture_valid {
            return Err(format!("ecosystem fixture invalid at {e} ({})", b.name));
        }
        passed += 1;
    }
    Ok(passed)
}

#[derive(Clone, Debug)]
pub struct EcoMatrixCell {
    pub from_eco: usize,
    pub to_eco: usize,
    pub relation: PairRelation,
    pub weight: f64,
}

pub fn build_eco_interaction_matrix(reg: &Registry) -> Vec<EcoMatrixCell> {
    let mut cells = Vec::with_capacity(NUM_ECOSYSTEMS * NUM_ECOSYSTEMS);
    for (a, def_a) in DOMAIN_CATALOG.iter().enumerate() {
        for (b, def_b) in DOMAIN_CATALOG.iter().enumerate() {
            let rel = reg.eco_graph[a][b];
            let w = match rel {
                PairRelation::AllocationQuota => 0.88 * def_a.single_source_exposure,
                PairRelation::EmergencyLane => 0.92 * def_b.emergency_elasticity,
                PairRelation::TransferRoute => 0.78 * def_a.transfer_willingness,
                PairRelation::ExpiryDependency => 0.70 * def_b.cold_chain_share,
                PairRelation::SharedSupplier => 0.55,
                PairRelation::NoProcessRoute => 0.10,
            };
            cells.push(EcoMatrixCell {
                from_eco: a,
                to_eco: b,
                relation: rel,
                weight: w,
            });
        }
    }
    cells
}

pub fn compute_supply_readiness(
    reg: &Registry,
    cap_lvl: CapacityLevel,
    d: DisruptionProfile,
) -> [f64; NUM_ECOSYSTEMS] {
    let mult = cap_lvl.multiplier();
    let mut scores = [0.0f64; NUM_ECOSYSTEMS];
    for (e, score) in scores.iter_mut().enumerate() {
        let def = &DOMAIN_CATALOG[e];
        let mut pen = 1.0 + def.single_source_exposure * 0.25;
        if d == DisruptionProfile::D1SupplierOutage && reg.ecosystems[e].tier == EcoTier::DownstreamDispensing {
            pen *= 1.45;
        } else if d == DisruptionProfile::D4ColdChainFailure && def.cold_chain_share > 0.5 {
            pen *= 1.50;
        }
        *score = (def.safety_buffer_target * 45.0 + def.emergency_elasticity * 35.0) * mult / pen;
    }
    scores
}

#[derive(Clone, Debug)]
pub struct DisruptionCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub start_tick: usize,
    pub duration_ticks: usize,
    pub affected_clusters: usize,
    pub demand_mult: f64,
    pub quota_mult: f64,
    pub cold_fail: bool,
    pub description: &'static str,
}

pub const DISRUPTION_CATALOG: [DisruptionCatalogEntry; 10] = [
    DisruptionCatalogEntry {
        id: 0,
        code: "D0_Nominal",
        start_tick: 0,
        duration_ticks: 0,
        affected_clusters: 0,
        demand_mult: 1.00,
        quota_mult: 1.00,
        cold_fail: false,
        description: "Nominal baseline without additional disruptions",
    },
    DisruptionCatalogEntry {
        id: 1,
        code: "D1_SupplierOutage",
        start_tick: 180,
        duration_ticks: 40,
        affected_clusters: 5,
        demand_mult: 1.00,
        quota_mult: 0.00,
        cold_fail: false,
        description: "Single-source supplier outage cascading to downstream hubs and stores",
    },
    DisruptionCatalogEntry {
        id: 2,
        code: "D2_BatchQualityRecall",
        start_tick: 240,
        duration_ticks: 20,
        affected_clusters: 1,
        demand_mult: 1.00,
        quota_mult: 1.00,
        cold_fail: false,
        description: "Batch quality recall quarantining cluster 2 stock",
    },
    DisruptionCatalogEntry {
        id: 3,
        code: "D3_DemandSurge",
        start_tick: 100,
        duration_ticks: 50,
        affected_clusters: 10,
        demand_mult: 1.65,
        quota_mult: 1.00,
        cold_fail: false,
        description: "Outbreak signal prescription demand surge for 50 ticks",
    },
    DisruptionCatalogEntry {
        id: 4,
        code: "D4_ColdChainFailure",
        start_tick: 150,
        duration_ticks: 30,
        affected_clusters: 3,
        demand_mult: 1.00,
        quota_mult: 1.00,
        cold_fail: true,
        description: "Cold-chain failure accelerating expiry on clusters 0..2",
    },
    DisruptionCatalogEntry {
        id: 5,
        code: "D5_CustomsDelay",
        start_tick: 210,
        duration_ticks: 210,
        affected_clusters: 10,
        demand_mult: 1.00,
        quota_mult: 1.00,
        cold_fail: false,
        description: "Customs import delay adding +4 lead-time ticks for one cycle",
    },
    DisruptionCatalogEntry {
        id: 6,
        code: "D6_RuralTransportDisruption",
        start_tick: 140,
        duration_ticks: 40,
        affected_clusters: 10,
        demand_mult: 1.00,
        quota_mult: 0.75,
        cold_fail: false,
        description: "Rural courier disruption reducing delivered quota by 25%",
    },
    DisruptionCatalogEntry {
        id: 7,
        code: "D7_ForecastBias",
        start_tick: 210,
        duration_ticks: 210,
        affected_clusters: 10,
        demand_mult: 1.00,
        quota_mult: 1.00,
        cold_fail: false,
        description: "Biased demand forecast inflating POL_7 reorder targets",
    },
    DisruptionCatalogEntry {
        id: 8,
        code: "D8_TenderFailure",
        start_tick: 210,
        duration_ticks: 210,
        affected_clusters: 10,
        demand_mult: 1.00,
        quota_mult: 0.65,
        cold_fail: false,
        description: "Tender failure cutting quota supply by 35% for one cycle",
    },
    DisruptionCatalogEntry {
        id: 9,
        code: "D9_CompoundOutageSurgeColdChain",
        start_tick: 280,
        duration_ticks: 50,
        affected_clusters: 6,
        demand_mult: 1.55,
        quota_mult: 0.00,
        cold_fail: true,
        description: "Compound supplier outage, outbreak surge, and cold-chain failure",
    },
];

#[derive(Clone, Debug)]
pub struct PolicyCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub mechanism: &'static str,
    pub expected_tradeoff: &'static str,
}

pub const POLICY_CATALOG: [PolicyCatalogEntry; 9] = [
    PolicyCatalogEntry {
        id: 0,
        code: "POL_0",
        name: "ControlBaseline",
        mechanism: "Baseline FIFO dispensing and standard 4-tick reorder cycle",
        expected_tradeoff: "Vulnerable to single-supplier outage cascades",
    },
    PolicyCatalogEntry {
        id: 1,
        code: "POL_1",
        name: "LargerSafetyStock",
        mechanism: "Expands safety buffer capacity and target stock to 82%",
        expected_tradeoff: "Lowers unfilled prescriptions, raises expired stock",
    },
    PolicyCatalogEntry {
        id: 2,
        code: "POL_2",
        name: "SecondSupplier",
        mechanism: "Activates qualified secondary supplier after lag >= 190 ticks",
        expected_tradeoff: "Mitigates single-source halts at +2 lead-time ticks",
    },
    PolicyCatalogEntry {
        id: 3,
        code: "POL_3",
        name: "EmergencyFastTrack",
        mechanism: "2-tick emergency reorder fast-track bypassing halted primary",
        expected_tradeoff: "Shortens shortage duration, incurs emergency premium credits",
    },
    PolicyCatalogEntry {
        id: 4,
        code: "POL_4",
        name: "InterStoreTransfer",
        mechanism: "Transfers surplus stock from donor stores to low-stock recipients",
        expected_tradeoff: "Relieves recipient unfilled Rx, depletes donor stockouts",
    },
    PolicyCatalogEntry {
        id: 5,
        code: "POL_5",
        name: "FefoRedistribution",
        mechanism: "FEFO batch dispensing and near-expiry redistribution",
        expected_tradeoff: "Cuts expiry rate, adds transfer handling units",
    },
    PolicyCatalogEntry {
        id: 6,
        code: "POL_6",
        name: "SubstitutionProtocol",
        mechanism: "Therapeutic substitution protocol during primary stock pressure",
        expected_tradeoff: "Adds approval lag and minor match friction",
    },
    PolicyCatalogEntry {
        id: 7,
        code: "POL_7",
        name: "ForecastOrdering",
        mechanism: "Forecast-driven reorder target (64% nominal, 92% under D7 bias)",
        expected_tradeoff: "Lowers stockouts nominally, risks over-ordering under D7",
    },
    PolicyCatalogEntry {
        id: 8,
        code: "POL_8",
        name: "ComboSafetySecond",
        mechanism: "Shared-budget combination of POL_1 + POL_2",
        expected_tradeoff: "Partial substitutability / redundancy vs additive sum",
    },
];

#[derive(Clone, Debug)]
pub struct DemandCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub base_lambda: f64,
    pub peak_lambda: f64,
    pub description: &'static str,
}

pub const DEMAND_CATALOG: [DemandCatalogEntry; 9] = [
    DemandCatalogEntry {
        id: 0,
        code: "DEMAND_0",
        name: "LowStable",
        base_lambda: 3.0,
        peak_lambda: 3.0,
        description: "Low steady Poisson prescription arrivals",
    },
    DemandCatalogEntry {
        id: 1,
        code: "DEMAND_1",
        name: "HighStable",
        base_lambda: 6.8,
        peak_lambda: 6.8,
        description: "High steady Poisson prescription arrivals",
    },
    DemandCatalogEntry {
        id: 2,
        code: "DEMAND_2",
        name: "SeasonalOsc",
        base_lambda: 2.4,
        peak_lambda: 6.8,
        description: "Sinusoidal seasonal oscillation across 210-tick cycles",
    },
    DemandCatalogEntry {
        id: 3,
        code: "DEMAND_3",
        name: "OutbreakSpike",
        base_lambda: 4.2,
        peak_lambda: 9.5,
        description: "Short outbreak spike during ticks 80..115 of each cycle",
    },
    DemandCatalogEntry {
        id: 4,
        code: "DEMAND_4",
        name: "RightTailSpike",
        base_lambda: 4.0,
        peak_lambda: 9.2,
        description: "Periodic right-tail arrival bursts every 40 ticks",
    },
    DemandCatalogEntry {
        id: 5,
        code: "DEMAND_5",
        name: "RuralDominant",
        base_lambda: 3.4,
        peak_lambda: 7.6,
        description: "Demand concentrated in RuralPharmacies and MobileClinicTeams",
    },
    DemandCatalogEntry {
        id: 6,
        code: "DEMAND_6",
        name: "HospitalDominant",
        base_lambda: 3.5,
        peak_lambda: 7.8,
        description: "Demand concentrated in HospitalWards and ClinicStores",
    },
    DemandCatalogEntry {
        id: 7,
        code: "DEMAND_7",
        name: "DelayedPulse",
        base_lambda: 3.2,
        peak_lambda: 7.4,
        description: "Mid-cycle delayed pulse during ticks 100..145",
    },
    DemandCatalogEntry {
        id: 8,
        code: "DEMAND_8",
        name: "ClusterCorrelated",
        base_lambda: 3.6,
        peak_lambda: 7.0,
        description: "Regional demand correlated across supply clusters 0..2",
    },
];

#[derive(Clone, Debug)]
pub struct SupplyCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub description: &'static str,
}

pub const SUPPLY_CATALOG: [SupplyCatalogEntry; 5] = [
    SupplyCatalogEntry {
        id: 0,
        code: "SUPPLY_0",
        name: "Reliable",
        description: "Uninterrupted baseline supplier uptime",
    },
    SupplyCatalogEntry {
        id: 1,
        code: "SUPPLY_1",
        name: "RareIndependent",
        description: "Independent 4% per-tick cluster halt probability",
    },
    SupplyCatalogEntry {
        id: 2,
        code: "SUPPLY_2",
        name: "ClusteredSupplier",
        description: "Periodic shared-supplier outages by cluster",
    },
    SupplyCatalogEntry {
        id: 3,
        code: "SUPPLY_3",
        name: "LongBatchDelay",
        description: "Extended batch delays with 85% quota throughput",
    },
    SupplyCatalogEntry {
        id: 4,
        code: "SUPPLY_4",
        name: "QuotaConstrained",
        description: "Quota-limited supply on clusters 6..9 (72% scale)",
    },
];

#[derive(Clone, Debug)]
pub struct RuleCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub formula: &'static str,
}

pub const RULE_CATALOG: [RuleCatalogEntry; 6] = [
    RuleCatalogEntry {
        id: 0,
        code: "RULE_0",
        name: "FillRateFirst",
        formula: "12*fill_deficit + 5*(1-inv_ratio)",
    },
    RuleCatalogEntry {
        id: 1,
        code: "RULE_1",
        name: "ShelfLifeFirst",
        formula: "6*(1-inv_ratio) - 0.4*near_expiry",
    },
    RuleCatalogEntry {
        id: 2,
        code: "RULE_2",
        name: "CostFirst",
        formula: "8*(1-inv_ratio)/(1 + 0.2*lead_ticks)",
    },
    RuleCatalogEntry {
        id: 3,
        code: "RULE_3",
        name: "EquityFirst",
        formula: "18 if inv_ratio<0.25 else 6*(1-inv_ratio)",
    },
    RuleCatalogEntry {
        id: 4,
        code: "RULE_4",
        name: "BufferFirst",
        formula: "14*max(0, 0.65-inv_ratio)",
    },
    RuleCatalogEntry {
        id: 5,
        code: "RULE_5",
        name: "AdaptiveReorder",
        formula: "8*fill_deficit + 7*(1-inv_ratio) - 0.2*near_expiry",
    },
];

pub fn verify_all_catalogs() -> Result<(), String> {
    for (i, d) in DISRUPTION_CATALOG.iter().enumerate() {
        if d.id != i || d.description.is_empty() {
            return Err(format!("invalid disruption catalog at {i}"));
        }
    }
    for (i, p) in POLICY_CATALOG.iter().enumerate() {
        if p.id != i || p.mechanism.is_empty() || p.expected_tradeoff.is_empty() {
            return Err(format!("invalid policy catalog at {i}"));
        }
    }
    for (i, dem) in DEMAND_CATALOG.iter().enumerate() {
        if dem.id != i || dem.peak_lambda < dem.base_lambda {
            return Err(format!("invalid demand catalog at {i}"));
        }
    }
    for (i, sup) in SUPPLY_CATALOG.iter().enumerate() {
        if sup.id != i || sup.description.is_empty() {
            return Err(format!("invalid supply catalog at {i}"));
        }
    }
    for (i, r) in RULE_CATALOG.iter().enumerate() {
        if r.id != i || r.formula.is_empty() {
            return Err(format!("invalid rule catalog at {i}"));
        }
    }
    Ok(())
}

#[derive(Clone, Debug)]
pub struct CapacityCatalogEntry {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub multiplier: f64,
    pub base_lead_ticks: usize,
    pub description: &'static str,
}

pub const CAPACITY_CATALOG: [CapacityCatalogEntry; 4] = [
    CapacityCatalogEntry {
        id: 0,
        code: "CAP_0",
        name: "Tight",
        multiplier: 0.78,
        base_lead_ticks: 7,
        description: "Constrained warehouse, cold-chain, and courier capacity",
    },
    CapacityCatalogEntry {
        id: 1,
        code: "CAP_1",
        name: "Baseline",
        multiplier: 1.00,
        base_lead_ticks: 5,
        description: "Baseline warehouse, cold-chain, and courier capacity",
    },
    CapacityCatalogEntry {
        id: 2,
        code: "CAP_2",
        name: "Expanded",
        multiplier: 1.26,
        base_lead_ticks: 4,
        description: "Expanded warehouse, cold-chain, and courier capacity",
    },
    CapacityCatalogEntry {
        id: 3,
        code: "CAP_3",
        name: "Abundant",
        multiplier: 1.52,
        base_lead_ticks: 3,
        description: "Abundant warehouse, cold-chain, and courier capacity",
    },
];

#[derive(Clone, Debug)]
pub struct RoleFamilySpec {
    pub id: usize,
    pub name: &'static str,
    pub domain_focus: &'static str,
}

pub const ROLE_FAMILY_CATALOG: [RoleFamilySpec; 22] = [
    RoleFamilySpec { id: 0, name: "RuralDispensing", domain_focus: "Rural pharmacy counter dispensing" },
    RoleFamilySpec { id: 1, name: "ClinicPharmacy", domain_focus: "Outpatient clinic medicine stores" },
    RoleFamilySpec { id: 2, name: "WardSupply", domain_focus: "Acute hospital ward replenishment" },
    RoleFamilySpec { id: 3, name: "HubAllocation", domain_focus: "Distributor hub quota allocation" },
    RoleFamilySpec { id: 4, name: "SingleSourceOps", domain_focus: "Single-source supplier monitoring" },
    RoleFamilySpec { id: 5, name: "BatchRelease", domain_focus: "Manufacturing batch release" },
    RoleFamilySpec { id: 6, name: "ColdChainStorage", domain_focus: "Chilled biologics storage" },
    RoleFamilySpec { id: 7, name: "ColdVanTransit", domain_focus: "Refrigerated van dispatch" },
    RoleFamilySpec { id: 8, name: "EmergencyProcurement", domain_focus: "Fast-track emergency orders" },
    RoleFamilySpec { id: 9, name: "QueueTriage", domain_focus: "Prescription queue triage" },
    RoleFamilySpec { id: 10, name: "ShortageAlerting", domain_focus: "Cascading stockout alerting" },
    RoleFamilySpec { id: 11, name: "RegionalBuffering", domain_focus: "Regional warehouse buffering" },
    RoleFamilySpec { id: 12, name: "CustomsImport", domain_focus: "Import customs clearance" },
    RoleFamilySpec { id: 13, name: "QualityAssurance", domain_focus: "QA potency release & recall" },
    RoleFamilySpec { id: 14, name: "TherapeuticSubstitution", domain_focus: "Therapeutic alternative protocol" },
    RoleFamilySpec { id: 15, name: "PharmacistScheduling", domain_focus: "Pharmacist shift rostering" },
    RoleFamilySpec { id: 16, name: "DemandForecasting", domain_focus: "Clinic demand forecasting" },
    RoleFamilySpec { id: 17, name: "FormularyControl", domain_focus: "Hospital formulary governance" },
    RoleFamilySpec { id: 18, name: "ExpiryAuditing", domain_focus: "FEFO shelf-life auditing" },
    RoleFamilySpec { id: 19, name: "LastMileDelivery", domain_focus: "Last-mile rural courier" },
    RoleFamilySpec { id: 20, name: "InterStoreTransfer", domain_focus: "Inter-pharmacy stock transfer" },
    RoleFamilySpec { id: 21, name: "TenderSettlement", domain_focus: "Tender and credit settlement" },
];

pub fn verify_supply_cluster_coverage(reg: &Registry) -> Result<[usize; 10], String> {
    let mut counts = [0usize; 10];
    for e in &reg.ecosystems {
        if e.cluster_id >= 10 {
            return Err(format!("invalid cluster_id {}", e.cluster_id));
        }
        counts[e.cluster_id] += 1;
    }
    for (c, &cnt) in counts.iter().enumerate() {
        if cnt == 0 {
            return Err(format!("empty supply cluster {c}"));
        }
    }
    for (i, c) in CAPACITY_CATALOG.iter().enumerate() {
        if c.id != i || c.multiplier <= 0.0 {
            return Err(format!("invalid capacity catalog at {i}"));
        }
    }
    for (i, rf) in ROLE_FAMILY_CATALOG.iter().enumerate() {
        if rf.id != i || rf.domain_focus.is_empty() {
            return Err(format!("invalid role family catalog at {i}"));
        }
    }
    Ok(counts)
}

pub fn compute_cascade_risk_index(reg: &Registry, d: DisruptionProfile) -> f64 {
    let mut risk = 0.0f64;
    for (e, spec) in reg.ecosystems.iter().enumerate() {
        let def = &DOMAIN_CATALOG[e];
        let tier_w = match spec.tier {
            EcoTier::UpstreamSupplier => 1.4,
            EcoTier::DistributorHub => 1.2,
            EcoTier::DownstreamDispensing => 1.0,
            EcoTier::LogisticsEmergency => 0.9,
            EcoTier::GovernanceAudit => 0.6,
        };
        let mut d_mult = 1.0;
        if d == DisruptionProfile::D1SupplierOutage && spec.cluster_id < 5 {
            d_mult = 1.8;
        } else if d == DisruptionProfile::D9CompoundOutageSurgeColdChain && spec.cluster_id < 6 {
            d_mult = 2.1;
        }
        risk += def.single_source_exposure * tier_w * d_mult;
    }
    risk / (NUM_ECOSYSTEMS as f64)
}

#[derive(Clone, Debug)]
pub struct SupplyClusterDef {
    pub id: usize,
    pub code: &'static str,
    pub primary_supplier: &'static str,
    pub regional_hub: &'static str,
    pub quota_priority: f64,
    pub rural_share: f64,
}

pub const SUPPLY_CLUSTER_CATALOG: [SupplyClusterDef; 10] = [
    SupplyClusterDef {
        id: 0,
        code: "SC_00",
        primary_supplier: "SingleSource_Alpha",
        regional_hub: "Hub_North",
        quota_priority: 1.15,
        rural_share: 0.65,
    },
    SupplyClusterDef {
        id: 1,
        code: "SC_01",
        primary_supplier: "SingleSource_Beta",
        regional_hub: "Hub_East",
        quota_priority: 1.10,
        rural_share: 0.55,
    },
    SupplyClusterDef {
        id: 2,
        code: "SC_02",
        primary_supplier: "SingleSource_Gamma",
        regional_hub: "Hub_West",
        quota_priority: 1.05,
        rural_share: 0.45,
    },
    SupplyClusterDef {
        id: 3,
        code: "SC_03",
        primary_supplier: "SingleSource_Delta",
        regional_hub: "Hub_South",
        quota_priority: 1.00,
        rural_share: 0.50,
    },
    SupplyClusterDef {
        id: 4,
        code: "SC_04",
        primary_supplier: "SingleSource_Epsilon",
        regional_hub: "Hub_Central",
        quota_priority: 1.12,
        rural_share: 0.40,
    },
    SupplyClusterDef {
        id: 5,
        code: "SC_05",
        primary_supplier: "SingleSource_Zeta",
        regional_hub: "Hub_Highland",
        quota_priority: 1.18,
        rural_share: 0.72,
    },
    SupplyClusterDef {
        id: 6,
        code: "SC_06",
        primary_supplier: "SingleSource_Eta",
        regional_hub: "Hub_Coastal",
        quota_priority: 0.95,
        rural_share: 0.48,
    },
    SupplyClusterDef {
        id: 7,
        code: "SC_07",
        primary_supplier: "SingleSource_Theta",
        regional_hub: "Hub_Valley",
        quota_priority: 0.98,
        rural_share: 0.60,
    },
    SupplyClusterDef {
        id: 8,
        code: "SC_08",
        primary_supplier: "SingleSource_Iota",
        regional_hub: "Hub_Archipelago",
        quota_priority: 1.20,
        rural_share: 0.78,
    },
    SupplyClusterDef {
        id: 9,
        code: "SC_09",
        primary_supplier: "SingleSource_Kappa",
        regional_hub: "Hub_Border",
        quota_priority: 1.02,
        rural_share: 0.52,
    },
];

pub fn verify_eco_graph_routes(reg: &Registry) -> Result<[usize; 6], String> {
    let mut counts = [0usize; 6];
    for row in &reg.eco_graph {
        for &rel in row {
            counts[rel as usize] += 1;
        }
    }
    for (i, c) in SUPPLY_CLUSTER_CATALOG.iter().enumerate() {
        if c.id != i || c.quota_priority <= 0.0 {
            return Err(format!("invalid supply cluster catalog at {i}"));
        }
    }
    for (idx, &cnt) in counts.iter().enumerate() {
        if cnt == 0 {
            return Err(format!("missing pair relation {idx} in eco_graph"));
        }
    }
    Ok(counts)
}

pub struct DrugClassWeight {
    pub class_name: &'static str,
    pub share: f64,
    pub cold_sensitive: bool,
    pub emergency_priority: f64,
}

pub const DRUG_CLASS_WEIGHTS: [DrugClassWeight; 4] = [
    DrugClassWeight {
        class_name: "critical",
        share: 0.35,
        cold_sensitive: false,
        emergency_priority: 1.50,
    },
    DrugClassWeight {
        class_name: "chronic",
        share: 0.30,
        cold_sensitive: false,
        emergency_priority: 1.00,
    },
    DrugClassWeight {
        class_name: "cold_chain",
        share: 0.15,
        cold_sensitive: true,
        emergency_priority: 1.40,
    },
    DrugClassWeight {
        class_name: "general",
        share: 0.20,
        cold_sensitive: false,
        emergency_priority: 0.80,
    },
];

pub fn verify_drug_class_weights() -> Result<f64, String> {
    let mut sum = 0.0f64;
    for w in &DRUG_CLASS_WEIGHTS {
        if w.share <= 0.0 || w.emergency_priority <= 0.0 {
            return Err(format!("invalid drug class weight: {}", w.class_name));
        }
        sum += w.share;
    }
    if (sum - 1.0).abs() > 1e-9 {
        return Err(format!("drug class shares do not sum to 1.0: {sum}"));
    }
    Ok(sum)
}
