#include "config.hpp"
#include <cstdio>

namespace nawasagara {

namespace {
constexpr std::array<std::array<int, ENTITIES_PER_ECO>, N_ECOS> ECO_ROLE_TEMPLATES{{
    {
        ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER,
        ROLE_POLLINATOR, ROLE_POLLINATOR,
        ROLE_SEED_DISPERSER, ROLE_SEED_DISPERSER, ROLE_SEED_DISPERSER,
        ROLE_GRAZER, ROLE_GRAZER,
        ROLE_FILTER_FEEDER, ROLE_FILTER_FEEDER,
        ROLE_DETRITIVORE, ROLE_DETRITIVORE, ROLE_DETRITIVORE,
        ROLE_DECOMPOSER, ROLE_DECOMPOSER, ROLE_DECOMPOSER,
        ROLE_PREY, ROLE_PREY, ROLE_PREY,
        ROLE_OMNIVORE, ROLE_OMNIVORE,
        ROLE_MESOPREDATOR, ROLE_PREDATOR, ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER, ROLE_NUTRIENT_TRANSPORT,
    },
    {
        ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER,
        ROLE_GRAZER, ROLE_GRAZER, ROLE_GRAZER, ROLE_GRAZER,
        ROLE_FILTER_FEEDER, ROLE_FILTER_FEEDER, ROLE_FILTER_FEEDER,
        ROLE_PLANKTIVORE, ROLE_PLANKTIVORE,
        ROLE_DETRITIVORE, ROLE_DETRITIVORE,
        ROLE_DECOMPOSER, ROLE_DECOMPOSER, ROLE_DECOMPOSER,
        ROLE_PREY, ROLE_PREY, ROLE_PREY, ROLE_PREY,
        ROLE_OMNIVORE, ROLE_OMNIVORE,
        ROLE_MESOPREDATOR, ROLE_PREDATOR, ROLE_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER, ROLE_NUTRIENT_TRANSPORT,
    },
    {
        ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER,
        ROLE_GRAZER, ROLE_GRAZER, ROLE_GRAZER,
        ROLE_FILTER_FEEDER, ROLE_FILTER_FEEDER, ROLE_FILTER_FEEDER,
        ROLE_PLANKTIVORE, ROLE_PLANKTIVORE, ROLE_PLANKTIVORE,
        ROLE_DETRITIVORE, ROLE_DETRITIVORE,
        ROLE_DECOMPOSER, ROLE_DECOMPOSER,
        ROLE_PREY, ROLE_PREY, ROLE_PREY, ROLE_PREY,
        ROLE_OMNIVORE, ROLE_OMNIVORE,
        ROLE_MESOPREDATOR, ROLE_MESOPREDATOR,
        ROLE_PREDATOR, ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER, ROLE_NUTRIENT_TRANSPORT,
    },
    {
        ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER, ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER, ROLE_HABITAT_BUILDER,
        ROLE_POLLINATOR, ROLE_POLLINATOR, ROLE_POLLINATOR,
        ROLE_SEED_DISPERSER, ROLE_SEED_DISPERSER, ROLE_SEED_DISPERSER,
        ROLE_GRAZER, ROLE_GRAZER,
        ROLE_DETRITIVORE, ROLE_DETRITIVORE, ROLE_DETRITIVORE,
        ROLE_DECOMPOSER, ROLE_DECOMPOSER, ROLE_DECOMPOSER,
        ROLE_PREY, ROLE_PREY, ROLE_PREY,
        ROLE_OMNIVORE, ROLE_OMNIVORE,
        ROLE_MESOPREDATOR, ROLE_PREDATOR, ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER, ROLE_NUTRIENT_TRANSPORT,
    },
}};

const char* COHORT_NAMES[N_ECOS][ENTITIES_PER_ECO] = {
    {
        "Rhizophora_Apiculata_Stand", "Avicennia_Marina_Fringe", "Bruguiera_Gymnorrhiza_Zone", "Sonneratia_Alba_Pioneer",
        "Prop_Root_Matrix_West", "Prop_Root_Matrix_East", "Pneumatophore_Belt_South",
        "Mangrove_Sunbird_Pollinator", "Nectar_Bat_Pollinator",
        "Tidal_Propagule_Drifter_A", "Tidal_Propagule_Drifter_B", "Estuary_Fruit_Bat_Disperser",
        "Sesarmid_Leaf_Grazer", "Mud_Whelk_Algal_Grazer",
        "Mangrove_Oyster_Bed", "Barnacle_Root_Filter",
        "Fiddler_Crab_Detritivore", "Telescopium_Snail", "Polychaete_Mud_Detritivore",
        "Estuarine_Fungi_Decomposer", "Sulfate_Bacteria_Guild", "Cellulose_Microbe_Guild",
        "Juvenile_Mullet_Prey", "Glassfish_Shoal_Prey", "Mudskipper_WaTor_Prey",
        "Archerfish_Omnivore", "Mud_Crab_Scylla_Omnivore",
        "Mangrove_Snapper_Meso", "Estuarine_Shark_WaTor_Pred", "Saltwater_Crocodile_Apex",
        "Burrowing_Thalassina_Eng", "Tidal_Prawn_Nutrient_Trans",
    },
    {
        "Thalassia_Hemprichii_Bed", "Enhalus_Acoroides_Meadow", "Cymodocea_Rotundata_Patch", "Halodule_Uninervis_Edge", "Epiphytic_Microalgae_Pool",
        "Seagrass_Rhizome_Mat_North", "Seagrass_Rhizome_Mat_South",
        "Green_Turtle_Grazer", "Dugong_Meadow_Grazer", "Rabbitfish_Siganus_Grazer", "Sea_Urchin_Tripneustes",
        "Pinna_Pen_Shell_Filter", "Ascidian_Tunicata_Filter", "Sponge_Meadow_Filter",
        "Silverside_Planktivore", "Anchovy_Meadow_Planktivore",
        "Sea_Cucumber_Holothuria", "Amphipod_Leaf_Detritivore",
        "Rhizosphere_Decomposer", "Marine_Bacillus_Decomposer", "Benthic_Anaerobe_Decomposer",
        "Cardinalfish_WaTor_Prey", "Pipefish_Canopy_Prey", "Seahorse_Shoal_Prey", "Juvenile_Emperor_Prey",
        "Blue_Swimmer_Crab_Omnivore", "Pufferfish_Meadow_Omnivore",
        "Barracuda_Juvenile_Meso", "Blacktip_Shark_WaTor_Pred", "Tiger_Grouper_Predator",
        "Callianassa_Ghost_Shrimp_Eng", "Migratory_Mullet_Nutrient_Trans",
    },
    {
        "Turf_Algae_Guild", "Crustose_Coralline_Algae", "Zooxanthellae_Symbiont_Pool",
        "Acropora_Table_Builder", "Porites_Massive_Builder", "Montipora_Plate_Builder", "Pocillopora_Branch_Builder",
        "Parrotfish_Scarus_Grazer", "Surgeonfish_Acanthurus", "Diadema_Urchin_Grazer",
        "Tridacna_Giant_Clam", "Xestospongia_Barrel_Sponge", "Crinoid_Feather_Filter",
        "Chromis_Reef_Planktivore", "Anthias_Wall_Planktivore", "Fusilier_School_Planktivore",
        "Bristleworm_Reef_Detritivore", "Hermit_Crab_Detritivore",
        "Reef_Microbial_Decomposer", "Biofilm_Mineralizer",
        "Damselfish_WaTor_Prey", "Wrasse_Small_Prey", "Blenny_Crevice_Prey", "Goby_Symbiont_Prey",
        "Butterflyfish_Omnivore", "Triggerfish_Reef_Omnivore",
        "Coral_Trout_Mesopredator", "Moray_Eel_Mesopredator",
        "Reef_Shark_WaTor_Pred", "Grey_Reef_Apex_Predator",
        "Bioeroding_Cliona_Eng", "Snapper_Spawning_Nutrient_Trans",
    },
    {
        "Casuarina_Coastal_Canopy", "Terminalia_Catappa_Stand", "Pandanus_Tectorius_Belt", "Hibiscus_Tiliaceus_Thicket", "Understory_Fern_Guild",
        "Dipterocarp_Ridge_Builder", "Banyan_Ficus_Structure", "Barringtonia_Barrier_Stand",
        "Carpenter_Bee_Pollinator", "Hawkmoth_Nocturnal_Poll", "Flying_Fox_Pteropus_Poll",
        "Hornbill_Seed_Disperser", "Imperial_Pigeon_Disperser", "Civet_Coastal_Disperser",
        "Leaf_Beetle_Grazer", "Coastal_Deer_Browser",
        "Millipede_Litter_Detritivore", "Termite_Wood_Detritivore", "Isopod_Humus_Detritivore",
        "Basidiomycete_Fungi_Dec", "Actinomycete_Soil_Dec", "Nitrogen_Fixing_Rhizobia",
        "Skink_Understory_Prey", "Forest_Frog_WaTor_Prey", "Sunbird_Insect_Prey",
        "Macaque_Coastal_Omnivore", "Wild_Boar_Omnivore",
        "Monitor_Lizard_Meso", "Sea_Eagle_WaTor_Pred", "Clouded_Leopard_Apex",
        "Land_Crab_Burrow_Eng", "Swallow_Guano_Nutrient_Trans",
    },
};
} // namespace

const char* cohort_name(int eco, int idx_in_eco) {
    return COHORT_NAMES[eco][idx_in_eco];
}

const std::array<EntitySpec, N_ENTITIES>& entities() {
    static const std::array<EntitySpec, N_ENTITIES> data = []() {
        std::array<EntitySpec, N_ENTITIES> out{};
        const auto& ecos = ecosystems();
        const auto& rls = roles();
        int role_count[N_ECOS][N_ROLES]{};
        for (int e = 0; e < N_ECOS; ++e) {
            for (int k = 0; k < ENTITIES_PER_ECO; ++k) {
                int id = e * ENTITIES_PER_ECO + k;
                int r = ECO_ROLE_TEMPLATES[static_cast<size_t>(e)][static_cast<size_t>(k)];
                role_count[e][r]++;
                int seq = role_count[e][r];
                int64_t base_bio = 42000 + static_cast<int64_t>(seq * 2500);
                if (r == ROLE_PRODUCER || r == ROLE_HABITAT_BUILDER) {
                    base_bio = 110000 + static_cast<int64_t>(seq * 5000);
                } else if (r == ROLE_DECOMPOSER || r == ROLE_DETRITIVORE || r == ROLE_GRAZER || r == ROLE_FILTER_FEEDER || r == ROLE_PLANKTIVORE) {
                    base_bio = 55000 + static_cast<int64_t>(seq * 3000);
                } else if (r == ROLE_PREY) {
                    base_bio = 68000 + static_cast<int64_t>(seq * 3500);
                } else if (r == ROLE_PREDATOR || r == ROLE_APEX_PREDATOR || r == ROLE_MESOPREDATOR) {
                    base_bio = 28000 + static_cast<int64_t>(seq * 2000);
                }
                int64_t aff = 9000 + ((id * 313) % 2001);
                char code_buf[96];
                std::snprintf(code_buf, sizeof(code_buf), "ENT_%03d_%s", id, COHORT_NAMES[e][k]);
                std::string job = std::string(COHORT_NAMES[e][k]) + " (" + rls[static_cast<size_t>(r)].code + ") di " +
                                  ecos[static_cast<size_t>(e)].code + ": " + rls[static_cast<size_t>(r)].jobdesk;
                out[static_cast<size_t>(id)] = EntitySpec{id, code_buf, r, e, base_bio, aff, job};
            }
        }
        return out;
    }();
    return data;
}

} // namespace nawasagara
