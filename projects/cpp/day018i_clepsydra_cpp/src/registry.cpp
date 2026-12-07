#include "registry.hpp"

#include <cstdio>

namespace clepsydra {

static const char* kEcoNames[NUM_ECOSYSTEMS] = {
    "SeaPlants", "ReuseLoops", "IslandTanks", "IndustrialUse",
    "IntakeWells", "MembraneTrains", "PumpStations", "SolarFarms",
    "WindTurbines", "GridConnections", "BatteryBanks", "BrineOutfalls",
    "BrineEvaporators", "TreatmentPlants", "ReclaimedLines", "RainCatchments",
    "Aquifers", "DistributionMains", "HouseholdZones", "HotelZones",
    "FarmZones", "TankerShips", "MeterStations", "TariffBoards",
    "MaintenanceCrews", "EnvironmentalMonitors", "WaterQualityLabs", "PermitOffices",
    "EmergencyReserves", "FundingPrograms"
};

static const char* kFamNames[NUM_FAMILIES] = {
    "IntakeOperator", "MembraneEngineer", "PumpController", "SolarDispatcher",
    "WindDispatcher", "GridCoordinator", "BatteryManager", "OutfallInspector",
    "BrineProcessor", "ReuseSpecialist", "TreatmentChemist", "CatchmentWarden",
    "AquiferMonitor", "MainDispatcher", "TankKeeper", "HouseholdAllocator",
    "HotelAllocator", "FarmAllocator", "IndustrialAllocator", "TankerMaster",
    "TariffPlanner", "QualityAuditor"
};

const char* ecosystem_name(std::size_t eco_id) {
    return eco_id < NUM_ECOSYSTEMS ? kEcoNames[eco_id] : "Unknown";
}

std::size_t eco_cluster(std::size_t eco_id) {
    switch (eco_id) {
        case 0: case 4: case 5: return 0;
        case 7: case 8: case 9: case 10: return 1;
        case 18: case 19: case 20: case 3: return 2;
        case 1: case 13: case 14: return 3;
        case 2: case 17: case 21: return 4;
        case 11: case 12: return 5;
        case 6: case 15: case 16: return 6;
        case 22: case 23: return 7;
        case 24: case 25: case 26: return 8;
        default: return 9;
    }
}

static std::size_t eco_ds(std::size_t eco_id) {
    switch (eco_id) {
        case 4: case 15: case 16: return 5;
        case 5: return 0;
        case 0: return 2;
        case 14: return 1;
        case 1: return 13;
        case 13: return 2;
        case 2: return 17;
        case 17: return 18;
        case 7: case 8: case 9: case 10: return 6;
        case 6: return 5;
        default: return 11;
    }
}

Registry Registry::build() {
    Registry r;
    r.roles.reserve(NUM_ROLES);
    for (std::size_t fam = 0; fam < NUM_FAMILIES; ++fam) {
        for (std::size_t sub = 0; sub < ROLES_PER_FAMILY; ++sub) {
            const std::size_t id = fam * ROLES_PER_FAMILY + sub;
            char cbuf[16];
            std::snprintf(cbuf, sizeof(cbuf), "ROLE_%03zu", id);
            char nbuf[64];
            std::snprintf(nbuf, sizeof(nbuf), "%s_%02zu", kFamNames[fam], sub + 1);
            const char* ak = "operate_desal_train";
            switch (fam % 6) {
                case 0: ak = "operate_desal_train"; break;
                case 1: ak = "schedule_energy_battery"; break;
                case 2: ak = "manage_brine_outfall"; break;
                case 3: ak = "route_reuse_treatment"; break;
                case 4: ak = "allocate_zone_demand"; break;
                default: ak = "monitor_tariff_quality"; break;
            }
            r.roles.push_back(RoleSpec{
                id, fam, std::string(cbuf), std::string(nbuf),
                std::string("Synthetic water-energy-brine mandate for ") + nbuf,
                static_cast<std::uint8_t>((fam + sub) % 5 + 1),
                std::string(ak)
            });
        }
    }

    r.soa.role_id.resize(NUM_ENTITIES);
    r.soa.eco_id.resize(NUM_ENTITIES);
    r.soa.cluster_id.resize(NUM_ENTITIES);
    r.soa.downstream_eco.resize(NUM_ENTITIES);
    r.soa.membrane_eff.resize(NUM_ENTITIES);
    r.soa.energy_intensity.resize(NUM_ENTITIES);
    r.soa.demand_weight.resize(NUM_ENTITIES);
    r.soa.brine_tolerance.resize(NUM_ENTITIES);
    r.soa.tariff_tier.resize(NUM_ENTITIES);

    for (std::size_t eco = 0; eco < NUM_ECOSYSTEMS; ++eco) {
        const std::size_t cl = eco_cluster(eco);
        const std::size_t ds = eco_ds(eco);
        r.eco_clusters[eco] = cl;
        r.eco_downstream[eco] = ds;
        for (std::size_t slot = 0; slot < ENTITIES_PER_ECO; ++slot) {
            const std::size_t id = eco * ENTITIES_PER_ECO + slot;
            r.soa.role_id[id] = static_cast<std::uint16_t>(id % NUM_ROLES);
            r.soa.eco_id[id] = static_cast<std::uint8_t>(eco);
            r.soa.cluster_id[id] = static_cast<std::uint8_t>(cl);
            r.soa.downstream_eco[id] = static_cast<std::uint8_t>(ds);
            r.soa.membrane_eff[id] = 0.42 + 0.015 * static_cast<double>(id % 11);
            r.soa.energy_intensity[id] = 0.85 + 0.04 * static_cast<double>((eco + slot) % 9);
            r.soa.demand_weight[id] = 0.65 + 0.05 * static_cast<double>(eco % 8);
            r.soa.brine_tolerance[id] = 0.50 + 0.04 * static_cast<double>(slot % 7);
            r.soa.tariff_tier[id] = 1.0 + 0.12 * static_cast<double>(eco % 5);
        }
    }

    r.edges = {
        {4, 5, 1.0, 0}, {15, 5, 1.0, 0}, {16, 5, 1.0, 0},
        {5, 0, 1.0, 0}, {0, 2, 1.0, 0}, {14, 1, 1.0, 1},
        {1, 13, 1.0, 1}, {13, 2, 1.0, 1}, {2, 17, 1.0, 0},
        {17, 18, 0.35, 0}, {17, 19, 0.25, 0}, {17, 20, 0.20, 0}, {17, 3, 0.20, 0},
        {7, 6, 1.0, 2}, {8, 6, 1.0, 2}, {9, 6, 1.0, 2}, {10, 6, 1.0, 2},
        {6, 5, 0.70, 2}, {6, 13, 0.30, 2},
        {5, 11, 0.75, 3}, {5, 12, 0.25, 3}
    };
    return r;
}

} // namespace clepsydra
