#include "registry.hpp"
#include <array>
#include <cstdio>
#include <unordered_set>

namespace stoa {

namespace {

constexpr std::array<const char*, NUM_ROLE_FAMILIES> FAMILY_NAMES = {
    "CirculationDesk",
    "CatalogSteward",
    "InterlibraryAgent",
    "HoldQueueClerk",
    "ConservationTech",
    "BindingSpecialist",
    "CourierDispatcher",
    "ShelfAuditor",
    "AcquisitionPlanner",
    "RareVaultCustodian",
    "DigitalBridgeOp",
    "ReturnSorter",
    "MembershipOfficer",
    "AccessibilityAid",
    "DisasterResponder",
    "TextbookCoordinator",
    "YouthCollectionLead",
    "LanguageCurator",
    "MobileRouteDriver",
    "DropBoxCollector",
    "ArchiveVerifier",
    "PolicyInspector"
};

constexpr std::array<const char*, ROLES_PER_FAMILY> TIER_QUALIFIERS = {
    "Junior", "Associate", "Senior", "Lead", "Principal",
    "NightShift", "Weekend", "Regional", "Mobile", "Express",
    "Audit", "Intake", "Dispatch", "Recovery", "Chief"
};

constexpr std::array<const char*, NUM_ECOSYSTEMS> ECO_NAMES = {
    "E00_PublicLibraries",
    "E01_SchoolShelves",
    "E02_ArchiveRooms",
    "E03_MobileLibraries",
    "E04_UniversityLibraries",
    "E05_LawLibraries",
    "E06_MedicalLibraries",
    "E07_CommunityReadingRooms",
    "E08_PrisonLibraries",
    "E09_HospitalLibraries",
    "E10_RuralBookmobiles",
    "E11_IslandDropBoxes",
    "E12_CatalogHubs",
    "E13_DigitizationLabs",
    "E14_BindingWorkshops",
    "E15_ConservationLabs",
    "E16_CourierPools",
    "E17_ReturnSortingCenters",
    "E18_AcquisitionDesks",
    "E19_RareBookVaults",
    "E20_TextbookPools",
    "E21_ChildrenCorners",
    "E22_LanguageCollections",
    "E23_MuseumLibraries",
    "E24_CorporateLibraries",
    "E25_PublisherDonations",
    "E26_BookSwapBoxes",
    "E27_DisasterRecoveryTeams",
    "E28_AccessibilityCollections",
    "E29_MembershipDesks"
};

} // namespace

void Registry::build() {
    roles_.clear();
    roles_.reserve(NUM_ROLES);

    for (int32_t f = 0; f < NUM_ROLE_FAMILIES; ++f) {
        for (int32_t q = 0; q < ROLES_PER_FAMILY; ++q) {
            int32_t rid = f * ROLES_PER_FAMILY + q;
            RoleDef r;
            r.role_id = rid;
            r.family_id = f;
            char code_buf[24];
            std::snprintf(code_buf, sizeof(code_buf), "ROLE_%03d", rid);
            r.code = code_buf;
            r.name = std::string(TIER_QUALIFIERS[static_cast<size_t>(q)]) + "_" +
                     FAMILY_NAMES[static_cast<size_t>(f)];
            char jd_buf[160];
            std::snprintf(
                jd_buf,
                sizeof(jd_buf),
                "Stoa %s (%s) synthetic duty #%03d: manage hold-queue, copy-wear, and catalog sync",
                FAMILY_NAMES[static_cast<size_t>(f)],
                TIER_QUALIFIERS[static_cast<size_t>(q)],
                rid);
            r.jobdesk = jd_buf;
            r.auth_scope = (q >= 10) ? "federation_wide" : ((q >= 5) ? "cluster_local" : "desk_only");
            r.allowed_action = (f % 3 == 0) ? "issue_and_queue"
                             : ((f % 3 == 1) ? "sync_and_audit" : "repair_and_courier");
            roles_.push_back(r);
        }
    }

    ecosystems_.clear();
    ecosystems_.reserve(NUM_ECOSYSTEMS);
    for (int32_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        EcoDef eco;
        eco.eco_id = e;
        char ecode[16];
        std::snprintf(ecode, sizeof(ecode), "ECO_%02d", e);
        eco.code = ecode;
        eco.name = ECO_NAMES[static_cast<size_t>(e)];

        // Distinct structural profiles across the 30 ecosystems
        eco.base_capacity = 0.65 + 0.025 * static_cast<double>((e * 7) % 29);
        eco.base_wear_rate = 0.015 + 0.0028 * static_cast<double>((e * 5 + 3) % 23);
        eco.zipf_alpha_offset = -0.25 + 0.03 * static_cast<double>((e * 11) % 19);
        eco.base_drift_rate = 0.010 + 0.0022 * static_cast<double>((e * 13 + 1) % 21);
        eco.interlib_bias = 0.12 + 0.018 * static_cast<double>((e * 3 + 2) % 25);
        eco.benchmark_filled_target = 0.55 + 0.014 * static_cast<double>((e * 9 + 4) % 27);
        eco.primary_metric = (e % 4 == 0) ? "filled_ratio"
                           : ((e % 4 == 1) ? "wait_mean"
                           : ((e % 4 == 2) ? "damage_loss_ratio" : "phantom_hold_ratio"));
        ecosystems_.push_back(eco);
    }

    entities_.clear();
    entities_.reserve(NUM_ENTITIES);
    // 1020 entities, 34 per ecosystem, using all 330 roles >= 3 times each:
    // First 990 entities cover 330 roles x 3; remaining 30 entities cycle roles 0..29.
    for (int32_t id = 0; id < NUM_ENTITIES; ++id) {
        EntityDef ent;
        ent.entity_id = id;
        char ebuf[16];
        std::snprintf(ebuf, sizeof(ebuf), "ENT_%04d", id);
        ent.code = ebuf;
        ent.eco_id = id / ENTITIES_PER_ECO;
        ent.role_id = id % NUM_ROLES;
        ent.capacity_weight = 0.75 + 0.05 * static_cast<double>(id % 11);
        ent.wear_sensitivity = 0.80 + 0.04 * static_cast<double>((id * 3) % 13);
        ent.catalog_reliability = 0.85 + 0.01 * static_cast<double>((id * 7) % 15);
        ent.tier_affinity = (id * 5 + ent.eco_id) % NUM_TITLE_TIERS;
        entities_.push_back(ent);
    }
}

RegistryAudit Registry::audit() const {
    RegistryAudit res;
    res.total_entities = static_cast<int32_t>(entities_.size());
    res.total_roles = static_cast<int32_t>(roles_.size());
    res.total_ecosystems = static_cast<int32_t>(ecosystems_.size());

    std::array<int32_t, NUM_ROLES> role_counts{};
    std::array<int32_t, NUM_ECOSYSTEMS> eco_counts{};
    for (const auto& ent : entities_) {
        if (ent.role_id >= 0 && ent.role_id < NUM_ROLES) {
            role_counts[static_cast<size_t>(ent.role_id)]++;
        }
        if (ent.eco_id >= 0 && ent.eco_id < NUM_ECOSYSTEMS) {
            eco_counts[static_cast<size_t>(ent.eco_id)]++;
        }
    }

    int32_t min_r = NUM_ENTITIES;
    int32_t unused = 0;
    for (int32_t c : role_counts) {
        if (c == 0) ++unused;
        if (c < min_r) min_r = c;
    }
    res.unused_roles = unused;
    res.min_role_count = min_r;

    int32_t min_e = NUM_ENTITIES;
    int32_t max_e = 0;
    for (int32_t c : eco_counts) {
        if (c < min_e) min_e = c;
        if (c > max_e) max_e = c;
    }
    res.min_eco_entities = min_e;
    res.max_eco_entities = max_e;

    std::unordered_set<std::string> seen_jd;
    int32_t dups = 0;
    for (const auto& r : roles_) {
        if (!seen_jd.insert(r.jobdesk).second) {
            ++dups;
        }
    }
    res.duplicate_jobdesks = dups;

    res.ok = (res.total_entities == NUM_ENTITIES) &&
             (res.total_roles == NUM_ROLES) &&
             (res.total_ecosystems == NUM_ECOSYSTEMS) &&
             (res.unused_roles == 0) &&
             (res.min_role_count >= 3) &&
             (res.min_eco_entities == ENTITIES_PER_ECO) &&
             (res.max_eco_entities == ENTITIES_PER_ECO) &&
             (res.duplicate_jobdesks == 0);
    return res;
}

} // namespace stoa
