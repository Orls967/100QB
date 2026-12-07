#include "registry.hpp"
#include <cmath>
#include <cstdio>

namespace agora {

static constexpr const char* kEcoNames[kNumEcosystems] = {
    "DayMarkets",
    "NightMarkets",
    "FoodStalls",
    "FleaGrounds",
    "SpiceStalls",
    "ProduceStalls",
    "ClothingStalls",
    "ToolStalls",
    "FoodCarts",
    "CraftBooths",
    "BookStalls",
    "FlowerStalls",
    "FishStalls",
    "MeatStalls",
    "MarketOffices",
    "PermitDesks",
    "FeeCollectors",
    "CleaningCrews",
    "SecurityPatrols",
    "ParkingAreas",
    "PedestrianLanes",
    "StorageSheds",
    "WholesaleSuppliers",
    "VendorAssociations",
    "FootTrafficCounters",
    "PaymentTerminals",
    "WeatherCanopies",
    "HealthInspectors",
    "FundingPrograms",
    "ElectricityHookups",
};

static constexpr const char* kFamilyNames[kNumFamilies] = {
    "DayVendor",
    "NightVendor",
    "PreparedFood",
    "FreshProduce",
    "SpiceDryGoods",
    "ApparelTextiles",
    "HardwareTools",
    "MobileCarts",
    "ArtisanCraft",
    "BookMedia",
    "FloralHort",
    "SeafoodMeat",
    "MarketAdmin",
    "PermitOps",
    "FeeCollection",
    "SanitationCrew",
    "MarketSecurity",
    "ParkingTraffic",
    "PedestrianLane",
    "ColdStorage",
    "WholesaleSupply",
    "UtilityCanopy",
};

const char* Registry::EcosystemName(std::size_t eco_id) {
    if (eco_id < kNumEcosystems) {
        return kEcoNames[eco_id];
    }
    return "Unknown";
}

Registry Registry::Build() {
    Registry reg;
    reg.roles.reserve(kNumRoles);
    const char* actions[5] = {
        "allocate_stall",
        "issue_permit",
        "enforce_compliance",
        "serve_customer",
        "collect_fee",
    };

    for (std::size_t fam = 0; fam < kNumFamilies; ++fam) {
        for (std::size_t r = 0; r < kRolesPerFamily; ++r) {
            const std::size_t rid = fam * kRolesPerFamily + r;
            char code_buf[64];
            std::snprintf(code_buf, sizeof(code_buf), "AGR_%s_%02zu", kFamilyNames[fam], r);
            reg.roles.push_back(RoleSpec{
                rid,
                fam,
                std::string(code_buf),
                actions[rid % 5],
                static_cast<uint8_t>((rid % 4) + 1),
            });
        }
    }

    reg.entities.entity_id.resize(kNumEntities);
    reg.entities.role_id.resize(kNumEntities);
    reg.entities.ecosystem_id.resize(kNumEntities);
    reg.entities.cluster_id.resize(kNumEntities);
    reg.entities.market_tier.resize(kNumEntities);
    reg.entities.location_score.resize(kNumEntities);
    reg.entities.compliance_propensity.resize(kNumEntities);
    reg.entities.turnover_affinity.resize(kNumEntities);

    for (std::size_t eid = 0; eid < kNumEntities; ++eid) {
        const std::size_t eco = eid / kEntitiesPerEco;
        const std::size_t rid = eid % kNumRoles;
        const std::size_t clu = (eid * 7 + eco) % kNumClusters;
        uint8_t tier = 3;
        if (eco <= 13) {
            tier = 0; // vendor stall
        } else if (eco == 19 || eco == 20 || eco == 24) {
            tier = 1; // pedestrian lane / traffic
        } else if (eco == 14 || eco == 15 || eco == 16) {
            tier = 2; // office / permit / fee
        }
        reg.entities.entity_id[eid] = eid;
        reg.entities.role_id[eid] = rid;
        reg.entities.ecosystem_id[eid] = eco;
        reg.entities.cluster_id[eid] = clu;
        reg.entities.market_tier[eid] = tier;
        reg.entities.location_score[eid] = 0.65 + 0.05 * static_cast<double>(eid % 11);
        reg.entities.compliance_propensity[eid] = 0.55 + 0.04 * static_cast<double>((eid * 3 + clu) % 10);
        reg.entities.turnover_affinity[eid] = 0.70 + 0.03 * static_cast<double>((eid * 5 + eco) % 12);
    }

    reg.lane_edges.reserve(kNumClusters * 2);
    for (std::size_t c = 0; c < kNumClusters; ++c) {
        reg.lane_edges.push_back(MarketLaneEdge{
            c,
            (c + 1) % kNumClusters,
            45.0 + 8.0 * static_cast<double>(c),
            0.85 + 0.04 * static_cast<double>((c * 3) % 7),
            static_cast<uint8_t>((c % 2 == 0) ? 1 : 0),
        });
        reg.lane_edges.push_back(MarketLaneEdge{
            c,
            (c + 3) % kNumClusters,
            75.0 + 10.0 * static_cast<double>(c),
            0.75 + 0.05 * static_cast<double>((c * 5) % 6),
            0,
        });
    }

    reg.ecosystems.reserve(kNumEcosystems);
    const char* objectives[5] = {
        "maximize_stall_turnover",
        "balance_permit_compliance",
        "reduce_small_vendor_exit",
        "sustain_fee_revenue",
        "improve_lane_equity",
    };
    for (std::size_t e = 0; e < kNumEcosystems; ++e) {
        const double f = static_cast<double>(e);
        const double tm = 0.78 + 0.041 * static_cast<double>((e * 7 + 2) % 19);
        const double pm = 0.75 + 0.038 * static_cast<double>((e * 5 + 1) % 17);
        const double we = 0.65 + 0.044 * static_cast<double>((e * 11 + 3) % 15);
        const double tu = 0.82 + 0.035 * static_cast<double>((e * 3 + 4) % 13);
        const double rev_sc = (tm * tu * 105.0) / pm + 1.25 * f;
        const double cmp_sc = (1.0 / we) * 68.0 + 0.95 * f;
        reg.ecosystems.push_back(EcosystemBenchmark{
            e,
            kEcoNames[e],
            tm,
            pm,
            we,
            tu,
            rev_sc,
            cmp_sc,
            objectives[e % 5],
        });
    }

    return reg;
}

std::size_t Registry::CountDistinctEcosystems() const {
    std::size_t distinct = 0;
    for (std::size_t i = 0; i < ecosystems.size(); ++i) {
        bool uniq = true;
        for (std::size_t j = 0; j < i; ++j) {
            const double d1 = std::abs(ecosystems[i].control_revenue_score - ecosystems[j].control_revenue_score);
            const double d2 = std::abs(ecosystems[i].control_compliance_score - ecosystems[j].control_compliance_score);
            if (d1 < 1e-4 && d2 < 1e-4) {
                uniq = false;
                break;
            }
        }
        if (uniq) {
            ++distinct;
        }
    }
    return distinct;
}

} // namespace agora
