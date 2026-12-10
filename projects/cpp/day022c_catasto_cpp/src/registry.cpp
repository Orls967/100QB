#include "registry.hpp"

#include <algorithm>
#include <array>

namespace catasto {

static const std::array<const char*, kNumRoleFamilies> kFamilyPrefixes = {
    "ParcelSteward", "BoundarySurveyor", "CadastralRegistrar", "NotaryVerifier",
    "MediationOfficer", "LandJudge", "ArchiveKeeper", "TitleInsurer",
    "MortgageAssessor", "CustomaryElder", "VillageLiaison", "DroneMapper",
    "SatelliteAnalyst", "MarkerInspector", "FeeCollector", "BudgetAuditor",
    "ComplaintIntake", "LegalAidCounsel", "ForestRegulator", "CoastalMonitor",
    "ZoningPlanner", "TaxAssessor"
};

static const std::array<const char*, kRolesPerFamily> kRoleTiers = {
    "FieldIntake", "BoundaryCheck", "TitleDraft", "OverlapScan", "MarkerAudit",
    "FeeEstimate", "NoticeServe", "MediationPrep", "SettlementSign", "CourtBrief",
    "ArchiveIndex", "DisputeTriage", "ClusterLead", "AppealReview", "ComplianceSign"
};

static const std::array<const char*, kNumEcosystems> kEcoNames = {
    "RuralParcels", "UrbanParcels", "ForestParcels", "CoastalParcels",
    "LandOffices", "SurveyorGuilds", "VillageHeads", "CustomaryCouncils",
    "MediationCenters", "LandCourts", "NotaryOffices", "SatelliteMapping",
    "DroneSurveyUnits", "BoundaryMarkers", "TitleInsurers", "BankMortgages",
    "TaxOffices", "ForestAgencies", "CoastalAuthorities", "IrrigationBoards",
    "RoadPlanners", "HeirFamilies", "MigrantOwners", "CommunityMappers",
    "ArchiveRooms", "ComplaintDesks", "LegalAidClinics", "FeeCollectors",
    "AuditUnits", "ZoningBoards"
};

static TerrainKind eco_terrain_kind(int eco_id) {
    if (eco_id == 0) return TerrainKind::OpenRural;
    if (eco_id == 1) return TerrainKind::OpenUrban;
    if (eco_id == 2 || eco_id == 17) return TerrainKind::CanopyForest;
    if (eco_id == 3 || eco_id == 18) return TerrainKind::TideCoastal;
    if (eco_id == 21 || eco_id == 22 || eco_id == 19) return TerrainKind::OpenRural;
    if (eco_id == 20 || eco_id == 29 || eco_id == 16) return TerrainKind::OpenUrban;
    return TerrainKind::Institutional;
}

CadastralRegistry build_cadastral_registry() {
    CadastralRegistry reg;
    reg.roles.reserve(kNumRoles);
    for (int f = 0; f < kNumRoleFamilies; ++f) {
        for (int t = 0; t < kRolesPerFamily; ++t) {
            int rid = f * kRolesPerFamily + t;
            RoleSpec r;
            r.role_id = rid;
            r.family_id = f;
            char code_buf[16];
            std::snprintf(code_buf, sizeof(code_buf), "ROLE_%03d", rid);
            r.code = code_buf;
            r.title = std::string(kFamilyPrefixes[f]) + "_" + kRoleTiers[t];
            r.jobdesk = "Execute " + std::string(kRoleTiers[t]) + " for " + kFamilyPrefixes[f];
            r.authority = (t >= 10) ? "ApproveAndEscalate" : "RecordAndVerify";
            r.primary_action = std::string(kRoleTiers[t]);
            reg.roles.push_back(std::move(r));
        }
    }

    reg.ecosystems.reserve(kNumEcosystems);
    for (int e = 0; e < kNumEcosystems; ++e) {
        EcosystemSpec es;
        es.eco_id = e;
        es.name = kEcoNames[e];
        es.terrain = eco_terrain_kind(e);
        es.base_arrival_rate = 1.2 + 0.14 * static_cast<double>((e * 5 + 3) % 11);
        es.base_parcel_area_mu = 3.4 + 0.08 * static_cast<double>((e * 3 + 1) % 9);
        es.base_error_alpha = 1.8 + 0.12 * static_cast<double>(e % 7);
        es.base_error_beta = 9.0 + 0.35 * static_cast<double>((e + 2) % 8);
        if (es.terrain == TerrainKind::CanopyForest) {
            es.base_error_alpha += 0.9;
        } else if (es.terrain == TerrainKind::TideCoastal) {
            es.base_error_alpha += 1.1;
        }
        es.mediation_skill = 0.52 + 0.015 * static_cast<double>((e * 7) % 15);
        es.fee_multiplier = 0.85 + 0.04 * static_cast<double>((e * 4) % 12);
        es.marker_decay_scale = 140.0 + 18.0 * static_cast<double>((e * 3) % 10);
        es.capacity_weight = 1 + (e % 4);
        es.primary_metric = (e < 4) ? "overlap_area_ratio" : "resolution_time_tick";
        reg.ecosystems.push_back(std::move(es));
    }

    reg.entities.reserve(kNumEntities);
    reg.role_usage_counts.assign(kNumRoles, 0);
    reg.one_role_per_entity = true;
    reg.one_eco_per_entity = true;

    for (int idx = 0; idx < kNumEntities; ++idx) {
        int eco_id = idx / kEntitiesPerEco;
        int local_idx = idx % kEntitiesPerEco;
        int role_id = (idx * 7 + eco_id * 11) % kNumRoles;
        if (idx < kNumRoles) {
            role_id = idx;
        } else if (idx < 2 * kNumRoles) {
            role_id = idx - kNumRoles;
        } else if (idx < 3 * kNumRoles) {
            role_id = idx - 2 * kNumRoles;
        }
        int cluster_id = (eco_id * 7 + local_idx) % kNumClusters;

        EntitySpec ent;
        ent.entity_id = idx;
        char ebuf[16];
        std::snprintf(ebuf, sizeof(ebuf), "ENT_%04d", idx);
        ent.code = ebuf;
        ent.role_id = role_id;
        ent.eco_id = eco_id;
        ent.cluster_id = cluster_id;
        ent.terrain = reg.ecosystems[eco_id].terrain;
        ent.area_propensity = 0.75 + 0.025 * static_cast<double>((idx * 13 + eco_id) % 21);
        ent.survey_precision = 0.65 + 0.015 * static_cast<double>((role_id + local_idx) % 20);
        ent.dispute_propensity = 0.12 + 0.018 * static_cast<double>((idx * 5 + cluster_id) % 15);
        ent.fee_base = 18.0 + 1.5 * static_cast<double>((eco_id + local_idx) % 16);

        int base_eco = eco_id * kEntitiesPerEco;
        ent.neighbor_a = base_eco + ((local_idx + 1) % kEntitiesPerEco);
        int next_eco = (eco_id + 1) % kNumEcosystems;
        ent.neighbor_b = next_eco * kEntitiesPerEco + (local_idx % kEntitiesPerEco);
        ent.office_hub = 4 * kEntitiesPerEco + (cluster_id % kEntitiesPerEco);
        ent.court_hub = 9 * kEntitiesPerEco + (cluster_id % kEntitiesPerEco);

        reg.role_usage_counts[role_id] += 1;
        reg.entities.push_back(std::move(ent));
    }

    reg.unused_roles = 0;
    reg.min_role_usage = kNumEntities;
    for (int c : reg.role_usage_counts) {
        if (c == 0) ++reg.unused_roles;
        if (c < reg.min_role_usage) reg.min_role_usage = c;
    }

    return reg;
}

int classify_route_kind(const CadastralRegistry& reg, int i, int j) {
    const EntitySpec& a = reg.entities[i];
    const EntitySpec& b = reg.entities[j];
    if (a.neighbor_a == j || a.neighbor_b == j || b.neighbor_a == i || b.neighbor_b == i) {
        return 1;  // shared_boundary
    }
    if (a.office_hub == j || b.office_hub == i || (a.eco_id == b.eco_id && ((i + j) % 5 == 0))) {
        return 2;  // certificate_link
    }
    if (a.cluster_id == b.cluster_id && ((a.eco_id < 4 && b.eco_id == 25) || (b.eco_id < 4 && a.eco_id == 25))) {
        return 3;  // complaint_route
    }
    if (a.cluster_id == b.cluster_id && (a.eco_id == 8 || b.eco_id == 8 || a.eco_id == 26 || b.eco_id == 26)) {
        return 4;  // mediation_route
    }
    if (a.court_hub == j || b.court_hub == i) {
        return 5;  // court_route
    }
    return 0;  // no_process_route
}

const char* route_kind_label(int kind) {
    switch (kind) {
        case 1: return "shared_boundary";
        case 2: return "certificate_link";
        case 3: return "complaint_route";
        case 4: return "mediation_route";
        case 5: return "court_route";
        default: return "no_process_route";
    }
}

}  // namespace catasto
