#include "registry.hpp"

#include <cmath>
#include <cstdio>

namespace annona::registry {

namespace {
constexpr std::array<const char*, 6> kEdgeNames = {
    "no_process_route",
    "shared_store",
    "supply_route",
    "price_link",
    "storage_link",
    "capacity_conflict"
};

constexpr std::array<const char*, kNumFamilies> kFamilyNames = {
    "GrainSteward", "OilSteward", "TuberSteward", "ExportCoordinator",
    "MillOperator", "DryerOperator", "PressOperator", "CurerOperator",
    "StoreInspector", "FumigationLead", "MoistureAnalyst", "PriceClerk",
    "MarketScout", "TruckDispatcher", "PortOfficer", "CustomsBroker",
    "CreditOfficer", "MemberClerk", "HarvestForecaster", "SeedSupplier",
    "PestMonitor", "AuditReviewer"
};

constexpr std::array<const char*, kRolesPerFamily> kRoleVerbs = {
    "intake", "weigh", "grade", "dry", "store",
    "fumigate", "price", "allocate", "bag", "dispatch",
    "clear", "inspect", "subsidize", "audit", "reconcile"
};

constexpr std::array<const char*, kNumEcosystems> kEcoNames = {
    "GrainStores", "OilStores", "TuberStores", "ExportDepots",
    "RiceMills", "CornDryers", "PalmPressers", "CassavaProcessors",
    "SweetPotatoCurers", "WarehouseInspectors", "FumigationCrews", "MoistureLabs",
    "PriceBoards", "MarketScouts", "TransportTrucks", "PortTerminals",
    "CustomsDesks", "CreditUnions", "MemberRegistries", "HarvestForecasters",
    "SeedSuppliers", "FarmerGroups", "Wholesalers", "RetailKiosks",
    "ReliefAgencies", "PestWatchers", "BaggingLines", "WeighStations",
    "AuditCommittees", "LoanOfficers"
};

// Deterministic cluster assignment (0..9)
constexpr std::array<int, kNumEcosystems> kEcoClusters = {
    0, 1, 2, 3, // Grain->0, Oil->1, Tuber->2, Export->3
    0, 0, 1, 2, // RiceMills->0, CornDryers->0, PalmPressers->1, CassavaProcessors->2
    2, 5, 5, 5, // SweetPotatoCurers->2, WarehouseInspectors->5, FumigationCrews->5, MoistureLabs->5
    6, 6, 8, 3, // PriceBoards->6, MarketScouts->6, TransportTrucks->8, PortTerminals->3
    3, 9, 7, 4, // CustomsDesks->3, CreditUnions->9, MemberRegistries->7, HarvestForecasters->4
    4, 4, 7, 7, // SeedSuppliers->4, FarmerGroups->4, Wholesalers->7, RetailKiosks->7
    8, 8, 1, 6, // ReliefAgencies->8, PestWatchers->8, BaggingLines->1, WeighStations->6
    9, 9        // AuditCommittees->9, LoanOfficers->9
};

// Category: 0=StoreDepot, 1=Processor, 2=SupplyMarket, 3=MemberLogistics, 4=InspectionCredit
constexpr std::array<uint8_t, kNumEcosystems> kEcoCategories = {
    0, 0, 0, 0,
    1, 1, 1, 1,
    1, 4, 4, 4,
    2, 2, 3, 0,
    3, 4, 3, 2,
    2, 2, 3, 3,
    3, 4, 1, 2,
    4, 4
};
} // namespace

const char* edge_kind_name(GraphEdgeKind k) noexcept {
    return kEdgeNames[static_cast<int>(k)];
}

Registry build_registry() {
    Registry reg;
    char buf[128];

    for (int f = 0; f < kNumFamilies; ++f) {
        for (int r = 0; r < kRolesPerFamily; ++r) {
            int id = f * kRolesPerFamily + r;
            Role role;
            role.id = id;
            std::snprintf(buf, sizeof(buf), "ROLE_%03d", id);
            role.code = buf;
            role.family_id = f;
            role.family_name = kFamilyNames[f];
            std::snprintf(buf, sizeof(buf), "%s_%s_%02d", kFamilyNames[f], kRoleVerbs[r], r + 1);
            role.name = buf;
            std::snprintf(buf, sizeof(buf), "Execute %s workflow for %s unit #%02d", kRoleVerbs[r], kFamilyNames[f], r + 1);
            role.jobdesk = buf;
            std::snprintf(buf, sizeof(buf), "AUTH_%s_L%d", kFamilyNames[f], (r % 3) + 1);
            role.authorization = buf;
            role.action = kRoleVerbs[r];
            reg.roles[id] = role;
        }
    }

    for (int e = 0; e < kNumEcosystems; ++e) {
        EcosystemMeta meta;
        meta.id = e;
        meta.name = kEcoNames[e];
        meta.cluster_id = kEcoClusters[e];
        meta.category = kEcoCategories[e];
        meta.base_storage = 40 + (e % 7) * 4 + (kEcoClusters[e] % 4) * 3;
        meta.base_buffer_stock = 18 + (e % 5) * 4 + (kEcoClusters[e] % 3) * 2;
        meta.price_index = 0.90 + 0.035 * static_cast<double>(e % 8) + 0.025 * static_cast<double>(kEcoClusters[e] % 3);
        reg.ecosystems[e] = meta;
    }

    for (int i = 0; i < kNumEntities; ++i) {
        int eco_id = i / kEntitiesPerEco;
        int local_idx = i % kEntitiesPerEco;
        int role_id = i % kNumRoles;
        int cl_id = reg.ecosystems[eco_id].cluster_id;

        Entity ent;
        ent.id = i;
        std::snprintf(buf, sizeof(buf), "ENT_%04d", i);
        ent.code = buf;
        ent.role_id = role_id;
        ent.ecosystem_id = eco_id;
        ent.cluster_id = cl_id;
        ent.stock_init = static_cast<double>(reg.ecosystems[eco_id].base_buffer_stock) * (0.82 + 0.014 * static_cast<double>(local_idx % 11));
        ent.storage_cap = static_cast<double>(reg.ecosystems[eco_id].base_storage) * (0.85 + 0.012 * static_cast<double>((local_idx + 2) % 13));
        ent.price_sensitivity = 0.45 + 0.03 * static_cast<double>((i * 5 + eco_id) % 17);
        ent.spoilage_rate = 0.02 + 0.004 * static_cast<double>((eco_id + local_idx) % 9);
        ent.smallholder_weight = 0.20 + 0.55 * std::fabs(std::sin(static_cast<double>(i + 1) * 0.19));

        reg.entities[i] = ent;
        reg.role_counts[role_id]++;
        reg.eco_counts[eco_id]++;
    }

    for (int u = 0; u < kNumEcosystems; ++u) {
        for (int v = 0; v < kNumEcosystems; ++v) {
            if (u == v) {
                reg.eco_graph[u * kNumEcosystems + v] = GraphEdgeKind::CapacityConflict;
                continue;
            }
            uint8_t cu = reg.ecosystems[u].category;
            uint8_t cv = reg.ecosystems[v].category;
            int clu = reg.ecosystems[u].cluster_id;
            int clv = reg.ecosystems[v].cluster_id;

            GraphEdgeKind kind = GraphEdgeKind::NoProcessRoute;
            if ((cu == 2 || cu == 1) && cv == 0) {
                kind = GraphEdgeKind::SupplyRoute;
            } else if (cu == 0 && (cv == 3 || cv == 1)) {
                kind = GraphEdgeKind::SharedStore;
            } else if (cu == 2 && (cv == 3 || cv == 2)) {
                kind = GraphEdgeKind::PriceLink;
            } else if ((cu == 0 || cu == 4) && cv == 4) {
                kind = GraphEdgeKind::StorageLink;
            } else if (clu == clv) {
                kind = GraphEdgeKind::CapacityConflict;
            }
            reg.eco_graph[u * kNumEcosystems + v] = kind;
        }
    }

    return reg;
}

} // namespace annona::registry
