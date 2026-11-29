package main

import "fmt"

var ecoCohortNames = [NEcos][EntitiesPerEco]string{
	// E0: MANGROVE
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
	// E1: SEAGRASS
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
	// E2: CORAL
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
	// E3: COASTAL_FOREST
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
}

func cohortName(eco, idxInEco int) string {
	return ecoCohortNames[eco][idxInEco]
}

func cohortJobdesk(eco, idxInEco, roleID int) string {
	return fmt.Sprintf("%s (%s) di %s: %s", ecoCohortNames[eco][idxInEco], Roles[roleID].Code, Ecosystems[eco].Code, Roles[roleID].Jobdesk)
}
