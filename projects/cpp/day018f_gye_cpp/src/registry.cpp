#include "registry.hpp"

#include <algorithm>
#include <cstdio>
#include "ecosystems.hpp"

namespace gye {

const char* pair_relation_name(PairRelation rel) noexcept {
    switch (rel) {
        case PairRelation::NoProcessRoute: return "no_process_route";
        case PairRelation::SharedHazardZone: return "shared_hazard_zone";
        case PairRelation::RiskPoolLink: return "risk_pool_link";
        case PairRelation::ClaimDependency: return "claim_dependency";
        case PairRelation::ReinsuranceLink: return "reinsurance_link";
        case PairRelation::SubsidyRoute: return "subsidy_route";
    }
    return "no_process_route";
}

Registry Registry::build() {
    Registry reg;
    static constexpr const char* kFamilies[NUM_FAMILIES] = {
        "PaddyGrower", "OrchardKeeper", "DairyHerder", "VegetablePlanter",
        "WaterSteward", "WeatherObserver", "FloodMonitor", "DroughtAnalyst",
        "PestScout", "SeedCustodian", "InputCoop", "SiloOperator",
        "ColdChainTech", "MarketBroker", "CreditOfficer", "ReinsuranceUnderwriter",
        "ClaimAdjudicator", "FieldInspector", "VillageElder", "ExtensionAgent",
        "SatelliteAnalyst", "SolidarityTreasurer"
    };
    static constexpr const char* kTiers[NUM_ROLES_PER_FAMILY] = {
        "Apprentice", "Junior", "Associate", "Practitioner", "Specialist",
        "Senior", "Lead", "Coordinator", "Auditor", "Supervisor",
        "Verifier", "Actuary", "Director", "Trustee", "Chair"
    };

    for (std::size_t f = 0; f < NUM_FAMILIES; ++f) {
        for (std::size_t t = 0; t < NUM_ROLES_PER_FAMILY; ++t) {
            const std::size_t rid = f * NUM_ROLES_PER_FAMILY + t;
            char code_buf[32];
            std::snprintf(code_buf, sizeof(code_buf), "ROLE_%03zu", rid);
            RoleDef& r = reg.roles[rid];
            r.id = rid;
            r.family_id = f;
            r.code = code_buf;
            r.name = std::string(kFamilies[f]) + "_" + kTiers[t];
            r.jobdesk = "Mutual_Pool_" + std::string(kFamilies[f]) + "_Tier_" + std::to_string(t);
            r.authorization = (t >= 10) ? "ApproveAndSettle" : ((t >= 5) ? "VerifyAndEscalate" : "ReportAndContribute");
            r.action = (f < 4) ? "ContributeAndClaim" : ((f < 9) ? "MonitorHazard" : ((f < 18) ? "AdjudicateAndUnderwrite" : "GovernAndTransfer"));
        }
    }

    const auto& profs = ecosystem_profiles();
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        EntityDef& e = reg.entities[i];
        e.id = i;
        char code_buf[32];
        std::snprintf(code_buf, sizeof(code_buf), "ENT_%04zu", i);
        e.code = code_buf;
        // Deterministic role assignment: all 330 roles used >= 3 times (330*3=990, +30=1020)
        e.role_id = i % NUM_ROLES;
        // Deterministic ecosystem assignment: 34 entities per ecosystem (30*34=1020)
        e.ecosystem_id = i / ENTITIES_PER_ECO;
        // Deterministic 10 zone clusters
        e.cluster_id = i % NUM_CLUSTERS;
        const auto& ep = profs[e.ecosystem_id];
        e.risk_tier = 0.65 + 0.70 * (static_cast<double>((i * 7 + e.ecosystem_id * 3) % 11) / 10.0);
        e.premium_sensitivity = 0.60 + 0.80 * ep.exit_elasticity + 0.15 * static_cast<double>(e.cluster_id) / 9.0;
        e.hazard_exposure = ep.base_hazard_rate * (0.80 + 0.40 * static_cast<double>((i * 5) % 9) / 8.0);
        e.base_insured_value = 320 + static_cast<std::int64_t>((i * 17 + e.ecosystem_id * 29) % 180);
    }

    // Explicit pool-hazard-reinsurance-subsidy graph (no hash topology)
    for (std::size_t a = 0; a < NUM_ECOSYSTEMS; ++a) {
        for (std::size_t b = 0; b < NUM_ECOSYSTEMS; ++b) {
            if (a == b) {
                reg.pool_graph[a][b] = PairRelation::RiskPoolLink;
                continue;
            }
            const bool a_farm = (a < 4);
            const bool b_farm = (b < 4);
            const bool a_haz = (a >= 4 && a <= 8) || a == 20;
            const bool b_haz = (b >= 4 && b <= 8) || b == 20;
            const bool a_adj = (a == 16 || a == 17);
            const bool b_adj = (b == 16 || b == 17);
            const bool a_reins = (a == 15 || a == 23 || a == 25);
            const bool b_reins = (b == 15 || b == 23 || b == 25);
            const bool a_sub = (a == 24 || a == 26 || a == 18 || a == 21 || a == 22);
            const bool b_sub = (b == 24 || b == 26 || b == 18 || b == 21 || b == 22);

            if ((a_farm && b_haz) || (b_farm && a_haz) || (a_haz && b_haz)) {
                reg.pool_graph[a][b] = PairRelation::SharedHazardZone;
            } else if ((a_farm && b_adj) || (b_farm && a_adj)) {
                reg.pool_graph[a][b] = PairRelation::ClaimDependency;
            } else if ((a_reins && (b_farm || b_sub || b_adj)) || (b_reins && (a_farm || a_sub || a_adj))) {
                reg.pool_graph[a][b] = PairRelation::ReinsuranceLink;
            } else if ((a_sub && (b_farm || b_sub)) || (b_sub && (a_farm || a_sub))) {
                reg.pool_graph[a][b] = PairRelation::SubsidyRoute;
            } else if ((a_farm && b_farm) || ((a % 5) == (b % 5))) {
                reg.pool_graph[a][b] = PairRelation::RiskPoolLink;
            } else {
                reg.pool_graph[a][b] = PairRelation::NoProcessRoute;
            }
        }
    }

    return reg;
}

RegistryAudit check_registry(const Registry& reg) {
    RegistryAudit audit;
    audit.entities = reg.entities.size();
    audit.roles = reg.roles.size();
    audit.ecosystems = NUM_ECOSYSTEMS;

    std::array<std::size_t, NUM_ROLES> role_counts{};
    std::array<std::size_t, NUM_ECOSYSTEMS> eco_counts{};
    std::size_t invalid = 0;
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        const auto& e = reg.entities[i];
        if (e.id != i || e.role_id >= NUM_ROLES || e.ecosystem_id >= NUM_ECOSYSTEMS || e.cluster_id >= NUM_CLUSTERS) {
            ++invalid;
        } else {
            role_counts[e.role_id] += 1;
            eco_counts[e.ecosystem_id] += 1;
        }
    }
    std::size_t unused = 0;
    std::size_t min_use = NUM_ENTITIES;
    for (std::size_t r = 0; r < NUM_ROLES; ++r) {
        if (role_counts[r] == 0) ++unused;
        min_use = std::min(min_use, role_counts[r]);
    }
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        if (eco_counts[e] != ENTITIES_PER_ECO) ++invalid;
    }

    audit.unused_roles = unused;
    audit.min_role_usage = min_use;
    audit.invalid_entities = invalid;
    audit.ok = (audit.entities == NUM_ENTITIES &&
                audit.roles == NUM_ROLES &&
                audit.ecosystems == NUM_ECOSYSTEMS &&
                unused == 0 &&
                min_use >= 3 &&
                invalid == 0);
    return audit;
}

} // namespace gye
