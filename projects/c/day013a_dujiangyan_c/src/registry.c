#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const DjEcosystemSpec k_ecosystems[DJ_NUM_ECOSYSTEMS] = {
    { 0, "E00", "PaddyLowland",          ZONE_MIDSTREAM,  420, 510,  750,  90,  95000, 380, 120, 1800, 85, "paddy_flood_coverage_bp",    7600},
    { 1, "E01", "PaddyTerraced",         ZONE_UPSTREAM,   360, 400,  620,  65, 130000, 310,  90, 2900, 82, "terrace_return_bp",          7200},
    { 2, "E02", "MaizeBelt",             ZONE_MIDSTREAM,  340, 390, 1100, 140,  75000, 350,  80, 1200, 72, "maize_moisture_idx",         7400},
    { 3, "E03", "SugarcaneEstate",       ZONE_MIDSTREAM,  390, 480, 1050, 130,  80000, 370, 110, 1400, 70, "cane_yield_proxy_bp",        7100},
    { 4, "E04", "PalmPlantation",        ZONE_MIDSTREAM,  350, 410, 1200, 150,  65000, 360, 100, 1300, 66, "palm_canopy_eff_bp",         7300},
    { 5, "E05", "RubberSmallholder",     ZONE_UPSTREAM,   290, 280,  950,  85,  70000, 300,  75, 1500, 64, "rubber_tapping_stability_bp",7500},
    { 6, "E06", "CoffeeHighland",        ZONE_UPSTREAM,   310, 270,  480,  45,  55000, 290,  85, 1600, 78, "coffee_clarity_bp",          8100},
    { 7, "E07", "CocoaAgroforest",       ZONE_UPSTREAM,   300, 285,  580,  60,  50000, 295,  80, 1700, 74, "cocoa_shade_retention_bp",   7900},
    { 8, "E08", "TeaTerrace",            ZONE_UPSTREAM,   280, 260,  380,  35,  60000, 280,  70, 1500, 80, "tea_purity_bp",              8300},
    { 9, "E09", "VegetableMarket",       ZONE_MIDSTREAM,  330, 370,  650,  55,  62000, 340,  95, 1900, 84, "veg_fresh_supply_bp",        7700},
    {10, "E10", "OrchardCooperative",    ZONE_MIDSTREAM,  325, 355,  720,  75,  68000, 330,  90, 1600, 76, "orchard_bloom_quota_bp",     7500},
    {11, "E11", "AquaculturePonds",      ZONE_DOWNSTREAM, 400, 440, 1350,  80,  85000, 390, 150, 2600, 79, "aqua_exchange_bp",           7000},
    {12, "E12", "LivestockWatering",     ZONE_MIDSTREAM,  270, 310, 1450, 180,  55000, 290,  85, 1100, 86, "livestock_uptime_bp",        8200},
    {13, "E13", "GreenhouseHydroponic",  ZONE_MIDSTREAM,  260, 290,  320,  25,  30000, 310, 110, 4200, 88, "hydro_ec_compliance_bp",     8600},
    {14, "E14", "UrbanParks",            ZONE_MIDSTREAM,  220, 260, 1500, 190,  72000, 260,  65, 3100, 48, "park_reuse_share_bp",        6500},
    {15, "E15", "PeriUrbanGardens",      ZONE_MIDSTREAM,  250, 295,  900, 100,  66000, 285,  75, 2400, 62, "periurban_flex_bp",          7200},
    {16, "E16", "ReservoirOps",          ZONE_UPSTREAM,   560, 240,  900, 110,  45000, 520, 480, 1500, 92, "reservoir_buffer_bp",        8400},
    {17, "E17", "MainCanalNetwork",      ZONE_MIDSTREAM,  520, 280, 1000, 125,  88000, 540, 210, 1200, 90, "canal_conveyance_bp",        8000},
    {18, "E18", "PumpingStations",       ZONE_MIDSTREAM,  430, 330, 1050, 120,  42000, 440, 130, 1400, 83, "pump_lift_avail_bp",         7800},
    {19, "E19", "GroundwaterWells",      ZONE_MIDSTREAM,  380, 300,  880,  60,  35000, 340, 260, 1600, 77, "well_drawdown_bp",           7500},
    {20, "E20", "RainwaterHarvest",      ZONE_UPSTREAM,   320, 210,  360,  40,  38000, 310, 220, 2100, 68, "rain_capture_bp",            7900},
    {21, "E21", "RechargeBasins",        ZONE_MIDSTREAM,  370, 250, 1150, 160, 110000, 360, 350, 3400, 71, "recharge_infil_bp",          7400},
    {22, "E22", "WetlandBuffer",         ZONE_DOWNSTREAM, 360, 270, 1400, 210,  92000, 350, 280, 3800, 73, "wetland_filter_bp",          7600},
    {23, "E23", "DeltaDistributaries",   ZONE_DOWNSTREAM, 440, 490,  540,  75, 105000, 410, 140, 1500, 81, "delta_tail_equity_bp",       6800},
    {24, "E24", "EstuarySalinity",       ZONE_DOWNSTREAM, 390, 420,  580,  85,  95000, 370, 130, 1700, 75, "estuary_salt_barrier_bp",    6600},
    {25, "E25", "TidalGates",            ZONE_DOWNSTREAM, 410, 360,  620,  80,  78000, 400, 190, 1600, 84, "tidal_gate_seal_bp",         7100},
    {26, "E26", "HighlandSprings",       ZONE_UPSTREAM,   490, 180,  780,  85,  28000, 420, 160, 1200, 94, "spring_head_yield_bp",       8800},
    {27, "E27", "KarstSprings",          ZONE_UPSTREAM,   460, 195,  820,  90,  82000, 400, 150, 1400, 89, "karst_conduit_bp",           8200},
    {28, "E28", "VolcanicSprings",       ZONE_UPSTREAM,   480, 185,  800,  88,  32000, 430, 170, 1300, 91, "volcanic_baseflow_bp",       8700},
    {29, "E29", "DrylandRainfed",        ZONE_MIDSTREAM,  210, 380, 1250, 155,  98000, 250,  70, 1300, 69, "dryland_deficit_mit_bp",     6400},
    {30, "E30", "WaterUserAssociations", ZONE_MIDSTREAM,  345, 345,  950, 110,  60000, 355, 130, 2200, 87, "wua_compliance_bp",          8100},
    {31, "E31", "HydropowerCoupling",    ZONE_UPSTREAM,   530, 200,  850, 120,  26000, 500, 320, 4600, 85, "hydro_return_flow_bp",       8500},
    {32, "E32", "IndustrialIntake",      ZONE_DOWNSTREAM, 330, 410, 1300, 140,  40000, 380, 140, 3900, 65, "ind_recycle_bp",             7700},
    {33, "E33", "MunicipalSupply",       ZONE_MIDSTREAM,  370, 460,  450,  40,  36000, 420, 240, 2800, 96, "muni_reliability_bp",        8900},
    {34, "E34", "FloodRetention",        ZONE_MIDSTREAM,  470, 230, 1350, 220,  64000, 460, 440, 2500, 88, "flood_peak_shave_bp",        8000},
    {35, "E35", "DroughtReserve",        ZONE_UPSTREAM,   450, 190,  600,  60,  29000, 410, 490, 1800, 93, "drought_release_bp",         8400},
    {36, "E36", "WastewaterReuse",       ZONE_DOWNSTREAM, 390, 290, 1100, 130,  34000, 370, 180, 5200, 74, "reuse_recovery_bp",          8300},
    {37, "E37", "DesalinationPlants",    ZONE_DOWNSTREAM, 420, 260, 1800,  90,  25000, 410, 200, 3300, 79, "desal_brine_ctrl_bp",        7900},
    {38, "E38", "FogHarvest",            ZONE_UPSTREAM,   230, 150,  250,  20,  24000, 240, 130, 1900, 67, "fog_purity_yield_bp",        8200},
    {39, "E39", "SedimentManagement",    ZONE_MIDSTREAM,  360, 250, 1450, 250,  58000, 380, 230, 2700, 82, "sediment_trap_bp",           7800}
};

static const char *k_family_names[DJ_NUM_FAMILIES] = {
    "HakAirPrimer", "PengaturGiliran", "PenjagaPintuAir", "PengujiSalinitas",
    "PengujiKekeruhan", "PemeliharaSaluran", "OperatorWaduk", "OperatorPompa",
    "PenagihTarif", "MediatorHuluHilir", "PengendaliBanjir", "PengelolaCadangan",
    "KoordinatorP3A", "PencatatDebit", "PengawasRembesan", "PengelolaDaurUlang",
    "OperatorDesalinasi", "PengaturSumur", "PemantauEstuari", "PengendaliSedimen",
    "PenilaiPrioritas", "PialangKuota", "PengawasLining", "AnalisKekeringan",
    "PengaturTidalGate", "PenjagaMataAir", "PengelolaLahanBasah", "PengawasAkuakultur",
    "KoordinatorPerkebunan", "PengaturSawah", "PengelolaHidroponik", "PenjaminAirBaku",
    "PengaturIndustri", "KoordinatorPLTA", "PengelolaImbuhan", "PenangkapHujanKabut",
    "AuditorNeracaAir", "PenegakSanksi", "PengarsipKontrak", "SertifikatorKualitas"
};

static const char *k_tier_names[DJ_ROLES_PER_FAMILY] = {
    "Koordinator", "Analis", "OperatorUtama", "Inspektur",
    "TeknisiLapangan", "PengawasMutu", "Mediator", "Penjadwal",
    "PengelolaData", "Pelaksana", "Auditor"
};

static const DjDisruptionSpec k_disruptions[DJ_NUM_DISRUPTIONS] = {
    {0, "DIS_0", "LongDrought",                7200, 11800, 35000,  8600, 220,  25, 13500},
    {1, "DIS_1", "FlashFlood",                12600,  9400, 22000,  7800,  80, 240, 11500},
    {2, "DIS_2", "ClimateAnomaly",             8400, 11200, 28000,  8800, 180, 110, 12500},
    {3, "DIS_3", "PumpFailure",                9200, 10200, 15000,  6500,  60,  30, 11800},
    {4, "DIS_4", "ReservoirSiltation",         8800, 10000, 18000,  7200,  90, 195, 11200},
    {5, "DIS_5", "SaltwaterIntrusion",         9500, 10400, 12000,  9000, 680,  70, 12800},
    {6, "DIS_6", "UrbanDemandSurge",           9800, 12800, 10000,  8900, 110,  40, 13200},
    {7, "DIS_7", "OMBudgetCut",                9400, 10100, 42000,  7900, 130,  85, 11600},
    {8, "DIS_8", "UpstreamDownstreamConflict", 9100, 10800, 20000,  8400, 150,  60, 15800},
    {9, "DIS_9", "CompoundShock",              6800, 12600, 46000,  6400, 520, 210, 16500}
};

static const DjQualitySpec k_qualities[DJ_NUM_QUALITIES] = {
    { 0, "QUAL_00", "UltraPureSpring",      80,   5,  100},
    { 1, "QUAL_01", "CleanHighland",       160,  15,  180},
    { 2, "QUAL_02", "ClearCanal",          280,  30,  260},
    { 3, "QUAL_03", "ModerateSilt",        360,  75,  380},
    { 4, "QUAL_04", "SeasonalTurbid",      450, 130,  520},
    { 5, "QUAL_05", "MildSalinity",        720,  60,  640},
    { 6, "QUAL_06", "MixedAgricultural",   880, 110,  760},
    { 7, "QUAL_07", "BrackishTransition", 1240,  95,  980},
    { 8, "QUAL_08", "HighSedimentLoad",    980, 260, 1120},
    { 9, "QUAL_09", "ElevatedSaline",     1680, 140, 1360},
    {10, "QUAL_10", "EstuaryBrackish",    2350, 210, 1680},
    {11, "QUAL_11", "SevereSalineTurbid", 3150, 420, 2150}
};

static const DjTariffSpec k_tariffs[DJ_NUM_TARIFFS] = {
    {0, "TAR_0", "ZeroTariff",       100,   0,  100},
    {1, "TAR_1", "FlatLow",          350, 100,  300},
    {2, "TAR_2", "TieredModerate",   650, 350,  650},
    {3, "TAR_3", "SeasonalPeak",     950, 600,  950},
    {4, "TAR_4", "SteepProgressive",1350, 950, 1300}
};

static const DjCapacitySpec k_capacities[DJ_NUM_CAPACITIES] = {
    {0, "CAP_0", "Constrained45",  4500,  5000},
    {1, "CAP_1", "Reduced65",      6500,  7000},
    {2, "CAP_2", "Baseline85",     8500,  8500},
    {3, "CAP_3", "Nominal100",    10000, 10000},
    {4, "CAP_4", "Expanded120",   12000, 12500}
};

static const DjContractSpec k_contracts[DJ_NUM_CONTRACTS] = {
    {0, "CON_0", "OpenAccess",         500,  600,  200},
    {1, "CON_1", "FixedTurn",         1400, 2400,  550},
    {2, "CON_2", "PriorityQueue",     2600, 1200,  750},
    {3, "CON_3", "ProportionalShare", 1800, 3000,  450},
    {4, "CON_4", "StrictContract",    3200, 2000, 1100}
};

static const DjPolicySpec k_policies[DJ_NUM_POLICIES] = {
    {0, "POL_0", "NoIntervention",     0,    0,    0,    0,    0,    0,    0,    0,    0},
    {1, "POL_1", "PriorityRights",   200,  500,  400,  400,  600,  200,  500, 3200, 1400},
    {2, "POL_2", "OpenRightsTrading",300, 1200,  600,  500, 3600,  500,  900,  800, 1800},
    {3, "POL_3", "ProgressiveTariff",800,  600,  500,  700, 1100, 3400,  700,  900, 1600},
    {4, "POL_4", "RotationSchedule", 400,  900,  700,  400, 1000,  400, 3500, 1200, 2600},
    {5, "POL_5", "DroughtReserve",   500,  800, 3800,  600,  700,  500,  800, 1400, 1700},
    {6, "POL_6", "CanalLining",     4200, 2200,  600,  500,  600,  300,  600,  700, 1500},
    {7, "POL_7", "SalinityQuota",    400,  500,  600, 4200,  500,  800,  700, 1600, 1900},
    {8, "POL_8", "BalancedDujiangyan",2600, 1800, 2200, 2600, 2200, 1800, 2200, 2000, 3200}
};

static const DjCriterionSpec k_criteria[DJ_NUM_CRITERIA] = {
    {"C01_ExactDimensions",       "1,360 entities, 440 roles, 40 ecosystems, 825 steps, 135,000 scenarios", "exact match"},
    {"C02_RoleCoverage",          "All 440 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3, dup=0"},
    {"C03_AllPairsComputed",      "Every scenario observed_pairs computed from loop = 1,848,240, miss=0, self=0", "135000/135000"},
    {"C04_HoleNegControl",        "Negative control: holed pair table detects missing_pairs >= 1", "missing_pairs=1"},
    {"C05_ReferenceTrace",        "Reference trace covers all 1,848,240 unique pairs with valid steps 0..824", "1848240 unique"},
    {"C06_WaterLedger",           "Exact integer water ledger (offered == utilized+recycled+rejected+lost+stored)", "unbalanced=0"},
    {"C07_FiniteBounds",          "All scenario metrics finite and within model bounds", "non_finite=0, oob=0"},
    {"C08_HandFixtures",          "Hand-calculated matching, quality rejection, seepage & 120 eco fixtures match", "120/120 + model"},
    {"C09_EcosystemDistinct",       "Benchmark 40 ecosystems are substantively distinct", ">=30/40 distinct"},
    {"C10_DeterminismParity",     "Two full runs and worker threads 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C11_OutputVolumes",         ">=135,000 scenario rows, >=8,700 valid XML SVGs <=15KB, >=137,500 manifest", "all >= target"},
    {"C12_NoConstantColumns",     "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C13_AntiVacuous",           "vacuous_flags empty or explained; no always-0/1 degenerate flags", "flags=0"},
    {"C14_NegativeControls",      "Negative controls fail as expected (zero-cap, high-salinity, zero-offer, holed)", "all neg fail"},
    {"C15_ArchiveParity",         "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced after", "verify OK"},
    {"C16_LogicalCLines",         "Logical C11 source lines >= 4,350 (excluding generated tables)", ">=4350 lines"},
    {"C17_CRNSignificance",       "CRN 9-policy contrast evaluated with >=3 SE threshold", "reported honestly"},
    {"C18_CleanTracked",          "No /Users/, file://, reference.md, RULES.md, build/, binaries tracked", "clean"},
    {"C19_SyntheticScope",        "All outputs strictly scoped to synthetic irrigation basin model", "disclaimer present"},
    {"C20_EcosystemConservation", "Total vol_in == vol_out per ecosystem on every scenario", "eco_unbalanced=0"},
    {"C21_QualitySensitivity",    "Changing quality regime shifts utilization & salt impact >= 3 SE on sentinels", "|t_stat| >= 3.0"},
    {"C22_CSVSchemaParity",       "CSV column count & order consistent with SPEC, no empty/NaN values", "schema_cols=25, mismatch=0"},
    {"C23_WorkerArchParity",      "CSV hash identical across 1/2/4/8 threads & 2 full runs; arch logged", "parity=true"},
    {"C24_UpscaleVerified",       "Every 13a scale metric >= 12a actual x 1.25", "all >= 1.25x"},
    {"C25_SalinityQuotaHyp",      "POL_7_SalinityQuota lowers salt_intrusion_idx vs POL_0 (>= 3 SE)", "diff<0, |t|>=3.0"},
    {"C26_UpstreamDownstream",    "Downstream ecosystems show higher quality rejection than upstream (>= 3 SE)", "|t_stat| >= 3.0"},
    {"C27_PortabilityO0",         "Clean -Wall -Wextra -Wpedantic build & -O0 small-mode hash parity", "warnings=0, O0=O2"},
    {"C28_ZeroAllocHotLoop",      "Zero heap allocations inside evaluate_scenario_pairs hot loop", "loop_allocs=0"},
    {"C29_StageManifest",         "Every stage S001..S219 has >=1 real artifact in manifest/disk", "219/219 stages"},
    {"C30_TheoryDocRefs",         "Explanation doc >= 47 theory points referencing real C functions/files", ">=47 points"}
};

void dj_registry_init(DjRegistry *reg) {
    memset(reg, 0, sizeof(*reg));
    memcpy(reg->ecosystems, k_ecosystems, sizeof(k_ecosystems));
    memcpy(reg->disruptions, k_disruptions, sizeof(k_disruptions));
    memcpy(reg->qualities, k_qualities, sizeof(k_qualities));
    memcpy(reg->tariffs, k_tariffs, sizeof(k_tariffs));
    memcpy(reg->capacities, k_capacities, sizeof(k_capacities));
    memcpy(reg->contracts, k_contracts, sizeof(k_contracts));
    memcpy(reg->policies, k_policies, sizeof(k_policies));
    memcpy(reg->criteria, k_criteria, sizeof(k_criteria));

    /* Generate 440 canonical roles (40 families x 11 tiers) deterministically */
    for (uint16_t f = 0; f < DJ_NUM_FAMILIES; ++f) {
        for (uint16_t t = 0; t < DJ_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * DJ_ROLES_PER_FAMILY + t);
            DjRoleSpec *r = &reg->roles[rid];
            r->id = rid;
            r->family_id = f;
            r->tier_id = t;
            snprintf(r->code, sizeof(r->code), "R%03u", (unsigned)rid);
            snprintf(r->name, sizeof(r->name), "%s_%s", k_family_names[f], k_tier_names[t]);
            snprintf(r->jobdesk, sizeof(r->jobdesk),
                     "F%02u-T%02u %s unit %s: kendali hak air, uji mutu, dan audit neraca cekungan",
                     (unsigned)f, (unsigned)t, k_tier_names[t], k_family_names[f]);
            r->auth_kl = 220 + (int32_t)((f % 8U) * 25U + (11U - t) * 18U);
            r->action_mask = ACT_OFFER | ACT_ALLOC |
                             ((t % 2U == 0U) ? ACT_TRADE : ACT_FILTER) |
                             ((f % 3U == 0U) ? ACT_STORE : ACT_REUSE) |
                             ((t == 10U || f == 36U) ? ACT_AUDIT : 0U);
            r->quality_strict_bp = 7000 + (int32_t)((f * 53U + t * 197U) % 2800U);
        }
    }

    /* Generate 1,360 unique entities (34 per ecosystem), covering all 440 roles >= 3x */
    for (uint16_t e = 0; e < DJ_NUM_ENTITIES; ++e) {
        uint16_t eco_id = (uint16_t)(e / DJ_ENTITIES_PER_ECO);
        uint16_t local_idx = (uint16_t)(e % DJ_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)((e * 17U + (e / DJ_NUM_ROLES)) % DJ_NUM_ROLES);
        /* Guarantee exact >=3 coverage by sequential wrap on base pass */
        role_id = (uint16_t)(e % DJ_NUM_ROLES);

        const DjEcosystemSpec *eco = &reg->ecosystems[eco_id];
        const DjRoleSpec *rol = &reg->roles[role_id];
        uint64_t seed = dj_derive_entity_seed(e, eco_id, role_id);
        uint64_t r1 = dj_splitmix64_next(&seed);
        uint64_t r2 = dj_splitmix64_next(&seed);

        DjEntitySpec *ent = &reg->entities[e];
        ent->id = e;
        snprintf(ent->code, sizeof(ent->code), "ENT_%04u", (unsigned)e);
        ent->eco_id = eco_id;
        ent->role_id = role_id;
        ent->zone = (uint8_t)eco->zone;

        int32_t jitter_sup = (int32_t)((r1 % 61ULL)) - 30;
        int32_t jitter_dem = (int32_t)(((r1 >> 8) % 51ULL)) - 25;
        int32_t jitter_sal = (int32_t)(((r2 % 121ULL))) - 60;

        ent->supply_kl = eco->base_supply_kl + jitter_sup + (int32_t)(local_idx % 7U) * 4;
        ent->demand_kl = eco->base_demand_kl + jitter_dem + (int32_t)(local_idx % 5U) * 5;
        ent->canal_cap_kl = eco->base_cap_kl + (int32_t)((rol->auth_kl - 300) / 4);
        ent->store_cap_kl = eco->store_cap_kl + (int32_t)((r2 >> 16) % 40ULL);
        ent->tol_sal_ppm = eco->tol_sal_ppm + jitter_sal;
        if (ent->tol_sal_ppm < 150) ent->tol_sal_ppm = 150;
        ent->tol_turb_ntu = eco->tol_turb_ntu + (int32_t)((r2 >> 24) % 21ULL) - 10;
        if (ent->tol_turb_ntu < 15) ent->tol_turb_ntu = 15;
        ent->loss_ppm = eco->base_loss_ppm + (int32_t)((r1 >> 16) % 16000ULL) - 8000;
        if (ent->loss_ppm < 10000) ent->loss_ppm = 10000;
        ent->reuse_bp = eco->reuse_bp + (int32_t)((r2 >> 32) % 400ULL) - 200;
        if (ent->reuse_bp < 400) ent->reuse_bp = 400;
        ent->rights_priority = eco->priority_wt + (int32_t)(10U - rol->tier_id);

        if (eco->zone == ZONE_UPSTREAM) {
            ent->sal_base_ppm = 90 + (int32_t)(r1 % 70ULL);
            ent->turb_base_ntu = 10 + (int32_t)(r2 % 20ULL);
        } else if (eco->zone == ZONE_MIDSTREAM) {
            ent->sal_base_ppm = 240 + (int32_t)(r1 % 140ULL);
            ent->turb_base_ntu = 35 + (int32_t)(r2 % 45ULL);
        } else {
            ent->sal_base_ppm = 520 + (int32_t)(r1 % 320ULL);
            ent->turb_base_ntu = 65 + (int32_t)(r2 % 75ULL);
        }
    }
}

DjRegistryAudit dj_registry_audit(const DjRegistry *reg) {
    DjRegistryAudit aud;
    memset(&aud, 0, sizeof(aud));
    uint32_t role_cnt[DJ_NUM_ROLES] = {0};
    uint32_t eco_cnt[DJ_NUM_ECOSYSTEMS] = {0};

    for (uint32_t e = 0; e < DJ_NUM_ENTITIES; ++e) {
        uint16_t rid = reg->entities[e].role_id;
        uint16_t eid = reg->entities[e].eco_id;
        if (rid < DJ_NUM_ROLES) role_cnt[rid]++;
        if (eid < DJ_NUM_ECOSYSTEMS) eco_cnt[eid]++;
    }

    aud.min_role_entities = UINT32_MAX;
    for (uint32_t r = 0; r < DJ_NUM_ROLES; ++r) {
        if (role_cnt[r] == 0U) aud.unused_roles++;
        if (role_cnt[r] < aud.min_role_entities) aud.min_role_entities = role_cnt[r];
        if (role_cnt[r] > aud.max_role_entities) aud.max_role_entities = role_cnt[r];
    }

    aud.eco_min_entities = UINT32_MAX;
    for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
        if (eco_cnt[eco] < aud.eco_min_entities) aud.eco_min_entities = eco_cnt[eco];
        if (eco_cnt[eco] > aud.eco_max_entities) aud.eco_max_entities = eco_cnt[eco];
    }

    for (uint32_t i = 0; i < DJ_NUM_ROLES; ++i) {
        for (uint32_t j = i + 1; j < DJ_NUM_ROLES; ++j) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) {
                aud.duplicate_jobdesks++;
            }
        }
    }

    aud.all_ok = (aud.unused_roles == 0U &&
                  aud.min_role_entities >= 3U &&
                  aud.eco_min_entities == DJ_ENTITIES_PER_ECO &&
                  aud.eco_max_entities == DJ_ENTITIES_PER_ECO &&
                  aud.duplicate_jobdesks == 0U);
    return aud;
}
