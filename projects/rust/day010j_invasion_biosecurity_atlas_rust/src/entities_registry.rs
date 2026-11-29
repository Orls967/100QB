//! Registry of 192 entity-cohorts: 128 exact baseline entities from day010i + 64 new cohorts (16/ecosystem).

use crate::config::{
    BASE_ENTITIES_PER_ECO, ECOSYSTEMS, ENTITIES_PER_ECO, EXTRA_PER_ECO, N_ECOS, N_ENTITIES, ROLES,
    ROLE_APEX_PREDATOR, ROLE_DECOMPOSER, ROLE_DETRITIVORE, ROLE_ECOSYSTEM_ENGINEER,
    ROLE_FILTER_FEEDER, ROLE_GRAZER, ROLE_HABITAT_BUILDER, ROLE_MESOPREDATOR,
    ROLE_NUTRIENT_TRANSPORT, ROLE_OMNIVORE, ROLE_PLANKTIVORE, ROLE_POLLINATOR, ROLE_PREDATOR,
    ROLE_PREY, ROLE_PRODUCER, ROLE_SEED_DISPERSER,
};
use std::sync::OnceLock;

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum EntityStatus {
    Native,
    Introduced,
}

impl EntityStatus {
    pub fn as_str(&self) -> &'static str {
        match self {
            EntityStatus::Native => "native",
            EntityStatus::Introduced => "introduced",
        }
    }
}

#[derive(Clone)]
pub struct EntitySpec10j {
    pub id: usize,
    pub code: String,
    pub role_id: usize,
    pub home_eco: usize,
    pub status: EntityStatus,
    pub is_baseline_10i: bool,
    pub init_biomass_fp: i64,
    pub vulnerability_fp: i64,
    pub detection_rate_fp: i64,
    pub jobdesk: String,
}

const BASE_ROLE_TEMPLATES: [[usize; BASE_ENTITIES_PER_ECO]; N_ECOS] = [
    [
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_POLLINATOR,
        ROLE_POLLINATOR,
        ROLE_SEED_DISPERSER,
        ROLE_SEED_DISPERSER,
        ROLE_SEED_DISPERSER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_FILTER_FEEDER,
        ROLE_FILTER_FEEDER,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_OMNIVORE,
        ROLE_OMNIVORE,
        ROLE_MESOPREDATOR,
        ROLE_PREDATOR,
        ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER,
        ROLE_NUTRIENT_TRANSPORT,
    ],
    [
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_FILTER_FEEDER,
        ROLE_FILTER_FEEDER,
        ROLE_FILTER_FEEDER,
        ROLE_PLANKTIVORE,
        ROLE_PLANKTIVORE,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_OMNIVORE,
        ROLE_OMNIVORE,
        ROLE_MESOPREDATOR,
        ROLE_PREDATOR,
        ROLE_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER,
        ROLE_NUTRIENT_TRANSPORT,
    ],
    [
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_FILTER_FEEDER,
        ROLE_FILTER_FEEDER,
        ROLE_FILTER_FEEDER,
        ROLE_PLANKTIVORE,
        ROLE_PLANKTIVORE,
        ROLE_PLANKTIVORE,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_OMNIVORE,
        ROLE_OMNIVORE,
        ROLE_MESOPREDATOR,
        ROLE_MESOPREDATOR,
        ROLE_PREDATOR,
        ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER,
        ROLE_NUTRIENT_TRANSPORT,
    ],
    [
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_HABITAT_BUILDER,
        ROLE_POLLINATOR,
        ROLE_POLLINATOR,
        ROLE_POLLINATOR,
        ROLE_SEED_DISPERSER,
        ROLE_SEED_DISPERSER,
        ROLE_SEED_DISPERSER,
        ROLE_GRAZER,
        ROLE_GRAZER,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DETRITIVORE,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_DECOMPOSER,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_PREY,
        ROLE_OMNIVORE,
        ROLE_OMNIVORE,
        ROLE_MESOPREDATOR,
        ROLE_PREDATOR,
        ROLE_APEX_PREDATOR,
        ROLE_ECOSYSTEM_ENGINEER,
        ROLE_NUTRIENT_TRANSPORT,
    ],
];

const BASE_COHORT_NAMES: [[&str; BASE_ENTITIES_PER_ECO]; N_ECOS] = [
    [
        "Rhizophora_Apiculata_Stand",
        "Avicennia_Marina_Fringe",
        "Bruguiera_Gymnorrhiza_Zone",
        "Sonneratia_Alba_Pioneer",
        "Prop_Root_Matrix_West",
        "Prop_Root_Matrix_East",
        "Pneumatophore_Belt_South",
        "Mangrove_Sunbird_Pollinator",
        "Nectar_Bat_Pollinator",
        "Tidal_Propagule_Drifter_A",
        "Tidal_Propagule_Drifter_B",
        "Estuary_Fruit_Bat_Disperser",
        "Sesarmid_Leaf_Grazer",
        "Mud_Whelk_Algal_Grazer",
        "Mangrove_Oyster_Bed",
        "Barnacle_Root_Filter",
        "Fiddler_Crab_Detritivore",
        "Telescopium_Snail",
        "Polychaete_Mud_Detritivore",
        "Estuarine_Fungi_Decomposer",
        "Sulfate_Bacteria_Guild",
        "Cellulose_Microbe_Guild",
        "Juvenile_Mullet_Prey",
        "Glassfish_Shoal_Prey",
        "Mudskipper_WaTor_Prey",
        "Archerfish_Omnivore",
        "Mud_Crab_Scylla_Omnivore",
        "Mangrove_Snapper_Meso",
        "Estuarine_Shark_WaTor_Pred",
        "Saltwater_Crocodile_Apex",
        "Burrowing_Thalassina_Eng",
        "Tidal_Prawn_Nutrient_Trans",
    ],
    [
        "Thalassia_Hemprichii_Bed",
        "Enhalus_Acoroides_Meadow",
        "Cymodocea_Rotundata_Patch",
        "Halodule_Uninervis_Edge",
        "Epiphytic_Microalgae_Pool",
        "Seagrass_Rhizome_Mat_North",
        "Seagrass_Rhizome_Mat_South",
        "Green_Turtle_Grazer",
        "Dugong_Meadow_Grazer",
        "Rabbitfish_Siganus_Grazer",
        "Sea_Urchin_Tripneustes",
        "Pinna_Pen_Shell_Filter",
        "Ascidian_Tunicata_Filter",
        "Sponge_Meadow_Filter",
        "Silverside_Planktivore",
        "Anchovy_Meadow_Planktivore",
        "Sea_Cucumber_Holothuria",
        "Amphipod_Leaf_Detritivore",
        "Rhizosphere_Decomposer",
        "Marine_Bacillus_Decomposer",
        "Benthic_Anaerobe_Decomposer",
        "Cardinalfish_WaTor_Prey",
        "Pipefish_Canopy_Prey",
        "Seahorse_Shoal_Prey",
        "Juvenile_Emperor_Prey",
        "Blue_Swimmer_Crab_Omnivore",
        "Pufferfish_Meadow_Omnivore",
        "Barracuda_Juvenile_Meso",
        "Blacktip_Shark_WaTor_Pred",
        "Tiger_Grouper_Predator",
        "Callianassa_Ghost_Shrimp_Eng",
        "Migratory_Mullet_Nutrient_Trans",
    ],
    [
        "Turf_Algae_Guild",
        "Crustose_Coralline_Algae",
        "Zooxanthellae_Symbiont_Pool",
        "Acropora_Table_Builder",
        "Porites_Massive_Builder",
        "Montipora_Plate_Builder",
        "Pocillopora_Branch_Builder",
        "Parrotfish_Scarus_Grazer",
        "Surgeonfish_Acanthurus",
        "Diadema_Urchin_Grazer",
        "Tridacna_Giant_Clam",
        "Xestospongia_Barrel_Sponge",
        "Crinoid_Feather_Filter",
        "Chromis_Reef_Planktivore",
        "Anthias_Wall_Planktivore",
        "Fusilier_School_Planktivore",
        "Bristleworm_Reef_Detritivore",
        "Hermit_Crab_Detritivore",
        "Reef_Microbial_Decomposer",
        "Biofilm_Mineralizer",
        "Damselfish_WaTor_Prey",
        "Wrasse_Small_Prey",
        "Blenny_Crevice_Prey",
        "Goby_Symbiont_Prey",
        "Butterflyfish_Omnivore",
        "Triggerfish_Reef_Omnivore",
        "Coral_Trout_Mesopredator",
        "Moray_Eel_Mesopredator",
        "Reef_Shark_WaTor_Pred",
        "Grey_Reef_Apex_Predator",
        "Bioeroding_Cliona_Eng",
        "Snapper_Spawning_Nutrient_Trans",
    ],
    [
        "Casuarina_Coastal_Canopy",
        "Terminalia_Catappa_Stand",
        "Pandanus_Tectorius_Belt",
        "Hibiscus_Tiliaceus_Thicket",
        "Understory_Fern_Guild",
        "Dipterocarp_Ridge_Builder",
        "Banyan_Ficus_Structure",
        "Barringtonia_Barrier_Stand",
        "Carpenter_Bee_Pollinator",
        "Hawkmoth_Nocturnal_Poll",
        "Flying_Fox_Pteropus_Poll",
        "Hornbill_Seed_Disperser",
        "Imperial_Pigeon_Disperser",
        "Civet_Coastal_Disperser",
        "Leaf_Beetle_Grazer",
        "Coastal_Deer_Browser",
        "Millipede_Litter_Detritivore",
        "Termite_Wood_Detritivore",
        "Isopod_Humus_Detritivore",
        "Basidiomycete_Fungi_Dec",
        "Actinomycete_Soil_Dec",
        "Nitrogen_Fixing_Rhizobia",
        "Skink_Understory_Prey",
        "Forest_Frog_WaTor_Prey",
        "Sunbird_Insect_Prey",
        "Macaque_Coastal_Omnivore",
        "Wild_Boar_Omnivore",
        "Monitor_Lizard_Meso",
        "Sea_Eagle_WaTor_Pred",
        "Clouded_Leopard_Apex",
        "Land_Crab_Burrow_Eng",
        "Swallow_Guano_Nutrient_Trans",
    ],
];

// 16 extra cohorts per ecosystem (12 native sentinel/support + 4 introduced invasive cohorts)
const EXTRA_SPECS: [[(&str, usize, bool); EXTRA_PER_ECO]; N_ECOS] = [
    // E0: MANGROVE
    [
        ("Nypa_Fruticans_Palm", ROLE_PRODUCER, false),
        ("Ceriops_Tagal_Nursery", ROLE_HABITAT_BUILDER, false),
        ("Estuarine_Midge_Pollinator", ROLE_POLLINATOR, false),
        ("Mud_Skipper_Juvenile_Prey", ROLE_PREY, false),
        ("Mangrove_Wrasse_Meso", ROLE_MESOPREDATOR, false),
        ("Estuarine_Bivalve_Filter", ROLE_FILTER_FEEDER, false),
        ("Tidal_Leaf_Shredder", ROLE_DETRITIVORE, false),
        ("Silt_Stabilizer_Reed", ROLE_ECOSYSTEM_ENGINEER, false),
        ("Estuary_Heron_Predator", ROLE_PREDATOR, false),
        ("Brackish_Nitrate_Bacteria", ROLE_DECOMPOSER, false),
        ("Estuary_Anchovy_Planktivore", ROLE_PLANKTIVORE, false),
        ("Coastal_Crab_Larvae_Trans", ROLE_NUTRIENT_TRANSPORT, false),
        ("Inv_Nipa_Vine_Smotherer", ROLE_PRODUCER, true),
        ("Inv_Propagule_Borer_Grazer", ROLE_GRAZER, true),
        ("Inv_Tilapia_Estuary_Omnivore", ROLE_OMNIVORE, true),
        ("Inv_Estuary_Mussel_Fouler", ROLE_FILTER_FEEDER, true),
    ],
    // E1: SEAGRASS
    [
        ("Syringodium_Isoetifolium_Bed", ROLE_PRODUCER, false),
        ("Halophila_Ovalis_Pioneer", ROLE_PRODUCER, false),
        ("Seagrass_Blenny_Prey", ROLE_PREY, false),
        ("Meadow_Snapper_Meso", ROLE_MESOPREDATOR, false),
        ("Sand_Dollar_Detritivore", ROLE_DETRITIVORE, false),
        ("Benthic_Clam_Filter", ROLE_FILTER_FEEDER, false),
        ("Meadow_Sulfate_Decomposer", ROLE_DECOMPOSER, false),
        ("Seagrass_Seed_Drifter", ROLE_SEED_DISPERSER, false),
        ("Lugworm_Sediment_Eng", ROLE_ECOSYSTEM_ENGINEER, false),
        ("Meadow_Grouper_Predator", ROLE_PREDATOR, false),
        ("Siganus_Juvenile_Grazer", ROLE_GRAZER, false),
        ("Pelagic_Sprat_Planktivore", ROLE_PLANKTIVORE, false),
        ("Inv_Halophila_Stipulacea_Comp", ROLE_PRODUCER, true),
        ("Inv_Sargassum_Mat_Smotherer", ROLE_PRODUCER, true),
        ("Inv_Crown_Urchin_Grazer", ROLE_GRAZER, true),
        ("Inv_Lionfish_Meadow_Predator", ROLE_PREDATOR, true),
    ],
    // E2: CORAL
    [
        ("Stylophora_Branch_Builder", ROLE_HABITAT_BUILDER, false),
        ("Seriatopora_Nest_Builder", ROLE_HABITAT_BUILDER, false),
        ("Anthias_Reef_Prey", ROLE_PREY, false),
        ("Cleaner_Wrasse_Prey", ROLE_PREY, false),
        ("Reef_Trevally_Meso", ROLE_MESOPREDATOR, false),
        ("Reef_Sponge_Filter", ROLE_FILTER_FEEDER, false),
        ("Coral_Sand_Detritivore", ROLE_DETRITIVORE, false),
        ("Reef_Nitrifier_Decomposer", ROLE_DECOMPOSER, false),
        ("Sea_Fan_Engineer", ROLE_ECOSYSTEM_ENGINEER, false),
        ("Reef_Snapper_Predator", ROLE_PREDATOR, false),
        ("Rabbitfish_Reef_Grazer", ROLE_GRAZER, false),
        ("Reef_Sardine_Planktivore", ROLE_PLANKTIVORE, false),
        ("Inv_Acanthaster_Crown_Grazer", ROLE_GRAZER, true),
        ("Inv_Pterois_Lionfish_Predator", ROLE_PREDATOR, true),
        ("Inv_Dictyota_Algae_Competitor", ROLE_PRODUCER, true),
        ("Inv_Tubastraea_Cup_Fouler", ROLE_FILTER_FEEDER, true),
    ],
    // E3: COASTAL_FOREST
    [
        ("Calophyllum_Inophyllum_Canopy", ROLE_HABITAT_BUILDER, false),
        ("Scaevola_Taccada_Dune_Prod", ROLE_PRODUCER, false),
        ("Coastal_Pigeon_Disperser", ROLE_SEED_DISPERSER, false),
        ("Dune_Beetle_Pollinator", ROLE_POLLINATOR, false),
        ("Forest_Gecko_Prey", ROLE_PREY, false),
        ("Coastal_Civet_Meso", ROLE_MESOPREDATOR, false),
        ("Litter_Earthworm_Detritivore", ROLE_DETRITIVORE, false),
        ("Mycorrhizal_Fungi_Decomposer", ROLE_DECOMPOSER, false),
        ("Dune_Root_Stabilizer_Eng", ROLE_ECOSYSTEM_ENGINEER, false),
        ("Forest_Owl_Predator", ROLE_PREDATOR, false),
        ("Coastal_Caterpillar_Grazer", ROLE_GRAZER, false),
        ("Fruit_Bat_Nutrient_Trans", ROLE_NUTRIENT_TRANSPORT, false),
        ("Inv_Lantana_Camara_Thicket", ROLE_PRODUCER, true),
        ("Inv_Bark_Beetle_Pest_Grazer", ROLE_GRAZER, true),
        ("Inv_Black_Rat_Omnivore", ROLE_OMNIVORE, true),
        ("Inv_Feral_Cat_Mesopredator", ROLE_MESOPREDATOR, true),
    ],
];

pub fn entities_10j() -> &'static Vec<EntitySpec10j> {
    static CACHE: OnceLock<Vec<EntitySpec10j>> = OnceLock::new();
    CACHE.get_or_init(|| {
        let mut out = Vec::with_capacity(N_ENTITIES);
        // 1. Exact 128 baseline entities from day010i (ENT_000..ENT_127)
        for e in 0..N_ECOS {
            for k in 0..BASE_ENTITIES_PER_ECO {
                let id = e * BASE_ENTITIES_PER_ECO + k;
                let r = BASE_ROLE_TEMPLATES[e][k];
                let name = BASE_COHORT_NAMES[e][k];
                let mut seq = 0usize;
                for prev in 0..=k {
                    if BASE_ROLE_TEMPLATES[e][prev] == r {
                        seq += 1;
                    }
                }
                let base_bio = match r {
                    ROLE_PRODUCER | ROLE_HABITAT_BUILDER => 110_000 + (seq as i64) * 5_000,
                    ROLE_DECOMPOSER | ROLE_DETRITIVORE | ROLE_GRAZER | ROLE_FILTER_FEEDER
                    | ROLE_PLANKTIVORE => 55_000 + (seq as i64) * 3_000,
                    ROLE_PREY => 68_000 + (seq as i64) * 3_500,
                    ROLE_PREDATOR | ROLE_APEX_PREDATOR | ROLE_MESOPREDATOR => {
                        28_000 + (seq as i64) * 2_000
                    }
                    _ => 42_000 + (seq as i64) * 2_500,
                };
                let vuln = 3500 + ((id as i64 * 173) % 3500);
                let det_r = 4500 + ((id as i64 * 197) % 3500);
                out.push(EntitySpec10j {
                    id,
                    code: format!("ENT_{id:03}_{name}"),
                    role_id: r,
                    home_eco: e,
                    status: EntityStatus::Native,
                    is_baseline_10i: true,
                    init_biomass_fp: base_bio,
                    vulnerability_fp: vuln,
                    detection_rate_fp: det_r,
                    jobdesk: format!(
                        "{} ({}) di {}: {}",
                        name, ROLES[r].code, ECOSYSTEMS[e].code, ROLES[r].jobdesk
                    ),
                });
            }
        }
        // 2. 64 new entities (ENT_128..ENT_191): 16 per ecosystem (12 native + 4 introduced)
        for e in 0..N_ECOS {
            for k in 0..EXTRA_PER_ECO {
                let id = 128 + e * EXTRA_PER_ECO + k;
                let (name, r, is_intro) = EXTRA_SPECS[e][k];
                let status = if is_intro {
                    EntityStatus::Introduced
                } else {
                    EntityStatus::Native
                };
                let base_bio = if is_intro {
                    0
                } else {
                    46_000 + ((k as i64) * 2_000)
                };
                let vuln = if is_intro {
                    4000
                } else {
                    4200 + ((id as i64 * 131) % 3200)
                };
                let det_r = if is_intro {
                    4800 + ((k as i64 % 4) * 600)
                } else {
                    6000
                };
                out.push(EntitySpec10j {
                    id,
                    code: format!("ENT_{id:03}_{name}"),
                    role_id: r,
                    home_eco: e,
                    status,
                    is_baseline_10i: false,
                    init_biomass_fp: base_bio,
                    vulnerability_fp: vuln,
                    detection_rate_fp: det_r,
                    jobdesk: format!(
                        "{} ({}, {}) di {}: {}",
                        name,
                        ROLES[r].code,
                        status.as_str(),
                        ECOSYSTEMS[e].code,
                        ROLES[r].jobdesk
                    ),
                });
            }
        }
        let _ = ENTITIES_PER_ECO;
        out
    })
}
