#include "registry.hpp"

#include <cstdio>

namespace zunft {

namespace {

const std::array<const char*, NUM_ECOSYSTEMS> kEcoNames = {{
    "StoneWorks", "TimberWorks", "TextileRooms", "ArchiveLabs",
    "QuarryYards", "SawMills", "DyeHouses", "LimeKilns",
    "GlassKilns", "MetalForges", "MosaicStudios", "PaintingLabs",
    "BookBinderies", "SurveyTeams", "ScaffoldCrews", "MasterWorkshops",
    "ApprenticeSchools", "GuildHalls", "ReplicaShops", "SalvageYards",
    "ClimateVaults", "ConditionSurveys", "DonorFunds", "PermitOffices",
    "VisitorSites", "SpecialistRegistries", "TransportCarts", "ToolSmiths",
    "MaterialRegistries", "EmergencyShoring"
}};

const std::array<const char*, NUM_ECOSYSTEMS> kEcoCategories = {{
    "workshop", "workshop", "workshop", "workshop",
    "supplier", "supplier", "supplier", "supplier",
    "supplier", "supplier", "workshop", "workshop",
    "workshop", "survey", "shoring", "guild_master",
    "guild_apprentice", "guild_hall", "workshop", "salvage",
    "vault", "survey", "finance", "permit",
    "site", "registry", "logistics", "tooling",
    "registry", "shoring"
}};

const std::array<const char*, NUM_FAMILIES> kRoleFamilies = {{
    "MasterMason", "TimberJoiner", "TextileConservator", "ArchivistRestorer",
    "QuarryExtractor", "SawyerPlanner", "NaturalDyer", "LimeBurner",
    "StainedGlassArtisan", "WroughtIronSmith", "MosaicTessera", "PigmentChemist",
    "ParchmentBinder", "PhotogrammetrySurveyor", "ScaffoldRigger", "GuildInstructor",
    "ApprenticeFellow", "SalvageAssessor", "ClimateCustodian", "DonorSteward",
    "PermitInspector", "ShoringEngineer"
}};

} // namespace

const char* pair_relation_name(PairRelation rel) {
    switch (rel) {
        case PairRelation::NoProcessRoute: return "no_process_route";
        case PairRelation::SharedSupplier: return "shared_supplier";
        case PairRelation::SkillLineage: return "skill_lineage";
        case PairRelation::RestorationDependency: return "restoration_dependency";
        case PairRelation::GuildLink: return "guild_link";
        case PairRelation::PermitConflict: return "permit_conflict";
    }
    return "no_process_route";
}

Registry Registry::build() {
    Registry reg;
    reg.roles.reserve(NUM_ROLES);
    reg.ecosystems.reserve(NUM_ECOSYSTEMS);
    reg.entities.reserve(NUM_ENTITIES);

    for (std::size_t f = 0; f < NUM_FAMILIES; ++f) {
        for (std::size_t r = 0; r < ROLES_PER_FAMILY; ++r) {
            const std::size_t id = f * ROLES_PER_FAMILY + r;
            char code[32];
            std::snprintf(code, sizeof(code), "ROLE_%03zu", id);
            Role role;
            role.id = id;
            role.code = code;
            role.family = kRoleFamilies[f];
            role.name = std::string(kRoleFamilies[f]) + "_Tier" + std::to_string(r + 1);
            role.jobdesk = "Execute " + role.family + " restoration task tier " + std::to_string(r + 1);
            role.authorization = (r >= 10) ? "master_signoff" : ((r >= 5) ? "journeyman_exec" : "apprentice_assist");
            role.primary_action = (f < 4 || f == 10 || f == 11 || f == 12) ? "restore_site"
                                  : ((f < 10) ? "supply_material" : "transfer_skill_or_permit");
            reg.roles.push_back(std::move(role));
        }
    }

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        Ecosystem eco;
        eco.id = e;
        eco.name = kEcoNames[e];
        eco.cluster_id = e % NUM_GUILD_CLUSTERS;
        eco.category = kEcoCategories[e];
        reg.ecosystems.push_back(std::move(eco));
    }

    for (std::size_t i = 0; i < NUM_ECOSYSTEMS; ++i) {
        for (std::size_t j = 0; j < NUM_ECOSYSTEMS; ++j) {
            reg.eco_graph[i][j] = PairRelation::NoProcessRoute;
        }
    }

    // Explicit process topology:
    // Suppliers (4..9) -> MaterialRegistries(28)/TransportCarts(26) -> Workshops(0..3,10..12,18)
    // Workshops <-> VisitorSites(24)/ConditionSurveys(21)/SurveyTeams(13)/ScaffoldCrews(14)/EmergencyShoring(29)
    // MasterWorkshops(15)/ApprenticeSchools(16)/GuildHalls(17)/SpecialistRegistries(25) -> SkillLineage
    // DonorFunds(22)/PermitOffices(23) -> PermitConflict / RestorationDependency
    for (std::size_t i = 0; i < NUM_ECOSYSTEMS; ++i) {
        for (std::size_t j = 0; j < NUM_ECOSYSTEMS; ++j) {
            if (i == j) {
                reg.eco_graph[i][j] = PairRelation::GuildLink;
                continue;
            }
            const std::string& ci = reg.ecosystems[i].category;
            const std::string& cj = reg.ecosystems[j].category;
            if ((ci == "supplier" && (cj == "workshop" || cj == "registry" || cj == "logistics")) ||
                (ci == "registry" && cj == "workshop") ||
                (ci == "logistics" && cj == "workshop") ||
                (ci == "salvage" && cj == "workshop")) {
                reg.eco_graph[i][j] = PairRelation::SharedSupplier;
            } else if ((ci == "guild_master" || ci == "guild_apprentice" || ci == "guild_hall") &&
                       (cj == "workshop" || cj == "guild_apprentice" || cj == "guild_master" || cj == "guild_hall")) {
                reg.eco_graph[i][j] = PairRelation::SkillLineage;
            } else if ((ci == "workshop" || ci == "shoring" || ci == "survey" || ci == "vault") &&
                       (cj == "site" || cj == "workshop" || cj == "shoring")) {
                reg.eco_graph[i][j] = PairRelation::RestorationDependency;
            } else if (ci == "permit" || cj == "permit" || ci == "finance" || cj == "finance") {
                reg.eco_graph[i][j] = PairRelation::PermitConflict;
            } else if (reg.ecosystems[i].cluster_id == reg.ecosystems[j].cluster_id) {
                reg.eco_graph[i][j] = PairRelation::GuildLink;
            }
        }
    }

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        for (std::size_t j = 0; j < NUM_ECOSYSTEMS; ++j) {
            if (e != j && reg.eco_graph[e][j] != PairRelation::NoProcessRoute) {
                reg.ecosystems[e].neighbors.push_back(j);
            }
        }
    }

    for (std::size_t idx = 0; idx < NUM_ENTITIES; ++idx) {
        const std::size_t eco_id = idx / ENTITIES_PER_ECO;
        const std::size_t role_id = idx % NUM_ROLES;
        char code[32];
        std::snprintf(code, sizeof(code), "ENT_%04zu", idx);
        Entity ent;
        ent.id = idx;
        ent.code = code;
        ent.role_id = role_id;
        ent.ecosystem_id = eco_id;
        ent.cluster_id = reg.ecosystems[eco_id].cluster_id;
        ent.skill_affinity = 0.45 + 0.05 * static_cast<double>((idx * 7) % 11);
        ent.material_efficiency = 0.50 + 0.04 * static_cast<double>((idx * 5) % 12);
        ent.heritage_sensitivity = 0.35 + 0.06 * static_cast<double>((idx * 3) % 10);
        reg.entities.push_back(std::move(ent));
    }

    return reg;
}

} // namespace zunft
