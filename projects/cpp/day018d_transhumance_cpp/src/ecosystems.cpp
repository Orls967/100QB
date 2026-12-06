#include "ecosystems.hpp"

#include <algorithm>
#include <cstdio>
#include <set>

namespace transhumance {

const std::array<EcoDomainDef, NUM_ECOSYSTEMS>& domain_catalog() {
    static const std::array<EcoDomainDef, NUM_ECOSYSTEMS> cat = {{
        {0, "ForestCorridors", "Maintain arboreal wildlife migration continuity", "forest_corridor_safe_ratio", "RULE_TR_00", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.2,2.2)", "Categorical(forest)", 0.85, 0.25, 0.82, 0.45, 105.0},
        {1, "RiverBanks", "Protect riparian migration corridors during seasonal shifts", "riverbank_transit_ratio", "RULE_TR_01", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.0,2.1)", "Categorical(riparian)", 0.78, 0.22, 0.86, 0.35, 110.0},
        {2, "RoadCrossings", "Resolve wildlife-vehicle crossing conflicts safely", "crossing_safe_ratio", "RULE_TR_02", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.8,2.4)", "Categorical(roadway)", 0.92, 0.65, 0.55, 0.95, 115.0},
        {3, "FarmEdges", "Buffer agricultural edge corridors with hedgerow links", "farm_edge_pass_ratio", "RULE_TR_03", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.1,2.3)", "Categorical(edge)", 0.68, 0.38, 0.72, 0.50, 120.0},
        {4, "WildlifeBridges", "Provide high-capacity vegetated overpass crossings", "bridge_utilization_ratio", "RULE_TR_04", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.8,1.8)", "Categorical(overpass)", 0.98, 0.10, 0.90, 0.25, 125.0},
        {5, "UnderpassCulverts", "Provide lower-cost underpass culverts with clog risk", "culvert_utilization_ratio", "RULE_TR_05", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.7,2.5)", "Categorical(culvert)", 0.74, 0.34, 0.76, 0.40, 130.0},
        {6, "RoadFences", "Funnel wildlife toward structures while bounding barrier effect", "fence_funnel_efficiency", "RULE_TR_06", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.5,2.8)", "Categorical(fence)", 0.80, 0.78, 0.65, 0.60, 135.0},
        {7, "TrafficLanes", "Model competing vehicle flow along intersecting roadways", "lane_delay_index", "RULE_TR_07", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.0,3.2)", "Categorical(asphalt)", 0.40, 0.88, 0.40, 0.98, 140.0},
        {8, "SpeedZones", "Reduce collision severity via enforced speed limits", "speed_zone_survival", "RULE_TR_08", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.3,2.1)", "Categorical(calmed)", 0.62, 0.42, 0.70, 0.75, 145.0},
        {9, "MigrationRoutes", "Connect breeding and winter ranges across clusters", "route_completion_rate", "RULE_TR_09", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.1,2.2)", "Categorical(corridor)", 0.84, 0.30, 0.80, 0.48, 150.0},
        {10, "BreedingGrounds", "Support seasonal recruitment in protected core patches", "breeding_recruitment_rate", "RULE_TR_10", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.5,2.0)", "Categorical(core)", 0.70, 0.18, 0.92, 0.20, 155.0},
        {11, "WinterRanges", "Sustain overwintering herds with adequate forage area", "winter_survival_ratio", "RULE_TR_11", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.4,2.0)", "Categorical(winter)", 0.72, 0.20, 0.88, 0.24, 160.0},
        {12, "WaterHoles", "Anchor drought-resilient hydration nodes along routes", "water_hole_access", "RULE_TR_12", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.2,2.1)", "Categorical(water)", 0.66, 0.24, 0.84, 0.30, 165.0},
        {13, "HedgerowLinks", "Maintain narrow woody cover links across open farmland", "hedgerow_connectivity", "RULE_TR_13", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.9,2.3)", "Categorical(hedgerow)", 0.75, 0.32, 0.74, 0.42, 170.0},
        {14, "StepStones", "Restore fragmented gaps via stepping-stone habitat patches", "stepstone_recovery_rate", "RULE_TR_14", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.3,2.2)", "Categorical(stepstone)", 0.77, 0.26, 0.85, 0.38, 175.0},
        {15, "ForestPatches", "Preserve interior forest patches from clearing", "forest_patch_area_ratio", "RULE_TR_15", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.4,2.1)", "Categorical(forest)", 0.82, 0.22, 0.88, 0.28, 180.0},
        {16, "GrasslandPatches", "Sustain open grassland grazing and transit patches", "grassland_patch_area", "RULE_TR_16", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.0,2.2)", "Categorical(grassland)", 0.69, 0.28, 0.80, 0.36, 185.0},
        {17, "WetlandPatches", "Protect flood-buffered wetland corridors", "wetland_connectivity", "RULE_TR_17", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.1,2.2)", "Categorical(wetland)", 0.71, 0.25, 0.83, 0.32, 190.0},
        {18, "UrbanEdges", "Mitigate high-traffic urban-wildland boundary conflicts", "urban_edge_barrier_index", "RULE_TR_18", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.2,3.0)", "Categorical(urban_edge)", 0.88, 0.74, 0.50, 0.90, 195.0},
        {19, "RailLines", "Manage linear rail-corridor crossing hazards", "rail_crossing_safety", "RULE_TR_19", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.4,2.9)", "Categorical(rail)", 0.86, 0.70, 0.56, 0.82, 200.0},
        {20, "LivestockPaths", "Coordinate shared seasonal transhumance and livestock tracks", "shared_path_harmony", "RULE_TR_20", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.0,2.2)", "Categorical(pasture)", 0.64, 0.30, 0.78, 0.44, 205.0},
        {21, "HuntingZones", "Track seasonal pressure and avoidance detours", "hunting_avoidance_rate", "RULE_TR_21", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.6,2.6)", "Categorical(managed)", 0.58, 0.46, 0.68, 0.52, 210.0},
        {22, "CameraTraps", "Monitor crossing structure usage and species passage", "camera_detection_rate", "RULE_TR_22", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.5,2.0)", "Categorical(sensor)", 0.90, 0.12, 0.88, 0.30, 215.0},
        {23, "TrackingCollars", "Measure herd movement trajectories and turn-back rates", "collar_telemetry_yield", "RULE_TR_23", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.4,2.0)", "Categorical(telemetry)", 0.86, 0.14, 0.86, 0.34, 220.0},
        {24, "RoadkillSurveys", "Audit collision mortality hotspots along road segments", "survey_hotspot_coverage", "RULE_TR_24", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.9,2.4)", "Categorical(survey)", 0.92, 0.52, 0.64, 0.86, 225.0},
        {25, "VegetationManagement", "Maintain visibility and cover near crossing approaches", "approach_cover_quality", "RULE_TR_25", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.2,2.1)", "Categorical(shrub)", 0.81, 0.24, 0.84, 0.40, 230.0},
        {26, "FundingPrograms", "Allocate restoration and structure construction budgets", "budget_leverage_ratio", "RULE_TR_26", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.3,2.0)", "Categorical(budget)", 0.88, 0.16, 0.86, 0.28, 235.0},
        {27, "LandownerAgreements", "Expand private-land corridor access via incentives", "agreement_participation", "RULE_TR_27", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.8,2.4)", "Categorical(private)", 0.72, 0.35, 0.76, 0.42, 240.0},
        {28, "SeasonalClosures", "Enforce temporary road closures during migration peaks", "closure_compliance_rate", "RULE_TR_28", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(3.6,1.9)", "Categorical(closed_road)", 0.76, 0.20, 0.84, 0.70, 245.0},
        {29, "PredatorRanges", "Model predator-prey corridor overlap and bottleneck risk", "predator_overlap_index", "RULE_TR_29", "Poisson(traffic)", "Gamma(2.2,1)", "Beta(2.9,2.3)", "Categorical(range)", 0.65, 0.30, 0.79, 0.36, 250.0},
    }};
    return cat;
}

const std::array<DisruptionCatalogEntry, NUM_DISRUPTIONS>& disruption_catalog() {
    static const std::array<DisruptionCatalogEntry, NUM_DISRUPTIONS> cat = {{
        {0, "D0_Nominal", 0, 0, 0, 1.00, 1.00, "Nominal baseline without additional disruptions"},
        {1, "D1_SeasonalMigrationPulse", 160, 40, 5, 1.85, 1.00, "Large seasonal migration pulse across clusters 0..4"},
        {2, "D2_TrafficSurge", 150, 50, 5, 1.00, 1.85, "Traffic surge across road clusters 0..4 for 50 ticks"},
        {3, "D3_StructureBlocked", 140, 40, 4, 1.00, 1.00, "Crossing structure flooded or blocked for 40 ticks"},
        {4, "D4_HabitatClearing", 210, 210, 10, 1.00, 1.00, "Land clearing removing connecting habitat across one cycle"},
        {5, "D5_FenceBreach", 180, 40, 1, 1.00, 1.00, "Fence breach on cluster 1 allowing wildlife onto roadway"},
        {6, "D6_DroughtWaterShift", 210, 210, 10, 1.22, 1.00, "Water hole shift altering migration drive for one cycle"},
        {7, "D7_FireClosure", 120, 30, 1, 0.45, 1.00, "Wildfire closing corridor cluster 3 for 30 ticks"},
        {8, "D8_ConstructionDetour", 210, 210, 10, 1.00, 1.00, "Road construction detour adding traffic delay for one cycle"},
        {9, "D9_CompoundPulseTrafficBlock", 280, 40, 5, 1.70, 1.75, "Compound migration pulse, traffic surge, and blocked structure"},
    }};
    return cat;
}

const std::array<PolicyCatalogEntry, NUM_POLICIES>& policy_catalog() {
    static const std::array<PolicyCatalogEntry, NUM_POLICIES> cat = {{
        {0, "POL_0", "ControlBaseline", "Baseline crossing and habitat dynamics", "Unmitigated collisions and fragmentation"},
        {1, "POL_1", "WildlifeBridge", "High-capacity vegetated overpass at hotspots", "High capital cost; needs funneling"},
        {2, "POL_2", "RoadFence", "Roadside fencing along crossing corridors", "Cuts collisions but raises barrier turn-backs"},
        {3, "POL_3", "SpeedZone", "Enforced speed limits on crossing segments", "Cuts collisions but raises traffic delay ticks"},
        {4, "POL_4", "StepStones", "Restores stepping-stone habitat patches", "Delayed recovery and restoration area cost"},
        {5, "POL_5", "SeasonalClosure", "Closes road segments during migration peaks", "Raises safe crossings but diverts road traffic"},
        {6, "POL_6", "UnderpassCulvert", "Lower-cost underpass culvert structures", "Lower usage and higher blockage sensitivity"},
        {7, "POL_7", "LandownerAgreement", "Private-land corridor access agreements", "Uneven stochastic participation"},
        {8, "POL_8", "ComboBridgeFence", "Shared-budget POL_1 + POL_2", "Fences funnel wildlife to bridges (synergy)"},
    }};
    return cat;
}

const std::array<RegimeCatalogEntry, NUM_MIGR_REGIMES>& migration_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_MIGR_REGIMES> cat = {{
        {0, "MIGR_0", "Sedentary", "Gamma(2.2,1)*0.35", "Low sedentary local movement"},
        {1, "MIGR_1", "SingleSeason", "Gamma(2.2,1)*seasonal", "Single seasonal migration peak"},
        {2, "MIGR_2", "Bimodal", "Gamma(2.2,1)*bimodal", "Two annual migration peaks"},
        {3, "MIGR_3", "ShortPulse", "Gamma(2.2,1)*pulse", "Short intense migration pulse"},
        {4, "MIGR_4", "RightTail", "Gamma(2.2,1)*burst", "Periodic right-tail movement bursts"},
        {5, "MIGR_5", "WaterFollow", "Gamma(2.2,1)*sinusoid", "Water-following sinusoidal migration"},
        {6, "MIGR_6", "Intermittent", "Gamma(2.2,1)*step", "Intermittent stop-and-go migration"},
        {7, "MIGR_7", "DelayedPulse", "Gamma(2.2,1)*delayed", "Late-cycle delayed migration pulse"},
        {8, "MIGR_8", "ClusterCorrelated", "Gamma(2.2,1)*cluster", "Correlated movement on clusters 0..3"},
    }};
    return cat;
}

const std::array<RegimeCatalogEntry, NUM_TRAFFIC_REGIMES>& traffic_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_TRAFFIC_REGIMES> cat = {{
        {0, "TRAFFIC_0", "LowStable", "Poisson(2.5)", "Low steady roadway traffic"},
        {1, "TRAFFIC_1", "DailyPeak", "Poisson(3.5/7.5)", "Moderate traffic with daily peaks"},
        {2, "TRAFFIC_2", "HighStable", "Poisson(8.2)", "High steady roadway traffic"},
        {3, "TRAFFIC_3", "WeekendSurge", "Poisson(4.2/9.0)", "Weekend recreational traffic surges"},
        {4, "TRAFFIC_4", "ClusterCorrelated", "Poisson(5.0*1.45)", "Correlated traffic on clusters 0..3"},
    }};
    return cat;
}

const std::array<RegimeCatalogEntry, NUM_RULES>& rule_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_RULES> cat = {{
        {0, "RULE_0", "ConnectivityFirst", "w*(1 + connectivity)", "Prioritizes connected corridors"},
        {1, "RULE_1", "SafetyFirst", "w*(1 + 0.65*traffic)", "Prioritizes high-collision crossings"},
        {2, "RULE_2", "CostFirst", "w/(1 + cost)", "Minimizes structural expenditure"},
        {3, "RULE_3", "TrafficFirst", "10*traffic + 0.35*w", "Minimizes roadway traffic friction"},
        {4, "RULE_4", "HabitatFirst", "18*connectivity + 0.45*w", "Prioritizes habitat restoration"},
        {5, "RULE_5", "AdaptiveClosure", "conditional_threshold", "Adaptive threshold closure rule"},
    }};
    return cat;
}

const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS>& capacity_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS> cat = {{
        {0, "CAP_0", "Tight", "mult=0.78", "Tight crossing and habitat buffer capacity"},
        {1, "CAP_1", "Baseline", "mult=1.00", "Baseline crossing and habitat buffer capacity"},
        {2, "CAP_2", "Expanded", "mult=1.26", "Expanded crossing and habitat buffer capacity"},
        {3, "CAP_3", "Abundant", "mult=1.52", "Abundant crossing and habitat buffer capacity"},
    }};
    return cat;
}

const std::array<CorridorClusterEntry, NUM_CORRIDOR_CLUSTERS>& cluster_catalog() {
    static const std::array<CorridorClusterEntry, NUM_CORRIDOR_CLUSTERS> cat = {{
        {0, "CL_00", "ForestPatches", "RoadCrossing_North", 1.15, 1.10},
        {1, "CL_01", "RiverBanks", "RoadCrossing_East", 1.10, 1.05},
        {2, "CL_02", "WetlandPatches", "RoadCrossing_West", 1.05, 0.95},
        {3, "CL_03", "GrasslandPatches", "RoadCrossing_South", 1.00, 1.00},
        {4, "CL_04", "BreedingGrounds", "RoadCrossing_Central", 1.18, 1.12},
        {5, "CL_05", "WinterRanges", "RoadCrossing_Highland", 1.12, 0.90},
        {6, "CL_06", "FarmEdges", "RoadCrossing_Valley", 0.96, 1.08},
        {7, "CL_07", "WaterHoles", "RoadCrossing_Ridge", 1.04, 0.92},
        {8, "CL_08", "StepStones", "RoadCrossing_Coast", 1.08, 1.15},
        {9, "CL_09", "PredatorRanges", "RoadCrossing_Border", 1.02, 0.98},
    }};
    return cat;
}

std::vector<EcoBenchmarkResult> evaluate_ecosystem_benchmarks(const Registry& reg) {
    const auto& cat = domain_catalog();
    std::vector<EcoBenchmarkResult> out;
    out.reserve(NUM_ECOSYSTEMS);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& d = cat[e];
        const auto& s = reg.ecosystems[e];
        double safe_est = std::clamp(0.88 - d.traffic_exposure * 0.25 + d.bridge_affinity * 0.14, 0.35, 0.98);
        double bar_risk = d.barrier_penalty * (1.0 - d.habitat_resilience * 0.35);
        double score = s.control_benchmark + safe_est * 28.0 - bar_risk * 18.0;
        bool valid = (score >= d.fixture_min_score * 0.8 && safe_est > 0.0 && bar_risk > 0.0);
        out.push_back(EcoBenchmarkResult{e, d.name, score, safe_est, bar_risk, valid});
    }
    return out;
}

std::size_t count_distinct_benchmarks(const std::vector<EcoBenchmarkResult>& benches) {
    std::set<std::string> seen;
    char buf[32];
    for (const auto& b : benches) {
        std::snprintf(buf, sizeof(buf), "%.4f", b.control_score);
        seen.insert(buf);
    }
    return seen.size();
}

bool verify_all_ecosystem_fixtures(const Registry& reg) {
    const auto& cat = domain_catalog();
    auto benches = evaluate_ecosystem_benchmarks(reg);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        if (reg.ecosystems[e].name != cat[e].name || !benches[e].fixture_valid) {
            return false;
        }
    }
    return true;
}

bool verify_all_catalogs() {
    const auto& d = disruption_catalog();
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (d[i].id != i) return false;
    }
    const auto& p = policy_catalog();
    for (std::size_t i = 0; i < p.size(); ++i) {
        if (p[i].id != i) return false;
    }
    const auto& m = migration_catalog();
    for (std::size_t i = 0; i < m.size(); ++i) {
        if (m[i].id != i) return false;
    }
    const auto& t = traffic_catalog();
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i].id != i) return false;
    }
    const auto& r = rule_catalog();
    for (std::size_t i = 0; i < r.size(); ++i) {
        if (r[i].id != i) return false;
    }
    const auto& c = capacity_catalog();
    for (std::size_t i = 0; i < c.size(); ++i) {
        if (c[i].id != i) return false;
    }
    const auto& cl = cluster_catalog();
    for (std::size_t i = 0; i < cl.size(); ++i) {
        if (cl[i].id != i) return false;
    }
    return true;
}

std::vector<EcoMatrixCell> build_eco_interaction_matrix(const Registry& reg) {
    const auto& cat = domain_catalog();
    std::vector<EcoMatrixCell> cells;
    cells.reserve(NUM_ECOSYSTEMS * NUM_ECOSYSTEMS);
    for (std::size_t a = 0; a < NUM_ECOSYSTEMS; ++a) {
        for (std::size_t b = 0; b < NUM_ECOSYSTEMS; ++b) {
            PairRelation rel = reg.eco_graph[a][b];
            double w = 0.10;
            switch (rel) {
                case PairRelation::HabitatLink: w = 0.85 * cat[a].habitat_resilience; break;
                case PairRelation::StructureRoute: w = 0.90 * cat[b].bridge_affinity; break;
                case PairRelation::RoadCrossing: w = 0.75 * (1.0 - cat[a].barrier_penalty * 0.4); break;
                case PairRelation::TrafficBarrier: w = 0.80 * cat[a].traffic_exposure; break;
                case PairRelation::SharedCorridor: w = 0.55; break;
                case PairRelation::NoProcessRoute: w = 0.10; break;
            }
            cells.push_back(EcoMatrixCell{a, b, rel, w});
        }
    }
    return cells;
}

std::array<double, NUM_ECOSYSTEMS> compute_corridor_readiness(
    const Registry& reg,
    CapacityLevel cap,
    DisruptionProfile disruption) {
    const auto& cat = domain_catalog();
    double mult = capacity_multiplier(cap);
    std::array<double, NUM_ECOSYSTEMS> scores{};
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        double pen = 1.0 + cat[e].barrier_penalty * 0.3;
        if (disruption == DisruptionProfile::D1SeasonalMigrationPulse && reg.ecosystems[e].cluster_id < 5) {
            pen *= 1.35;
        } else if (disruption == DisruptionProfile::D2TrafficSurge && cat[e].traffic_exposure > 0.7) {
            pen *= 1.45;
        }
        scores[e] = (cat[e].habitat_resilience * 45.0 + cat[e].bridge_affinity * 35.0) * mult / pen;
    }
    return scores;
}

} // namespace transhumance
