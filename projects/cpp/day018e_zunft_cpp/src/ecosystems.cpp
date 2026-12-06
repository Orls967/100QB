#include "ecosystems.hpp"

#include <cmath>
#include <unordered_set>

namespace zunft {

const std::array<EcoDomainDef, NUM_ECOSYSTEMS>& domain_catalog() {
    static const std::array<EcoDomainDef, NUM_ECOSYSTEMS> kDomains = {{
        {0, "StoneWorks", "carve_structural_ashlar", "completed_work_unit", "MostEndangeredFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.88, 0.34, 0.92, 42.0, 12.0},
        {1, "TimberWorks", "join_load_bearing_beams", "completed_work_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.85, 0.31, 0.89, 38.0, 11.5},
        {2, "TextileRooms", "stabilize_historic_tapestries", "authenticity_loss_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.91, 0.28, 0.95, 34.0, 11.0},
        {3, "ArchiveLabs", "deacidify_and_bind_folios", "deferred_loss_work_unit", "AdaptiveTriage", "Poisson", "Weibull", "Gamma", "Beta", 0.93, 0.25, 0.97, 36.0, 12.2},
        {4, "QuarryYards", "extract_matched_limestone", "procured_material_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.72, 0.54, 0.65, 50.0, 10.5},
        {5, "SawMills", "season_oak_and_cedar", "procured_material_unit", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.70, 0.49, 0.62, 48.0, 10.2},
        {6, "DyeHouses", "prepare_mineral_and_plant_dyes", "wasted_material_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.79, 0.44, 0.78, 30.0, 9.8},
        {7, "LimeKilns", "slake_hydraulic_lime_mortar", "consumed_material_unit", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.74, 0.46, 0.71, 44.0, 10.4},
        {8, "GlassKilns", "anneal_crown_stained_glass", "authenticity_loss_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.86, 0.51, 0.84, 28.0, 10.1},
        {9, "MetalForges", "forge_wrought_iron_anchors", "procured_material_unit", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.81, 0.42, 0.76, 35.0, 10.6},
        {10, "MosaicStudios", "reset_tesserae_bedding", "completed_work_unit", "VisitorValueFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.89, 0.36, 0.91, 31.0, 11.1},
        {11, "PaintingLabs", "consolidate_fresco_pigments", "authenticity_loss_unit", "AdaptiveTriage", "Poisson", "Weibull", "Gamma", "Beta", 0.94, 0.33, 0.96, 29.0, 11.4},
        {12, "BookBinderies", "rebind_vellum_codices", "completed_work_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.90, 0.29, 0.93, 32.0, 11.2},
        {13, "SurveyTeams", "map_structural_fissures", "median_wait_tick", "MostEndangeredFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.83, 0.22, 0.85, 40.0, 10.9},
        {14, "ScaffoldCrews", "erect_load_transfer_scaffolds", "completed_work_unit", "MostEndangeredFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.76, 0.30, 0.70, 46.0, 10.8},
        {15, "MasterWorkshops", "supervise_senior_crafts", "final_skill_hour_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.97, 0.24, 0.92, 33.0, 12.6},
        {16, "ApprenticeSchools", "train_guild_cohorts", "applied_skill_hour_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.84, 0.21, 0.82, 45.0, 11.8},
        {17, "GuildHalls", "arbitrate_craft_standards", "travel_hour_unit", "AdaptiveTriage", "Poisson", "Weibull", "Gamma", "Beta", 0.80, 0.19, 0.88, 37.0, 10.7},
        {18, "ReplicaShops", "fabricate_sacrificial_molds", "wasted_material_unit", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.77, 0.38, 0.68, 39.0, 10.3},
        {19, "SalvageYards", "grade_reclaimed_ashlar_and_oak", "procured_material_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.73, 0.35, 0.64, 43.0, 10.0},
        {20, "ClimateVaults", "buffer_fragile_fragments", "deferred_loss_work_unit", "MostEndangeredFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.82, 0.27, 0.90, 35.0, 11.3},
        {21, "ConditionSurveys", "score_urgency_index", "backlog_clearance_ratio", "AdaptiveTriage", "Poisson", "Weibull", "Gamma", "Beta", 0.85, 0.20, 0.87, 41.0, 11.6},
        {22, "DonorFunds", "smooth_multi_season_grants", "median_recovery_tick", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.69, 0.41, 0.74, 47.0, 9.9},
        {23, "PermitOffices", "clear_conservation_permits", "median_wait_tick", "VisitorValueFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.68, 0.39, 0.79, 36.0, 9.7},
        {24, "VisitorSites", "stage_public_heritage_sites", "completed_work_unit", "VisitorValueFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.78, 0.37, 0.94, 52.0, 12.1},
        {25, "SpecialistRegistries", "dispatch_rare_masters", "travel_hour_unit", "SkillTransferFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.92, 0.26, 0.86, 30.0, 11.7},
        {26, "TransportCarts", "haul_heavy_stone_and_timber", "travel_hour_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.67, 0.45, 0.60, 49.0, 9.6},
        {27, "ToolSmiths", "temper_chisels_and_adzes", "consumed_material_unit", "CostFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.80, 0.32, 0.75, 34.0, 10.5},
        {28, "MaterialRegistries", "audit_quarry_provenance", "wasted_material_unit", "MaterialAvailableFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.75, 0.33, 0.81, 40.0, 10.6},
        {29, "EmergencyShoring", "brace_collapsing_arches", "deferred_loss_work_unit", "MostEndangeredFirst", "Poisson", "Weibull", "Gamma", "Beta", 0.87, 0.40, 0.91, 44.0, 12.4}
    }};
    return kDomains;
}

const std::array<DisruptionCatalogEntry, NUM_DISRUPTIONS>& disruption_catalog() {
    static const std::array<DisruptionCatalogEntry, NUM_DISRUPTIONS> kDis = {{
        {0, "D0_Nominal", 0, 0, 0, 1.00, 1.00, "Baseline synthetic work seasons without external shocks"},
        {1, "D1_MaterialShortage", 160, 40, 3, 0.18, 1.15, "Supplier cluster material cutoff for 40 ticks"},
        {2, "D2_MasterRetirementWave", 180, 45, 5, 0.95, 1.10, "Simultaneous master retirements in half of guild clusters"},
        {3, "D3_DamageSurge", 140, 40, 3, 1.00, 2.10, "Poisson damage arrival surge on target site cluster for 40 ticks"},
        {4, "D4_PermitFreeze", 120, 40, 3, 1.00, 1.20, "Conservation permit freeze stalling start of works for 40 ticks"},
        {5, "D5_FundingGap", 210, 210, 10, 0.80, 1.10, "One-season donor funding contraction"},
        {6, "D6_ClimateDecayWave", 210, 210, 10, 1.00, 2.65, "One-season humidity accelerating unattended backlog decay"},
        {7, "D7_EmergencyShoring", 260, 30, 10, 0.90, 1.35, "30-tick emergency shoring diversion"},
        {8, "D8_MaterialSubstitution", 210, 80, 10, 0.85, 1.25, "Substitute material requiring retraining and extra waste"},
        {9, "D9_CompoundShortageRetirement", 160, 65, 6, 0.18, 1.50, "Compound material cutoff plus master retirement wave"}
    }};
    return kDis;
}

const std::array<PolicyCatalogEntry, NUM_POLICIES>& policy_catalog() {
    static const std::array<PolicyCatalogEntry, NUM_POLICIES> kPol = {{
        {0, "POL_0", "ControlBaseline", "Standard procurement, training, and triage", "Baseline reference"},
        {1, "POL_1", "StrategicReserve", "Pre-stockpiled materials buffer D1 shortages", "Stored reserve ages and increases wasted_material_unit"},
        {2, "POL_2", "ApprenticeExpansion", "Expands apprentice training hours", "Masters teach more, lowering short-term applied_skill_hour_unit"},
        {3, "POL_3", "SalvageReuse", "Reclaims stone/timber to cut external procurement", "Increases authenticity_loss_unit"},
        {4, "POL_4", "VulnerabilityTriage", "Prioritizes top-10 endangered sites", "Extends wait ticks for lower-urgency backlog"},
        {5, "POL_5", "GuildMasterRotation", "Rotates masters across guild clusters", "Adds travel_hour_unit overhead"},
        {6, "POL_6", "ClimateVault", "Climate-buffered storage slows waiting decay & spoilage", "High operating cost and finite vault slots"},
        {7, "POL_7", "DonorSmoothing", "Smooths D5 donor funding shocks", "Uneven donor participation across sites"},
        {8, "POL_8", "ComboReserveApprentice", "Joint POL_1 + POL_2 shared budget", "Synergistic when masters present; reserve spoils if understaffed"}
    }};
    return kPol;
}

const std::array<RegimeCatalogEntry, NUM_SCARC_REGIMES>& scarcity_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_SCARC_REGIMES> kScarc = {{
        {0, "SCARC_0", "AbundantSupply", "Weibull(1.6, 0.70)", "Ample quarry and timber supply"},
        {1, "SCARC_1", "StableLimited", "Weibull(1.6, 1.00)", "Steady quota-capped deliveries"},
        {2, "SCARC_2", "SeasonalSupply", "Sinusoidal + Weibull(1.6, 1.15)", "Seasonal extraction cadence"},
        {3, "SCARC_3", "RightTailLead", "Weibull(1.6, 1.85)", "Heavy-tailed transport lead times"},
        {4, "SCARC_4", "SingleMaterialShort", "Weibull(1.6, 1.30)", "Single material bottleneck"},
        {5, "SCARC_5", "DualMaterialShort", "Weibull(1.6, 1.45)", "Concurrent two-material bottleneck"},
        {6, "SCARC_6", "IntermittentSupply", "Square-wave + Weibull(1.6, 1.35)", "Intermittent quarry closures"},
        {7, "SCARC_7", "PriceSurgeGradual", "Ramp + Weibull(1.6, 1.25)", "Gradual price escalation reducing effective volume"},
        {8, "SCARC_8", "ClusterCorrelated", "Correlated + Weibull(1.6, 1.40)", "Correlated shortage in clusters 0..2"}
    }};
    return kScarc;
}

const std::array<RegimeCatalogEntry, NUM_SKILL_REGIMES>& skill_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_SKILL_REGIMES> kSkill = {{
        {0, "SKILL_0", "FastShortLag", "Beta(6.0, 1.6)", "Rapid master-to-apprentice transfer"},
        {1, "SKILL_1", "Moderate", "Beta(4.2, 2.2)", "Standard three-season apprenticeship"},
        {2, "SKILL_2", "SlowTransfer", "Beta(2.5, 3.5)", "Long-lag intricate craft mastery"},
        {3, "SKILL_3", "SingleKeyMaster", "Beta(3.0, 2.8)", "Concentrated single-master dependency"},
        {4, "SKILL_4", "ClusterCorrelated", "Beta(3.4, 2.5)", "Cluster-correlated guild training"}
    }};
    return kSkill;
}

const std::array<RegimeCatalogEntry, NUM_RULES>& rule_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_RULES> kRules = {{
        {0, "RULE_0", "MostEndangeredFirst", "1.6*backlog + 0.2*min(mat,skill)", "Urgency-first queue ordering"},
        {1, "RULE_1", "MaterialAvailableFirst", "1.5*mat + 0.4*backlog + 0.1*skill", "Material-ready queue ordering"},
        {2, "RULE_2", "CostFirst", "1.3*budget + 0.3*mat - 0.1*backlog", "Budget-constrained queue ordering"},
        {3, "RULE_3", "SkillTransferFirst", "1.4*skill + 0.3*backlog + 0.2*(eco%5)", "Skill-aligned queue ordering"},
        {4, "RULE_4", "VisitorValueFirst", "1.1*backlog + 8*visitor_weight", "Public heritage visibility ordering"},
        {5, "RULE_5", "AdaptiveTriage", "sqrt(backlog*min(mat,skill)) + 0.25*budget", "Balanced geometric triage"}
    }};
    return kRules;
}

const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS>& capacity_catalog() {
    static const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS> kCaps = {{
        {0, "CAP_0", "Tight", "0.72x", "Constrained workshop, warehouse, and grant capacity"},
        {1, "CAP_1", "Baseline", "1.00x", "Nominal federation capacity"},
        {2, "CAP_2", "Expanded", "1.32x", "Expanded guild bays and storage"},
        {3, "CAP_3", "Abundant", "1.65x", "High-reserve federation capacity"}
    }};
    return kCaps;
}

const std::array<GuildClusterEntry, NUM_GUILD_CLUSTERS>& cluster_catalog() {
    static const std::array<GuildClusterEntry, NUM_GUILD_CLUSTERS> kClusters = {{
        {0, "GC_0", "Masonry", "StoneWorks", 0.90, 0.42},
        {1, "GC_1", "Carpentry", "TimberWorks", 0.86, 0.38},
        {2, "GC_2", "Textiles", "TextileRooms", 0.92, 0.34},
        {3, "GC_3", "Archives", "ArchiveLabs", 0.94, 0.29},
        {4, "GC_4", "Extraction", "QuarryYards", 0.74, 0.55},
        {5, "GC_5", "Kilns", "LimeKilns", 0.78, 0.48},
        {6, "GC_6", "GlassMetal", "GlassKilns", 0.85, 0.46},
        {7, "GC_7", "FineArts", "PaintingLabs", 0.93, 0.35},
        {8, "GC_8", "Surveys", "SurveyTeams", 0.82, 0.26},
        {9, "GC_9", "Shoring", "EmergencyShoring", 0.88, 0.40}
    }};
    return kClusters;
}

std::vector<EcoBenchmarkResult> evaluate_ecosystem_benchmarks(const Registry& reg) {
    const auto& doms = domain_catalog();
    std::vector<EcoBenchmarkResult> out;
    out.reserve(NUM_ECOSYSTEMS);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& d = doms[e];
        const double score =
            d.baseline_capacity * (0.45 * d.skill_weight + 0.35 * d.heritage_value) -
            12.0 * d.scarcity_risk +
            0.25 * static_cast<double>(reg.ecosystems[e].neighbors.size());
        const double work_est = d.baseline_capacity * (1.0 - 0.4 * d.scarcity_risk);
        out.push_back(EcoBenchmarkResult{
            e,
            d.name,
            score,
            work_est,
            d.scarcity_risk,
            score >= d.fixture_min_score,
        });
    }
    return out;
}

std::size_t count_distinct_benchmarks(const std::vector<EcoBenchmarkResult>& benches) {
    std::unordered_set<long long> uniq;
    for (const auto& b : benches) {
        uniq.insert(std::llround(b.control_score * 100.0));
    }
    return uniq.size();
}

bool verify_all_ecosystem_fixtures(const Registry& reg) {
    const auto benches = evaluate_ecosystem_benchmarks(reg);
    if (benches.size() != NUM_ECOSYSTEMS) return false;
    for (const auto& b : benches) {
        if (!b.fixture_valid) return false;
    }
    return count_distinct_benchmarks(benches) >= 20;
}

bool verify_all_catalogs() {
    return domain_catalog().size() == NUM_ECOSYSTEMS &&
           disruption_catalog().size() == NUM_DISRUPTIONS &&
           policy_catalog().size() == NUM_POLICIES &&
           scarcity_catalog().size() == NUM_SCARC_REGIMES &&
           skill_catalog().size() == NUM_SKILL_REGIMES &&
           rule_catalog().size() == NUM_RULES &&
           capacity_catalog().size() == NUM_CAP_LEVELS &&
           cluster_catalog().size() == NUM_GUILD_CLUSTERS;
}

std::vector<EcoMatrixCell> build_eco_interaction_matrix(const Registry& reg) {
    const auto& doms = domain_catalog();
    std::vector<EcoMatrixCell> cells;
    cells.reserve(NUM_ECOSYSTEMS * NUM_ECOSYSTEMS);
    for (std::size_t i = 0; i < NUM_ECOSYSTEMS; ++i) {
        for (std::size_t j = 0; j < NUM_ECOSYSTEMS; ++j) {
            const PairRelation rel = reg.eco_graph[i][j];
            const double w =
                (rel == PairRelation::NoProcessRoute) ? 0.0
                : 0.5 * (doms[i].skill_weight + doms[j].heritage_value);
            cells.push_back(EcoMatrixCell{i, j, rel, w});
        }
    }
    return cells;
}

std::array<double, NUM_ECOSYSTEMS> compute_workshop_readiness(
    const Registry& reg,
    CapacityLevel cap,
    DisruptionProfile disruption) {
    const auto& doms = domain_catalog();
    const auto& dis = disruption_catalog()[static_cast<std::size_t>(disruption)];
    const double mult = capacity_multiplier(cap);
    std::array<double, NUM_ECOSYSTEMS> out{};
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const double raw =
            (doms[e].skill_weight * mult * dis.supply_mult) /
            (1.0 + doms[e].scarcity_risk * dis.decay_mult +
             0.02 * static_cast<double>(reg.ecosystems[e].cluster_id));
        out[e] = std::max(0.05, raw);
    }
    return out;
}

} // namespace zunft
