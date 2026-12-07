#include "catalogs.hpp"
#include <array>

namespace agora {

static constexpr MarketZoneSpec kMarketZones[] = {
    {"AGR-DM-00", "DayMarkets", 0, 48, 12, 10.0, 1.12},
    {"AGR-DM-01", "DayMarkets", 1, 52, 14, 10.5, 1.18},
    {"AGR-DM-02", "DayMarkets", 2, 44, 10, 9.8, 1.05},
    {"AGR-DM-03", "DayMarkets", 3, 40, 10, 9.2, 0.98},
    {"AGR-DM-04", "DayMarkets", 4, 56, 16, 11.2, 1.24},
    {"AGR-NM-00", "NightMarkets", 5, 60, 18, 11.5, 1.30},
    {"AGR-NM-01", "NightMarkets", 6, 54, 14, 10.8, 1.21},
    {"AGR-NM-02", "NightMarkets", 7, 50, 12, 10.4, 1.15},
    {"AGR-NM-03", "NightMarkets", 8, 58, 16, 11.0, 1.26},
    {"AGR-NM-04", "NightMarkets", 9, 46, 12, 10.2, 1.10},
    {"AGR-FS-00", "FoodStalls", 0, 36, 18, 12.0, 1.35},
    {"AGR-FS-01", "FoodStalls", 2, 38, 20, 12.2, 1.38},
    {"AGR-FS-02", "FoodStalls", 4, 42, 22, 12.5, 1.42},
    {"AGR-FS-03", "FoodStalls", 6, 34, 16, 11.8, 1.28},
    {"AGR-FS-04", "FoodStalls", 8, 40, 20, 12.1, 1.34},
    {"AGR-FG-00", "FleaGrounds", 1, 70, 10, 7.5, 0.95},
    {"AGR-FG-01", "FleaGrounds", 3, 68, 8, 7.2, 0.92},
    {"AGR-FG-02", "FleaGrounds", 5, 74, 12, 7.8, 0.99},
    {"AGR-FG-03", "FleaGrounds", 7, 66, 8, 7.0, 0.90},
    {"AGR-FG-04", "FleaGrounds", 9, 72, 10, 7.6, 0.96},
    {"AGR-SP-00", "SpiceStalls", 0, 28, 14, 10.4, 1.08},
    {"AGR-PR-00", "ProduceStalls", 1, 36, 16, 9.6, 1.16},
    {"AGR-CL-00", "ClothingStalls", 2, 34, 12, 10.8, 1.04},
    {"AGR-TL-00", "ToolStalls", 3, 24, 8, 9.0, 0.88},
    {"AGR-FC-00", "FoodCarts", 4, 40, 6, 8.8, 1.29},
    {"AGR-CB-00", "CraftBooths", 5, 30, 12, 10.6, 1.02},
    {"AGR-BK-00", "BookStalls", 6, 26, 10, 8.5, 0.86},
    {"AGR-FL-00", "FlowerStalls", 7, 32, 14, 9.4, 1.07},
    {"AGR-FH-00", "FishStalls", 8, 30, 16, 11.4, 1.22},
    {"AGR-MT-00", "MeatStalls", 9, 28, 16, 11.6, 1.20},
};

static constexpr LaneCorridorSpec kLaneCorridors[] = {
    {"LN-00", 0, 1, 4.5, 0.25, 2},
    {"LN-01", 1, 2, 5.0, 0.30, 2},
    {"LN-02", 2, 3, 4.2, 0.35, 3},
    {"LN-03", 3, 4, 5.5, 0.20, 2},
    {"LN-04", 4, 5, 4.8, 0.28, 3},
    {"LN-05", 5, 6, 6.0, 0.22, 2},
    {"LN-06", 6, 7, 4.0, 0.38, 3},
    {"LN-07", 7, 8, 5.2, 0.26, 2},
    {"LN-08", 8, 9, 4.6, 0.32, 3},
    {"LN-09", 9, 0, 5.4, 0.24, 2},
};

static constexpr PermitClassSpec kPermitClasses[] = {
    {"PRM-DAY-STD", 90, 10.0, 1.0, false},
    {"PRM-NIGHT-EXT", 90, 12.5, 1.2, true},
    {"PRM-FOOD-HYG", 60, 14.0, 1.5, true},
    {"PRM-CART-MOB", 45, 8.5, 1.1, true},
    {"PRM-FLEA-WKD", 30, 7.0, 0.8, false},
    {"PRM-ASSOC-GRP", 120, 9.0, 0.9, true},
};

struct CleaningCrewRoute {
    const char* route_code;
    std::size_t cluster_id;
    uint8_t crew_size;
    double waste_cap_unit;
};

static constexpr CleaningCrewRoute kCleaningRoutes[] = {
    {"CLN-00", 0, 4, 24.0},
    {"CLN-01", 1, 4, 24.0},
    {"CLN-02", 2, 5, 28.0},
    {"CLN-03", 3, 4, 22.0},
    {"CLN-04", 4, 5, 30.0},
    {"CLN-05", 5, 5, 29.0},
    {"CLN-06", 6, 4, 25.0},
    {"CLN-07", 7, 4, 24.0},
    {"CLN-08", 8, 5, 28.0},
    {"CLN-09", 9, 4, 26.0},
};

struct SafetyInspectionItem {
    const char* item_code;
    uint8_t severity_weight;
    double compliance_bonus;
    bool fire_critical;
};

static constexpr SafetyInspectionItem kSafetyItems[] = {
    {"SAF-FIRE-01", 3, 0.04, true},
    {"SAF-ELEC-02", 3, 0.04, true},
    {"SAF-FOOD-03", 2, 0.03, false},
    {"SAF-LANE-04", 2, 0.03, false},
    {"SAF-CANP-05", 1, 0.02, false},
    {"SAF-STOR-06", 2, 0.03, true},
};

bool VerifyAgoraCatalogs() {
    for (const auto& z : kMarketZones) {
        if (z.cluster_id >= 10 || z.stall_capacity == 0 || z.base_fee_unit <= 0.0 || z.foot_traffic_index <= 0.0) {
            return false;
        }
    }
    for (const auto& l : kLaneCorridors) {
        if (l.from_cluster >= 10 || l.to_cluster >= 10 || l.width_m <= 0.0 || l.patrol_posts == 0) {
            return false;
        }
    }
    for (const auto& p : kPermitClasses) {
        if (p.validity_ticks == 0 || p.renewal_fee_unit <= 0.0 || p.inspection_weight <= 0.0) {
            return false;
        }
    }
    for (const auto& s : kSafetyItems) {
        if (s.severity_weight == 0 || s.compliance_bonus <= 0.0) {
            return false;
        }
    }
    for (const auto& c : kCleaningRoutes) {
        if (c.cluster_id >= 10 || c.crew_size == 0 || c.waste_cap_unit <= 0.0) {
            return false;
        }
    }
    return true;
}

uint64_t CatalogChecksum() {
    uint64_t acc = 0;
    for (const auto& z : kMarketZones) {
        acc += static_cast<uint64_t>(z.stall_capacity + z.canopy_slots);
    }
    for (const auto& l : kLaneCorridors) {
        acc += static_cast<uint64_t>(l.patrol_posts);
    }
    for (const auto& p : kPermitClasses) {
        acc += static_cast<uint64_t>(p.validity_ticks);
    }
    return acc;
}

struct PatrolBeatSpec {
    const char* beat_id;
    std::size_t cluster_id;
    uint16_t start_tick_mod;
    uint16_t end_tick_mod;
    uint8_t officers;
    double inspection_rate;
};

static constexpr PatrolBeatSpec kPatrolBeats[] = {
    {"PAT-00", 0, 0, 105, 3, 0.65},
    {"PAT-01", 1, 0, 105, 3, 0.62},
    {"PAT-02", 2, 0, 105, 4, 0.68},
    {"PAT-03", 3, 0, 105, 4, 0.70},
    {"PAT-04", 4, 0, 105, 3, 0.64},
    {"PAT-05", 5, 105, 210, 4, 0.72},
    {"PAT-06", 6, 105, 210, 3, 0.66},
    {"PAT-07", 7, 105, 210, 3, 0.63},
    {"PAT-08", 8, 105, 210, 4, 0.71},
    {"PAT-09", 9, 105, 210, 3, 0.65},
};

struct WholesaleScheduleSpec {
    const char* depot_id;
    std::size_t target_cluster;
    uint16_t delivery_interval;
    uint16_t crate_capacity;
    double spoilage_risk;
};

static constexpr WholesaleScheduleSpec kWholesaleSchedules[] = {
    {"SUP-00", 0, 7, 45, 0.08},
    {"SUP-01", 1, 7, 50, 0.07},
    {"SUP-02", 2, 5, 42, 0.09},
    {"SUP-03", 3, 6, 38, 0.10},
    {"SUP-04", 4, 5, 55, 0.06},
    {"SUP-05", 5, 6, 48, 0.08},
    {"SUP-06", 6, 7, 40, 0.11},
    {"SUP-07", 7, 6, 44, 0.09},
    {"SUP-08", 8, 5, 52, 0.07},
    {"SUP-09", 9, 7, 46, 0.08},
};

struct CanopyInventorySpec {
    const char* canopy_id;
    std::size_t cluster_id;
    uint16_t span_slots;
    double rain_shield_eff;
    double setup_cost_unit;
};

static constexpr CanopyInventorySpec kCanopySpecs[] = {
    {"CNP-00", 0, 12, 0.86, 18.0},
    {"CNP-01", 1, 14, 0.88, 20.0},
    {"CNP-02", 2, 10, 0.84, 16.5},
    {"CNP-03", 3, 10, 0.82, 16.5},
    {"CNP-04", 4, 16, 0.90, 22.0},
    {"CNP-05", 5, 18, 0.91, 24.0},
    {"CNP-06", 6, 14, 0.87, 20.0},
    {"CNP-07", 7, 12, 0.85, 18.0},
    {"CNP-08", 8, 16, 0.89, 22.0},
    {"CNP-09", 9, 12, 0.86, 18.0},
};

struct NightHookupSpec {
    const char* hookup_id;
    std::size_t cluster_id;
    uint16_t max_amps;
    double tariff_per_tick;
    bool backup_gen;
};

static constexpr NightHookupSpec kNightHookups[] = {
    {"ELC-00", 0, 120, 4.2, true},
    {"ELC-01", 1, 110, 4.0, true},
    {"ELC-02", 2, 100, 3.8, false},
    {"ELC-03", 3, 90, 3.6, false},
    {"ELC-04", 4, 140, 4.5, true},
    {"ELC-05", 5, 160, 4.8, true},
    {"ELC-06", 6, 130, 4.4, true},
    {"ELC-07", 7, 115, 4.1, false},
    {"ELC-08", 8, 150, 4.6, true},
    {"ELC-09", 9, 125, 4.3, true},
};

bool VerifyExtendedMarketCatalogs() {
    for (const auto& p : kPatrolBeats) {
        if (p.cluster_id >= 10 || p.start_tick_mod >= p.end_tick_mod || p.officers == 0 || p.inspection_rate <= 0.0) {
            return false;
        }
    }
    for (const auto& w : kWholesaleSchedules) {
        if (w.target_cluster >= 10 || w.delivery_interval == 0 || w.crate_capacity == 0 || w.spoilage_risk <= 0.0) {
            return false;
        }
    }
    for (const auto& c : kCanopySpecs) {
        if (c.cluster_id >= 10 || c.span_slots == 0 || c.rain_shield_eff <= 0.0 || c.setup_cost_unit <= 0.0) {
            return false;
        }
    }
    for (const auto& e : kNightHookups) {
        if (e.cluster_id >= 10 || e.max_amps == 0 || e.tariff_per_tick <= 0.0) {
            return false;
        }
    }
    return true;
}

std::array<StageDescriptor, 165> BuildAgoraStageDescriptors() {
    std::array<StageDescriptor, 165> out{};
    const char groups[8] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'};
    const char* hints[6] = {
        "registry_market_graph",
        "slot_permit_customer",
        "ecosystem_bench",
        "all_pairs_bitmap",
        "crn_hypotheses",
        "svg_manifest_archive",
    };
    for (std::size_t i = 0; i < 165; ++i) {
        out[i] = StageDescriptor{
            i + 1,
            groups[(i * 8) / 165],
            (i % 2 == 0) ? "execute_stage" : "verify_stage",
            hints[i % 6],
        };
    }
    return out;
}

uint64_t ExtendedCatalogChecksum() {
    uint64_t acc = CatalogChecksum();
    if (!VerifyExtendedMarketCatalogs()) {
        return 0;
    }
    const auto stages = BuildAgoraStageDescriptors();
    for (const auto& s : stages) {
        acc += static_cast<uint64_t>(s.stage_no);
    }
    return acc;
}

} // namespace agora
