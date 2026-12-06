#include "ecosystems.hpp"

namespace gye {

const std::array<EcosystemProfile, NUM_ECOSYSTEMS>& ecosystem_profiles() {
    static const std::array<EcosystemProfile, NUM_ECOSYSTEMS> kProfiles = {{
        {0,  "RiceFarms",           "PrimaryCrop",    "Paddy flood/drought mutual coverage",    "claims_paid_fund_unit",        0.042, 0.35, 0.42, 0.018, 0.08, 0.32, 0.14, 1800, 12000, 18},
        {1,  "OrchardFarms",        "PrimaryCrop",    "Perennial frost/hail/pest protection",   "insured_value_retention_ratio",0.036, 0.48, 0.46, 0.020, 0.09, 0.28, 0.16, 1750, 11800, 16},
        {2,  "DairyFarms",          "PrimaryLivestock","Forage & herd yield mutual pool",       "solvency_ratio",               0.030, 0.40, 0.38, 0.017, 0.07, 0.24, 0.12, 1900, 12400, 17},
        {3,  "VegetableFarms",      "PrimaryCrop",    "Short-cycle horticultural crop pool",    "median_payout_delay_tick",     0.048, 0.32, 0.44, 0.021, 0.10, 0.36, 0.18, 1650, 11200, 20},
        {4,  "IrrigationDistricts", "WaterInfra",     "Canal water-deficit trigger pool",       "basis_risk_gap_unit",          0.026, 0.30, 0.34, 0.015, 0.07, 0.20, 0.10, 1500, 9800,  15},
        {5,  "WeatherStations",     "SensorNetwork",  "Rainfall & temperature index telemetry", "basis_risk_gap_unit",          0.022, 0.22, 0.30, 0.014, 0.06, 0.18, 0.08, 1400, 8600,  14},
        {6,  "FloodZones",          "HazardZone",     "Riverine inundation exposure pool",      "reserve_depletion_unit",       0.055, 0.56, 0.52, 0.024, 0.11, 0.34, 0.15, 1950, 11000, 19},
        {7,  "DroughtIndexes",      "HazardZone",     "Soil-moisture deficit index triggers",   "loss_correlation_index",       0.050, 0.50, 0.48, 0.022, 0.09, 0.30, 0.13, 1850, 10600, 18},
        {8,  "PestWatches",         "HazardZone",     "Contagious pest outbreak monitoring",    "loss_correlation_index",       0.046, 0.42, 0.45, 0.020, 0.09, 0.31, 0.17, 1700, 10200, 17},
        {9,  "SeedBanks",           "InputSupply",    "Emergency replanting seed reserve",      "median_recovery_tick",         0.024, 0.26, 0.32, 0.014, 0.06, 0.19, 0.11, 1450, 9200,  14},
        {10, "FertilizerCoops",     "InputSupply",    "Nutrient input credit-linked pool",      "insured_value_retention_ratio",0.025, 0.28, 0.33, 0.015, 0.07, 0.21, 0.12, 1480, 9400,  15},
        {11, "GrainSilos",          "StorageInfra",   "Post-harvest grain spoilage cover",      "claims_paid_fund_unit",        0.029, 0.34, 0.36, 0.016, 0.07, 0.22, 0.12, 1600, 10100, 15},
        {12, "ColdStorages",        "StorageInfra",   "Perishable cold-chain outage pool",      "median_payout_delay_tick",     0.034, 0.38, 0.40, 0.018, 0.08, 0.25, 0.14, 1620, 9900,  16},
        {13, "MarketCooperatives",  "MarketLink",     "Farm-gate price-drop buffer pool",       "member_exit_unit",             0.031, 0.36, 0.38, 0.017, 0.08, 0.29, 0.15, 1580, 10300, 16},
        {14, "LoanUnions",          "CreditLink",     "Crop-loan default backstop pool",        "solvency_ratio",               0.028, 0.44, 0.40, 0.017, 0.08, 0.26, 0.13, 1780, 10800, 16},
        {15, "Reinsurers",          "RiskTransfer",   "Stop-loss excess-of-loss layer",         "reinsurance_premium_paid_fund_unit", 0.020, 0.62, 0.55, 0.019, 0.06, 0.15, 0.09, 2400, 13000, 14},
        {16, "ClaimAdjusters",      "Adjudication",   "Desk claim validation & settlement",     "denied_claim_unit",            0.022, 0.25, 0.30, 0.014, 0.09, 0.20, 0.10, 1380, 8800,  22},
        {17, "FieldInspectors",     "Adjudication",   "On-farm loss verification teams",        "median_payout_delay_tick",     0.024, 0.27, 0.32, 0.015, 0.10, 0.21, 0.11, 1420, 8900,  21},
        {18, "VillageCommittees",   "Governance",     "Local mutual pool enrollment & trust",   "member_exit_unit",             0.021, 0.24, 0.29, 0.014, 0.06, 0.27, 0.10, 1520, 9600,  15},
        {19, "ExtensionOffices",    "Advisory",       "Agronomic loss-mitigation outreach",     "median_recovery_tick",         0.019, 0.22, 0.28, 0.013, 0.06, 0.19, 0.09, 1350, 8400,  14},
        {20, "SatelliteIndexes",    "SensorNetwork",  "NDVI & moisture remote-sensing index",   "basis_risk_gap_unit",          0.023, 0.24, 0.31, 0.014, 0.05, 0.18, 0.19, 1410, 8700,  18},
        {21, "FarmerRegistries",    "Governance",     "Plot-level risk tier & tenure ledger",   "insured_value_retention_ratio",0.020, 0.23, 0.28, 0.014, 0.06, 0.23, 0.10, 1440, 9100,  16},
        {22, "PremiumCollectors",   "Treasury",       "Seasonal contribution collection",       "premium_collected_fund_unit",  0.018, 0.21, 0.27, 0.016, 0.07, 0.25, 0.09, 1560, 9700,  17},
        {23, "ReserveFunds",        "Treasury",       "Pooled mutual capital custody",          "final_reserve_fund_unit",      0.017, 0.20, 0.26, 0.015, 0.05, 0.16, 0.08, 2600, 12800, 15},
        {24, "GovernmentSubsidies", "PublicSupport",  "Targeted premium co-financing",          "member_exit_unit",             0.016, 0.22, 0.28, 0.013, 0.06, 0.30, 0.09, 2100, 11400, 14},
        {25, "SolidarityFunds",     "RiskTransfer",   "Cross-region surplus redistribution",    "reserve_depletion_unit",       0.021, 0.32, 0.35, 0.015, 0.06, 0.20, 0.10, 2000, 11200, 16},
        {26, "DisasterRelief",      "PublicSupport",  "Catastrophic tail backstop grants",      "median_recovery_tick",         0.038, 0.54, 0.50, 0.018, 0.08, 0.22, 0.13, 2200, 11600, 17},
        {27, "ProcessingMills",     "ValueChain",     "Milling throughput & contract cover",    "claims_paid_fund_unit",        0.027, 0.33, 0.35, 0.016, 0.07, 0.24, 0.12, 1540, 9500,  15},
        {28, "TransportCoops",      "ValueChain",     "Rural harvest logistics disruption",     "median_payout_delay_tick",     0.033, 0.35, 0.38, 0.017, 0.08, 0.26, 0.14, 1490, 9300,  15},
        {29, "CropRotationPlans",   "Advisory",       "Multi-season diversification schedule",  "loss_correlation_index",       0.022, 0.26, 0.30, 0.014, 0.06, 0.21, 0.11, 1460, 9000,  15}
    }};
    return kProfiles;
}

std::array<EcosystemBenchmark, NUM_ECOSYSTEMS> compute_ecosystem_benchmarks() {
    const auto& profs = ecosystem_profiles();
    std::array<EcosystemBenchmark, NUM_ECOSYSTEMS> out{};
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& p = profs[e];
        const double expected_loss = static_cast<double>(p.initial_insured_base) * p.base_hazard_rate * (0.85 + p.loss_severity_mu) * 3.0;
        const std::int64_t paid = static_cast<std::int64_t>(expected_loss);
        const std::int64_t prem = static_cast<std::int64_t>(static_cast<double>(p.initial_insured_base) * p.base_premium_rate * 12.0);
        const std::int64_t res = p.initial_reserve_base + prem - paid;
        const std::int64_t exit_u = static_cast<std::int64_t>(static_cast<double>(p.initial_insured_base) * p.exit_elasticity * 0.25);
        out[e] = {e, paid, res, exit_u, static_cast<double>(res) / static_cast<double>(p.initial_reserve_base)};
    }
    return out;
}

} // namespace gye
