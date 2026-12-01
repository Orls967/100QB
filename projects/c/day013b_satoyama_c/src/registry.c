#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const SyEcosystemSpec k_ecosystems[SY_NUM_ECOSYSTEMS] = {
    { 0, "E00", "BeachCoast",               SEASON_STRONG,   CAT_NATURE,  450, 520, 400, 110, 6200,  70000, 2200, 7200, "coastal_crowd_bp",      7400},
    { 1, "E01", "CoralReefDive",            SEASON_STRONG,   CAT_NATURE,  260, 320, 220,  80, 4200,  85000, 1800, 9200, "reef_load_bp",          8200},
    { 2, "E02", "MangroveTrail",            SEASON_MODERATE, CAT_NATURE,  290, 280, 260,  75, 4800,  55000, 2400, 8600, "mangrove_buffer_bp",    8000},
    { 3, "E03", "VolcanoTrek",              SEASON_STRONG,   CAT_NATURE,  310, 390, 280,  90, 4500,  95000, 1600, 8400, "trail_safety_bp",       7800},
    { 4, "E04", "MountainPeak",             SEASON_STRONG,   CAT_NATURE,  280, 360, 250,  85, 4400,  90000, 1700, 8500, "summit_quota_bp",       7900},
    { 5, "E05", "Waterfall",                SEASON_MODERATE, CAT_NATURE,  350, 380, 320,  95, 5800,  60000, 2500, 7000, "pool_erosion_bp",       7500},
    { 6, "E06", "CaveSystem",               SEASON_STEADY,   CAT_NATURE,  220, 260, 200,  70, 3900,  65000, 1500, 8900, "cave_microclimate_bp",  8300},
    { 7, "E07", "NationalPark",             SEASON_STRONG,   CAT_NATURE,  480, 540, 430, 130, 5200,  72000, 2800, 8700, "park_habitat_bp",       8100},
    { 8, "E08", "WildlifeSafari",           SEASON_MODERATE, CAT_NATURE,  300, 350, 270,  90, 4300,  78000, 2100, 9000, "safari_disturb_bp",     8400},
    { 9, "E09", "BirdSanctuary",            SEASON_MODERATE, CAT_NATURE,  240, 230, 210,  65, 3600,  50000, 2300, 9300, "sanctuary_quiet_bp",    8600},
    {10, "E10", "RiceTerraceTour",          SEASON_STRONG,   CAT_CULTURE, 360, 410, 330,  95, 5600,  62000, 2600, 7400, "terrace_footfall_bp",   7600},
    {11, "E11", "TeaEstateVisit",           SEASON_MODERATE, CAT_CULTURE, 330, 320, 310,  85, 6100,  52000, 2700, 6200, "tea_walk_flow_bp",      7700},
    {12, "E12", "CoffeeFarmTour",           SEASON_MODERATE, CAT_CULTURE, 310, 295, 290,  80, 6300,  48000, 2800, 5900, "coffee_tasting_bp",     7800},
    {13, "E13", "HistoricTemple",           SEASON_STRONG,   CAT_CULTURE, 410, 490, 360, 115, 5100,  68000, 2200, 8200, "temple_reverence_bp",   8000},
    {14, "E14", "OldTownHeritage",          SEASON_MODERATE, CAT_CULTURE, 440, 510, 390, 120, 6400,  64000, 2900, 7600, "oldtown_crowd_bp",      7400},
    {15, "E15", "MuseumDistrict",           SEASON_STEADY,   CAT_CULTURE, 420, 430, 400, 110, 6600,  54000, 3100, 5200, "gallery_pacing_bp",     8100},
    {16, "E16", "FestivalGrounds",          SEASON_STRONG,   CAT_CULTURE, 520, 640, 450, 150, 7200,  88000, 2000, 6800, "festival_surge_bp",     7000},
    {17, "E17", "CulinaryStreet",           SEASON_STEADY,   CAT_CULTURE, 470, 530, 440, 105, 7600,  46000, 3200, 5500, "street_turnover_bp",    7900},
    {18, "E18", "NightMarket",              SEASON_STEADY,   CAT_CULTURE, 490, 560, 460, 110, 7800,  50000, 3000, 5800, "nightmarket_flow_bp",   7600},
    {19, "E19", "ShoppingDistrict",         SEASON_STEADY,   CAT_CULTURE, 510, 550, 490, 125, 8100,  42000, 3400, 4800, "retail_density_bp",     7700},
    {20, "E20", "ThemePark",                SEASON_STRONG,   CAT_CULTURE, 560, 650, 500, 180, 7400,  74000, 2100, 5400, "ride_queue_eff_bp",     7500},
    {21, "E21", "CruisePort",               SEASON_STRONG,   CAT_HUB,     530, 580, 480, 160, 6800,  82000, 2500, 6600, "berth_disembark_bp",    7300},
    {22, "E22", "FerryHub",                 SEASON_MODERATE, CAT_HUB,     460, 470, 440, 130, 7100,  58000, 3300, 5600, "ferry_turnaround_bp",   7800},
    {23, "E23", "AirportGateway",           SEASON_STEADY,   CAT_HUB,     600, 590, 570, 190, 7900,  45000, 3600, 4400, "gate_throughput_bp",    8300},
    {24, "E24", "RailStation",              SEASON_STEADY,   CAT_HUB,     570, 540, 550, 160, 8000,  40000, 3800, 4200, "rail_platform_bp",      8400},
    {25, "E25", "BusTerminal",              SEASON_STEADY,   CAT_HUB,     490, 480, 470, 140, 7700,  52000, 3500, 4600, "bus_bay_dispatch_bp",   8000},
    {26, "E26", "HotelCluster",             SEASON_MODERATE, CAT_HUB,     520, 500, 500, 170, 7300,  66000, 2900, 4900, "room_occupancy_bp",     8100},
    {27, "E27", "HomestayNetwork",          SEASON_MODERATE, CAT_HUB,     340, 350, 320, 100, 6200,  60000, 3100, 6100, "homestay_balance_bp",   7900},
    {28, "E28", "CampingGrounds",           SEASON_STRONG,   CAT_NATURE,  300, 330, 270,  90, 5400,  76000, 2200, 7700, "campsite_footprint_bp", 7600},
    {29, "E29", "EcoLodge",                 SEASON_MODERATE, CAT_NATURE,  270, 260, 250,  85, 4600,  56000, 2400, 8100, "ecolodge_impact_bp",    8500},
    {30, "E30", "SpaWellness",              SEASON_STEADY,   CAT_CULTURE, 290, 270, 280,  95, 4900,  44000, 2600, 4700, "wellness_quiet_bp",     8400},
    {31, "E31", "SportsArena",              SEASON_STRONG,   CAT_CULTURE, 500, 570, 460, 145, 7500,  80000, 2100, 5600, "arena_egress_bp",       7400},
    {32, "E32", "MarathonRoute",            SEASON_STRONG,   CAT_CULTURE, 380, 430, 350, 100, 6900,  84000, 1900, 6300, "corridor_pace_bp",      7300},
    {33, "E33", "CyclingRoute",             SEASON_MODERATE, CAT_CULTURE, 340, 320, 320,  90, 6500,  58000, 2800, 5800, "bike_lane_share_bp",    7900},
    {34, "E34", "SurfBreak",                SEASON_STRONG,   CAT_NATURE,  280, 340, 240,  75, 4700,  75000, 2000, 8000, "lineup_safety_bp",      7700},
    {35, "E35", "FishingVillage",           SEASON_MODERATE, CAT_CULTURE, 310, 330, 280,  85, 5700,  60000, 2700, 7300, "harbor_coexist_bp",     7800},
    {36, "E36", "IslandHopping",            SEASON_STRONG,   CAT_NATURE,  390, 450, 340, 110, 5500,  78000, 2400, 8300, "boat_slot_sync_bp",     7500},
    {37, "E37", "LakeResort",               SEASON_STRONG,   CAT_NATURE,  370, 410, 340, 115, 6000,  66000, 2500, 7500, "shoreline_load_bp",     7600},
    {38, "E38", "HotSprings",               SEASON_MODERATE, CAT_NATURE,  320, 350, 290,  95, 5300,  58000, 2300, 7400, "spring_pool_cap_bp",    7900},
    {39, "E39", "HighlandCamp",             SEASON_STRONG,   CAT_NATURE,  250, 280, 220,  75, 4500,  82000, 1800, 8600, "alpine_carry_bp",       8000},
    {40, "E40", "VillageCultureStay",       SEASON_MODERATE, CAT_CULTURE, 290, 280, 270,  90, 5200,  54000, 2900, 7100, "village_consent_bp",    8200},
    {41, "E41", "CraftWorkshop",            SEASON_STEADY,   CAT_CULTURE, 260, 240, 250,  80, 5900,  46000, 3000, 4900, "studio_bench_bp",       8300},
    {42, "E42", "ArtGalleryDistrict",       SEASON_STEADY,   CAT_CULTURE, 340, 330, 330,  95, 6400,  48000, 3200, 4600, "exhibit_dwell_bp",      8200},
    {43, "E43", "ConferenceCentre",         SEASON_STEADY,   CAT_HUB,     480, 460, 460, 150, 7400,  52000, 3100, 4500, "hall_turnkey_bp",       8100},
    {44, "E44", "UniversityTown",           SEASON_STEADY,   CAT_CULTURE, 390, 370, 370, 110, 7000,  49000, 3300, 5100, "campus_walk_bp",        8000},
    {45, "E45", "PilgrimageRoute",          SEASON_STRONG,   CAT_CULTURE, 400, 470, 350, 120, 5000,  70000, 2100, 7900, "pilgrim_pacing_bp",     7800},
    {46, "E46", "BorderCrossing",           SEASON_STEADY,   CAT_HUB,     450, 440, 430, 135, 7300,  56000, 2800, 5300, "checkpoint_flow_bp",    7900},
    {47, "E47", "TouristInformationNetwork",SEASON_STEADY,   CAT_HUB,     360, 300, 350, 100, 7800,  38000, 4200, 3900, "info_divert_bp",        8600},
    {48, "E48", "EmergencyMedicalPoints",   SEASON_STEADY,   CAT_HUB,     310, 260, 300, 120, 6800,  35000, 2400, 4100, "med_readiness_bp",      8900},
    {49, "E49", "WasteSanitationServices",  SEASON_STEADY,   CAT_HUB,     380, 340, 360, 115, 7200,  42000, 2600, 6400, "sanitation_cap_bp",     8500}
};

static const char *k_family_names[SY_NUM_FAMILIES] = {
    "PemanduWisata", "PengelolaLoket", "PenjagaDayaDukung", "OperatorTransportasi",
    "PenyediaAkomodasi", "PetugasKeselamatan", "PemberiIzinKuota", "PenghubungKomunitas",
    "PengaturReservasi", "PengendaliKepadatan", "PenilaiMutuPengalaman", "PengelolaPengalihan",
    "KuratorPaketLintas", "PengawasEkologi", "PemantauTerumbu", "PenjagaJalurGunung",
    "PengaturArusPelabuhan", "KoordinatorBandara", "PengelolaStasiun", "PengawasAkomodasi",
    "AnalisMusiman", "PenetapHargaDinamis", "PengelolaLuarMusim", "PenjagaSitusWarisan",
    "KoordinatorFestival", "PengaturKulinerMalam", "PetugasSanitasiLimbah", "TimMedisDarurat",
    "PetugasPusatInfo", "PengawasPerbatasan", "PengelolaDesaWisata", "KoordinatorOlahraga",
    "PenjagaDanauPantai", "PengaturWisataAgro", "PengelolaKonferensi", "PengawasKebisinganWarga",
    "PengendaliNoShow", "ManajerDaftarTunggu", "PialangSlotWaktu", "InspekturKelaikan",
    "PencatatKunjungan", "AuditorNeracaKuota", "PenegakBatasHarian", "MediatorKonflikWarga",
    "PengelolaKapasitasParkir", "PemantauJejakSampah", "KoordinatorBahari", "PengaturZiarah",
    "PengarsipKontrakKuota", "SertifikatorSatoyama"
};

static const char *k_tier_names[SY_ROLES_PER_FAMILY] = {
    "Koordinator", "Analis", "OperatorUtama", "Inspektur",
    "PetugasLapangan", "PengawasMutu", "Mediator", "Penjadwal",
    "PengelolaData", "Pelaksana", "Auditor"
};

static const SyDisruptionSpec k_disruptions[SY_NUM_DISRUPTIONS] = {
    {0, "DIS_0", "PeakSeason",            9600, 13200,  40000, 9200, 2400, 13500},
    {1, "DIS_1", "ExtremeWeather",        7800,  8600, 120000, 7200,  900, 11200},
    {2, "DIS_2", "TransportDisruption",   7400,  9200,  95000, 6800, 1100, 11800},
    {3, "DIS_3", "EcosystemDamage",       8200,  9400,  55000, 7400, 1400, 12900},
    {4, "DIS_4", "SafetyConfidenceCrisis",8900,  7600, 140000, 8800,  600, 12400},
    {5, "DIS_5", "MassEvent",            10400, 13800,  45000, 8600, 2800, 14200},
    {6, "DIS_6", "ViralSurge",            9800, 14500,  50000, 8400, 3100, 14800},
    {7, "DIS_7", "MaintenanceBudgetCut",  8600, 10000,  60000, 7600, 1200, 12000},
    {8, "DIS_8", "LocalResidentConflict", 8400, 10200,  52000, 8000, 1500, 16500},
    {9, "DIS_9", "CompoundShock",         6900, 13400, 135000, 6400, 2900, 17200}
};

static const SyQualitySpec k_qualities[SY_NUM_QUALITIES] = {
    { 0, "QUAL_00", "SereneLowDensity",      1800, 9400,  150},
    { 1, "QUAL_01", "TranquilNature",        2400, 9000,  210},
    { 2, "QUAL_02", "BalancedFlow",          3100, 8500,  280},
    { 3, "QUAL_03", "ComfortablePacing",     3700, 8000,  340},
    { 4, "QUAL_04", "ModerateLively",        4300, 7500,  420},
    { 5, "QUAL_05", "BusyShoulder",          4900, 7000,  510},
    { 6, "QUAL_06", "ActivePeak",            5600, 6400,  620},
    { 7, "QUAL_07", "CrowdedCorridor",       6200, 5800,  740},
    { 8, "QUAL_08", "DenseBottleneck",       6900, 5100,  880},
    { 9, "QUAL_09", "CongestedPlaza",        7600, 4400, 1040},
    {10, "QUAL_10", "HeavyQueueStress",      8200, 3800, 1220},
    {11, "QUAL_11", "SaturatedHub",          8900, 3200, 1420},
    {12, "QUAL_12", "OverCapacityAlert",     9600, 2600, 1660},
    {13, "QUAL_13", "SevereOvercrowding",   10400, 2000, 1940},
    {14, "QUAL_14", "CriticalOvercrowding", 11400, 1400, 2280}
};

static const SyPriceSpec k_prices[SY_NUM_PRICES] = {
    {0, "PRC_0", "OpenFreeEntry",    120,  100},
    {1, "PRC_1", "FlatLowFee",       380,  350},
    {2, "PRC_2", "StandardTiered",   680,  700},
    {3, "PRC_3", "PeakSurgeFee",    1050, 1150},
    {4, "PRC_4", "SteepCongestion", 1480, 1650}
};

static const SyCapacitySpec k_capacities[SY_NUM_CAPACITIES] = {
    {0, "CAP_0", "Constrained45",  4500,  5000},
    {1, "CAP_1", "Reduced65",      6500,  7000},
    {2, "CAP_2", "Baseline85",     8500,  8500},
    {3, "CAP_3", "Nominal100",    10000, 10000},
    {4, "CAP_4", "Expanded120",   12000, 12500}
};

static const SyContractSpec k_contracts[SY_NUM_CONTRACTS] = {
    {0, "CON_0", "WalkInOpen",         400,  300},
    {1, "CON_1", "DailyPermit",       1300,  600},
    {2, "CON_2", "TimedSlot",         1900,  800},
    {3, "CON_3", "FederationBundle",  1500,  450},
    {4, "CON_4", "StrictEcoCharter",  2900, 1150}
};

static const SyPolicySpec k_policies[SY_NUM_POLICIES] = {
    {0, "POL_0", "NoIntervention",       0,    0,    0,    0,    0,    0,    0,    0},
    {1, "POL_1", "PermittedDailyQuota",3200,  300,  600,  700,  400,  900,  500, 1800},
    {2, "POL_2", "DynamicPricing",      800, 3200,  900,  900,  600,  600, 1400, 1400},
    {3, "POL_3", "TimedEntryReserve",  1800,  500, 3400, 1200,  800,  500,  900, 1900},
    {4, "POL_4", "AlternativeDiversion",900,  400,  800, 3800, 1500,  400, 1100, 2100},
    {5, "POL_5", "CrossDestBundle",     700,  600, 1000, 2100, 3600,  500, 1200, 1700},
    {6, "POL_6", "SeasonalRestriction",2600,  700,  700, 1000,  500, 3600,  800, 2200},
    {7, "POL_7", "OffSeasonIncentive",  600, 1400, 1100, 1600, 1300,  700, 3800, 2000},
    {8, "POL_8", "BalancedSatoyama",   2400, 1800, 2400, 2600, 2200, 2000, 2600, 3200}
};

static const SyCriterionSpec k_criteria[SY_NUM_CRITERIA] = {
    {"C01_ExactDimensions",       "1,700 entities, 550 roles, 50 ecosystems, 1,032 steps, 168,750 scenarios", "exact match"},
    {"C02_RoleCoverage",          "All 550 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3, dup=0"},
    {"C03_AllPairsComputed",      "Every scenario observed_pairs computed from loop = 2,888,300, miss=0, self=0", "168750/168750"},
    {"C04_HoleNegControl",        "Negative control: holed pair table detects missing_pairs >= 1", "missing_pairs=1"},
    {"C05_ReferenceTrace",        "Reference trace covers all 2,888,300 unique pairs with valid steps 0..1031", "2888300 unique"},
    {"C06_QuotaLedger",           "Exact integer quota ledger (offered == served+diverted+rejected+noshow+waitlisted)", "unbalanced=0"},
    {"C07_FiniteBounds",          "All scenario metrics finite and within model bounds", "non_finite=0, oob=0"},
    {"C08_HandFixtures",          "Hand-calculated matching, rejection, no-show & 150 eco fixtures match", "150/150 + model"},
    {"C09_EcosystemDistinct",       "Benchmark 50 ecosystems are substantively distinct", ">=38/50 distinct"},
    {"C10_DeterminismParity",     "Two full runs and worker threads 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C11_OutputVolumes",         ">=168,750 scenario rows, >=11,100 valid XML SVGs <=15KB, >=180,100 manifest", "all >= target"},
    {"C12_NoConstantColumns",     "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C13_AntiVacuous",           "vacuous_flags empty or explained; no always-0/1 degenerate flags", "flags=0"},
    {"C14_NegativeControls",      "Negative controls fail as expected (zero-cap, extreme-density, zero-offer, holed)", "all neg fail"},
    {"C15_ArchiveParity",         "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced after", "verify OK"},
    {"C16_LogicalCLines",         "Logical C11 source lines >= 5,550 (with >=2% margin, no generated tables)", ">=5550 lines"},
    {"C17_CRNSignificance",       "CRN 9-policy contrast evaluated with >=3 SE threshold", "reported honestly"},
    {"C18_CleanTracked",          "No /Users/, file://, reference.md, RULES.md, build/, binaries tracked", "clean"},
    {"C19_SyntheticScope",        "All outputs strictly scoped to synthetic tourism carrying-capacity model", "disclaimer present"},
    {"C20_QualitySensitivity",    "Changing density/quality regime shifts primary metric >= 3 SE on sentinels", "|t_stat| >= 3.0"},
    {"C21_CSVSchemaParity",       "CSV column count & order consistent with SPEC, no empty/NaN values", "schema_cols=22, mismatch=0"},
    {"C22_WorkerArchParity",      "CSV hash identical across 1/2/4/8 threads & 2 full runs; arch logged", "parity=true"},
    {"C23_UpscaleVerified",       "Every 13b scale metric >= 13a actual x 1.25", "all >= 1.25x"},
    {"C24_DailyQuotaHyp",         "POL_1_PermittedDailyQuota lowers overcrowding_idx vs POL_0 (>= 3 SE)", "diff<0, |t|>=3.0"},
    {"C25_DiversionHyp",          "POL_4_AlternativeDiversion raises served_ratio vs POL_0 (>= 3 SE)", "diff>0, |t|>=3.0"},
    {"C26_OffSeasonHyp",          "POL_7_OffSeasonIncentive lowers peak_to_mean on seasonal ecosystems (>= 3 SE)", "diff<0, |t|>=3.0"},
    {"C27_SeasonalGradient",      "Strong-seasonal ecosystems have higher peak density than steady (>= 3 SE)", "|t_stat| >= 3.0"},
    {"C28_PortabilityO0",         "Clean -Wall -Wextra -Wpedantic build & -O0 small-mode hash parity", "warnings=0, O0=O2"},
    {"C29_ZeroAllocHotLoop",      "Zero heap allocations inside evaluate_scenario_pairs hot loop", "loop_allocs=0"},
    {"C30_PeakMemoryBudget",      "Peak process RSS <= 1 GB (1024 MiB) recorded via getrusage", "rss_mb <= 1024"},
    {"C31_StageManifest",         "Every stage S001..S274 has >=1 real artifact in manifest/disk", "274/274 stages"},
    {"C32_TheoryDocRefs",         "Explanation doc >= 60 theory points referencing real C functions/files", ">=60 points"},
    {"C33_TrackedFileBudget",     "New tracked files for 13b session <= 150 (hard cap)", "new_tracked <= 150"},
    {"C34_MaxTrackedFileSize",    "No new tracked file > 5 MB (except compressed scenarios_all.csv.gz <= 20 MB)", "all <= cap"},
    {"C35_CrossVsWithinReject",   "Cross-ecosystem pairs show higher rejection rate than within-ecosystem (>= 3 SE)", "|t_stat| >= 3.0"},
    {"C36_EcosystemLedgerSum",    "ecosystems.csv sums match reference scenario total ledger", "diff=0"},
    {"C37_SmallPartialRepro",     "small mode scenarios match first 180 rows of full scenarios_all.csv", "180/180 exact"},
    {"C38_HonestCriteriaReport",  "Final report states criterion counts per status matching results.json", "exact match"}
};

void sy_registry_init(SyRegistry *reg) {
    memset(reg, 0, sizeof(*reg));
    memcpy(reg->ecosystems, k_ecosystems, sizeof(k_ecosystems));
    memcpy(reg->disruptions, k_disruptions, sizeof(k_disruptions));
    memcpy(reg->qualities, k_qualities, sizeof(k_qualities));
    memcpy(reg->prices, k_prices, sizeof(k_prices));
    memcpy(reg->capacities, k_capacities, sizeof(k_capacities));
    memcpy(reg->contracts, k_contracts, sizeof(k_contracts));
    memcpy(reg->policies, k_policies, sizeof(k_policies));
    memcpy(reg->criteria, k_criteria, sizeof(k_criteria));

    for (uint16_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        for (uint16_t t = 0; t < SY_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * SY_ROLES_PER_FAMILY + t);
            SyRoleSpec *r = &reg->roles[rid];
            r->id = rid;
            r->family_id = f;
            r->tier_id = t;
            snprintf(r->code, sizeof(r->code), "R%03u", (unsigned)rid);
            snprintf(r->name, sizeof(r->name), "%s_%s", k_family_names[f], k_tier_names[t]);
            snprintf(r->jobdesk, sizeof(r->jobdesk),
                     "F%02u-T%02u %s unit %s: kendali daya dukung, slot kuota, dan audit kunjungan",
                     (unsigned)f, (unsigned)t, k_tier_names[t], k_family_names[f]);
            r->auth_ph = 210 + (int32_t)((f % 9U) * 22U + (11U - t) * 16U);
            r->action_mask = ACT_OFFER | ACT_SERVE |
                             ((t % 2U == 0U) ? ACT_DIVERT : ACT_FILTER) |
                             ((f % 3U == 0U) ? ACT_WAITLIST : ACT_BUNDLE) |
                             ((t == 10U || f == 41U) ? ACT_AUDIT : 0U);
            r->quality_strict_bp = 6800 + (int32_t)((f * 61U + t * 181U) % 3000U);
        }
    }

    for (uint16_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        uint16_t eco_id = (uint16_t)(e / SY_ENTITIES_PER_ECO);
        uint16_t local_idx = (uint16_t)(e % SY_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % SY_NUM_ROLES);

        const SyEcosystemSpec *eco = &reg->ecosystems[eco_id];
        const SyRoleSpec *rol = &reg->roles[role_id];
        uint64_t seed = sy_derive_entity_seed(e, eco_id, role_id);
        uint64_t r1 = sy_splitmix64_next(&seed);
        uint64_t r2 = sy_splitmix64_next(&seed);

        SyEntitySpec *ent = &reg->entities[e];
        ent->id = e;
        snprintf(ent->code, sizeof(ent->code), "ENT_%04u", (unsigned)e);
        ent->eco_id = eco_id;
        ent->role_id = role_id;
        ent->season = (uint8_t)eco->season;
        ent->category = (uint8_t)eco->category;

        int32_t j_sup = (int32_t)(r1 % 61ULL) - 30;
        int32_t j_dem = (int32_t)((r1 >> 8) % 51ULL) - 25;
        int32_t j_den = (int32_t)((r2 % 601ULL)) - 300;

        ent->quota_ph = eco->base_quota_ph + j_sup + (int32_t)(local_idx % 7U) * 4;
        ent->demand_ph = eco->base_demand_ph + j_dem + (int32_t)(local_idx % 5U) * 5;
        ent->carrying_cap_ph = eco->carrying_cap_ph + (int32_t)((rol->auth_ph - 280) / 4);
        ent->waitlist_cap_ph = eco->waitlist_cap_ph + (int32_t)((r2 >> 16) % 35ULL);
        ent->tol_density_bp = eco->tol_density_bp + j_den;
        if (ent->tol_density_bp < 2500) ent->tol_density_bp = 2500;
        ent->noshow_ppm = eco->noshow_ppm + (int32_t)((r1 >> 16) % 14000ULL) - 7000;
        if (ent->noshow_ppm < 10000) ent->noshow_ppm = 10000;
        ent->divert_bp = eco->divert_bp + (int32_t)((r2 >> 24) % 400ULL) - 200;
        if (ent->divert_bp < 500) ent->divert_bp = 500;
        ent->eco_fragility_bp = eco->eco_fragility_bp;
        ent->permit_prio = 75 + (int32_t)(10U - rol->tier_id) + (eco->category == CAT_HUB ? 8 : 0);

        if (eco->season == SEASON_STRONG) {
            ent->density_base_bp = 2600 + (int32_t)(r1 % 1400ULL);
        } else if (eco->season == SEASON_MODERATE) {
            ent->density_base_bp = 1900 + (int32_t)(r1 % 1100ULL);
        } else {
            ent->density_base_bp = 1200 + (int32_t)(r1 % 800ULL);
        }
    }
}

SyRegistryAudit sy_registry_audit(const SyRegistry *reg) {
    SyRegistryAudit aud;
    memset(&aud, 0, sizeof(aud));
    uint32_t role_cnt[SY_NUM_ROLES] = {0};
    uint32_t eco_cnt[SY_NUM_ECOSYSTEMS] = {0};

    for (uint32_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        uint16_t rid = reg->entities[e].role_id;
        uint16_t eid = reg->entities[e].eco_id;
        if (rid < SY_NUM_ROLES) role_cnt[rid]++;
        if (eid < SY_NUM_ECOSYSTEMS) eco_cnt[eid]++;
    }

    aud.min_role_entities = UINT32_MAX;
    for (uint32_t r = 0; r < SY_NUM_ROLES; ++r) {
        if (role_cnt[r] == 0U) aud.unused_roles++;
        if (role_cnt[r] < aud.min_role_entities) aud.min_role_entities = role_cnt[r];
        if (role_cnt[r] > aud.max_role_entities) aud.max_role_entities = role_cnt[r];
    }

    aud.eco_min_entities = UINT32_MAX;
    for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
        if (eco_cnt[eco] < aud.eco_min_entities) aud.eco_min_entities = eco_cnt[eco];
        if (eco_cnt[eco] > aud.eco_max_entities) aud.eco_max_entities = eco_cnt[eco];
    }

    for (uint32_t i = 0; i < SY_NUM_ROLES; ++i) {
        for (uint32_t j = i + 1; j < SY_NUM_ROLES; ++j) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) {
                aud.duplicate_jobdesks++;
            }
        }
    }

    aud.all_ok = (aud.unused_roles == 0U &&
                  aud.min_role_entities >= 3U &&
                  aud.eco_min_entities == SY_ENTITIES_PER_ECO &&
                  aud.eco_max_entities == SY_ENTITIES_PER_ECO &&
                  aud.duplicate_jobdesks == 0U);
    return aud;
}
