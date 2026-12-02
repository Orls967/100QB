#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

const ShEcosystemDef k_ecosystems[SH_NUM_ECOSYSTEMS] = {
    { 0, "E00", "E00_MusicRecordings",         2, 2, 7200, 320, 480, 32, 1800, 1400, 6200, "master_sync_clear_bp"},
    { 1, "E01", "E01_MusicPublishing",         2, 2, 7600, 280, 360, 28, 2200, 1600, 6000, "mech_perf_split_bp"},
    { 2, "E02", "E02_FilmProduction",          2, 1, 7400, 380, 420, 26, 1500, 1800, 5800, "theatrical_window_bp"},
    { 3, "E03", "E03_StreamingCatalog",        2, 2, 7000, 410, 520, 44, 2400, 1250, 6500, "svod_catalog_fill_bp"},
    { 4, "E04", "E04_TvBroadcast",             2, 0, 6800, 460, 310, 36, 1600, 1350, 6100, "broadcast_slot_bp"},
    { 5, "E05", "E05_RadioNetworks",           1, 0, 6000, 350, 240, 42, 1400,  950, 6800, "radio_blanket_bp"},
    { 6, "E06", "E06_BookPublishing",          1, 1, 6400, 220, 290, 34, 1900, 1200, 6700, "print_ebook_clear_bp"},
    { 7, "E07", "E07_NewspaperSyndication",    1, 0, 5800, 540, 260, 48, 2100,  850, 7000, "syndication_turn_bp"},
    { 8, "E08", "E08_ComicsManga",             2, 1, 6900, 310, 590, 30, 1750, 1300, 6100, "serial_chapter_bp"},
    { 9, "E09", "E09_VideoGames",              2, 2, 7300, 340, 550, 34, 1650, 1500, 6000, "game_engine_clear_bp"},
    {10, "E10", "E10_MobileApps",              1, 2, 6200, 430, 460, 46, 2000, 1100, 6600, "app_store_compat_bp"},
    {11, "E11", "E11_StockPhotography",        0, 2, 5000, 180, 220, 56, 2600,  750, 7600, "stock_photo_tag_bp"},
    {12, "E12", "E12_StockVideo",              1, 2, 5600, 240, 280, 44, 2300,  980, 7200, "stock_clip_clear_bp"},
    {13, "E13", "E13_FontsDesign",             0, 2, 4800, 150, 310, 58, 2400,  700, 7700, "font_seat_compliance_bp"},
    {14, "E14", "E14_ArchitectureDesignRights",1, 0, 6500, 190, 180, 30, 1200, 1450, 6400, "blueprint_scope_bp"},
    {15, "E15", "E15_SoftwareLicensing",       1, 2, 6100, 290, 390, 42, 1850, 1300, 6800, "sw_entitlement_bp"},
    {16, "E16", "E16_OpenSourceLicensing",     0, 2, 4200,  90, 110, 68, 3400,  200, 8400, "oss_license_compat_bp"},
    {17, "E17", "E17_EducationalContent",      0, 1, 5100, 210, 190, 50, 2500,  600, 7500, "edu_curriculum_bp"},
    {18, "E18", "E18_PodcastNetworks",         1, 2, 5900, 360, 300, 46, 2100,  950, 6900, "podcast_ad_insert_bp"},
    {19, "E19", "E19_LiveEventRights",         2, 0, 7100, 620, 330, 28, 1300, 1700, 5700, "live_venue_clear_bp"},
    {20, "E20", "E20_GameModding",             1, 2, 5700, 270, 410, 44, 2700,  650, 6800, "mod_ugc_deriv_bp"},
    {21, "E21", "E21_AudioSamples",            2, 2, 7300, 260, 440, 36, 2300, 1250, 6100, "sample_loop_clear_bp"},
    {22, "E22", "E22_SoundEffects",            0, 2, 4900, 160, 210, 56, 2800,  680, 7600, "sfx_royalty_free_bp"},
    {23, "E23", "E23_VoiceoverTalent",         1, 1, 6300, 390, 250, 36, 1500, 1350, 6500, "vo_usage_term_bp"},
    {24, "E24", "E24_TranslationRights",       1, 1, 6400, 250, 270, 34, 2200, 1150, 6600, "trans_territory_bp"},
    {25, "E25", "E25_SubtitleDubbing",         1, 1, 6100, 320, 310, 40, 2000, 1050, 6700, "sub_dub_sync_bp"},
    {26, "E26", "E26_MerchandiseLicensing",    2, 1, 7200, 350, 490, 30, 1600, 1550, 5900, "merch_sku_clear_bp"},
    {27, "E27", "E27_CharacterLicensing",      2, 2, 7800, 280, 450, 26, 1700, 1750, 5800, "char_canon_guard_bp"},
    {28, "E28", "E28_BrandCollaboration",      2, 1, 7100, 420, 260, 32, 1400, 1600, 6000, "collab_exclusivity_bp"},
    {29, "E29", "E29_SportsMediaRights",       2, 0, 7500, 680, 520, 28, 1200, 1900, 5600, "sports_live_window_bp"},
    {30, "E30", "E30_NewsArchives",            1, 0, 6000, 200, 190, 42, 1900,  900, 6900, "news_clip_prov_bp"},
    {31, "E31", "E31_AcademicPublishing",      0, 2, 4600, 120, 140, 60, 3000,  400, 8000, "acad_preprint_bp"},
    {32, "E32", "E32_GeodataMaps",             1, 1, 6200, 240, 210, 44, 2100, 1000, 6800, "geodata_tile_bp"},
    {33, "E33", "E33_DatasetLicensing",        1, 2, 6500, 260, 280, 42, 2200, 1100, 6700, "dataset_prov_bp"},
    {34, "E34", "E34_ModelTrainingData",       2, 2, 7400, 300, 430, 34, 1900, 1450, 6000, "train_optout_clear_bp"},
    {35, "E35", "E35_UserGeneratedContent",    1, 2, 5600, 480, 510, 50, 2600,  800, 6600, "ugc_revshare_bp"},
    {36, "E36", "E36_PublicDomainRestoration", 0, 2, 4000,  70,  90, 70, 3500,  150, 8500, "pd_clean_meta_bp"},
    {37, "E37", "E37_MuseumImaging",           0, 0, 4700, 130, 120, 54, 2400,  450, 7800, "museum_noncomm_bp"},
    {38, "E38", "E38_EducationalVideo",        0, 1, 5200, 230, 200, 50, 2500,  620, 7400, "eduvid_inst_bp"},
    {39, "E39", "E39_AdvertisingCreative",     2, 1, 6900, 510, 300, 34, 1500, 1500, 6100, "ad_buyout_term_bp"}
};

const ShDisruptionDef k_disruptions[SH_NUM_DISRUPTIONS] = {
    {0, "D0_BaselineCalm",        10000,    0,    0, 10000,    0},
    {1, "D1_PiracySurge",          9600,  950,  320,  9500,  200},
    {2, "D2_MajorRightsDispute",   9000,  250, 1250,  8600,  450},
    {3, "D3_CopyrightRegShift",    9200,  300,  850,  8800,  600},
    {4, "D4_PlatformOutage",       8400,  420,  500,  7000,  350},
    {5, "D5_CreatorStrike",        8200,  280, 1050,  8400,  300},
    {6, "D6_StreamingDemandSpike",11800,  480,  420,  8800,  250},
    {7, "D7_RegistryFailure",      8900,  380,  920,  7900, 1150},
    {8, "D8_FundingCrisis",        8600,  520,  680,  8200,  400},
    {9, "D9_PriceWarCompound",     9500,  780,  980,  7800,  700}
};

const ShQualityDef k_qualities[SH_NUM_QUALITIES] = {
    { 0, "Q00_VerifiedISRC_Clear",    9800, 9600},
    { 1, "Q01_SignedRegistry",        9300, 9100},
    { 2, "Q02_StructuredMetadata",    8800, 8600},
    { 3, "Q03_StandardCatalog",       8200, 8000},
    { 4, "Q04_PartialSplitSheet",     7600, 7300},
    { 5, "Q05_LegacyPaperContract",   7000, 6700},
    { 6, "Q06_CrossBorderAmbiguous",  6300, 6000},
    { 7, "Q07_IncompleteCueSheet",    5600, 5200},
    { 8, "Q08_UnverifiedClaim",       4800, 4400},
    { 9, "Q09_ConflictingOwnership",  3900, 3500},
    {10, "Q10_MissingTerritoryTag",   2900, 2600},
    {11, "Q11_OrphanedCorruptMeta",   1800, 1500}
};

const ShCostDef k_costs[SH_NUM_COSTS] = {
    {0, "C0_ZeroFee",               0,  7500},
    {1, "C1_LowFlatFee",          180,  8800},
    {2, "C2_BalancedRoyalty",     380, 10000},
    {3, "C3_HighTransactionCost", 680, 11400},
    {4, "C4_SteepEscalatingFee", 1050, 13000}
};

const ShCapacityDef k_capacities[SH_NUM_CAPACITIES] = {
    {0, "CAP_0_45pct",   4500},
    {1, "CAP_1_65pct",   6500},
    {2, "CAP_2_85pct",   8500},
    {3, "CAP_3_100pct", 10000},
    {4, "CAP_4_120pct", 12000}
};

const ShContractDef k_contracts[SH_NUM_CONTRACTS] = {
    {0, "K0_OpenStandard",        1500, 1200, 9500},
    {1, "K1_FixedTerm",           3500, 2800, 7800},
    {2, "K2_TerritoryLocked",     4500, 7200, 6200},
    {3, "K3_ProportionalRoyalty", 3000, 3500, 8400},
    {4, "K4_StrictExclusive",     6800, 8200, 3500}
};

const ShPolicyDef k_policies[SH_NUM_POLICIES] = {
    {0, "POL_0_NoIntervention",         0,    0,    0,    0,    0,    0,    0},
    {1, "POL_1_CollectiveLicensing",  800,  400,  900,  350,  200, 1200,  450},
    {2, "POL_2_AutoClearance",       2400,  500,  600,  200,  150,  900,  700},
    {3, "POL_3_MandatoryRegistry",    500, 2100,  400,  950,  550,  500,  300},
    {4, "POL_4_FairRoyaltySplit",     600,  600,  350,  800,  450,  800, 1100},
    {5, "POL_5_CrossTerritoryLicense",900,  300, 2800, -650,  250, 1500,  350},
    {6, "POL_6_LimitedTerm",          400,  700,  500,  450,  850, -400,  250},
    {7, "POL_7_DisputeMediation",     450,  650,  450, 1850,  350,  600,  400},
    {8, "POL_8_BalancedShakkei",     1500, 1300, 1200, 1100,  900, 1100,  850}
};

const ShCriterionMeta k_criteria_meta[SH_NUM_CRITERIA] = {
    {"C01_ExactDimensions",       "1,360 entities, 440 roles, 40 ecosystems, 825 steps, 135,000 scenarios", "exact match"},
    {"C02_RoleCoverage",          "All 440 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3, dup=0"},
    {"C03_AllPairsComputed",      "Every scenario observed_pairs computed from loop = 1,848,240, miss=0, self=0", "135000/135000"},
    {"C04_HoleNegControl",        "Negative control: holed pair table detects missing_pairs >= 1; sensitivity passes", "missing_pairs=1, sens=ok"},
    {"C05_ReferenceTrace",        "Reference trace covers unique pairs, valid events, steps 0..824", "valid trace"},
    {"C06_LicenseLedger",         "Independent integer ledger (offered == licensed+sublicensed+rejected+lost+queued)", "unbalanced=0"},
    {"C07_FiniteBounds",          "All scenario metrics finite and within model bounds", "non_finite=0, oob=0"},
    {"C08_HandFixtures",          "Hand-calculated matching, rights conflict, expiry, royalty & 40 eco rules match", "all fixtures pass"},
    {"C09_EcosystemDistinct",     "Benchmark 40 ecosystems are substantively distinct", ">=30/40 distinct"},
    {"C10_DeterminismParity",     "Two full runs and worker threads 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C11_OutputVolumes",         ">=135,000 scenario rows, >=8,700 valid XML SVGs <=15KB, >=137,500 manifest", "all >= target"},
    {"C12_NoConstantColumns",     "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C13_AntiVacuous",           "vacuous_flags empty or explained; SE<floor or t>1e3 or d>50 marked hampa", "anti-vacuous enforced"},
    {"C14_NegativeControls",      "Negative controls fail as expected (zero-cap, corrupt-meta, zero-offer, holed)", "all neg fail"},
    {"C15_ArchiveParity",         "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced after", "verify OK"},
    {"C16_LogicalCLines",         "Logical C11 source lines >= 4,350 (excluding generated tables)", ">=4350 lines"},
    {"C17_CRNSignificance",       "CRN 9-policy contrast evaluated with >=3 SE, effect size, and SE floor", "reported honestly"},
    {"C18_CleanTracked",          "No /Users/, file://, reference.md, RULES.md, PROMPT.md, build/, binaries tracked", "clean"},
    {"C19_SyntheticScope",        "All outputs strictly scoped to synthetic content licensing model", "disclaimer present"},
    {"C20_EcosystemConservation", "Total units_in == units_out per ecosystem on every scenario (residu=0)", "eco_unbalanced=0"},
    {"C21_QualitySensitivity",    "Changing rights-quality regime shifts licensed_ratio >= 3 SE on sentinels", "|t_stat| >= 3.0, se>=floor"},
    {"C22_SchemaAndCounts",       "CSV schema & results.json schema pass self-validator; all counts consistent", "valid_schema=true"},
    {"C23_WorkerArchParity",      "CSV hash identical across 1/2/4/8 threads & 2 full runs; arch logged", "parity=true"},
    {"C24_ScaleParity13a",        "14a scale matches 13a actual on every scale row; runtime compared to 13a", "exact 13a parity"},
    {"C25_LockedHypotheses",      "Locked hypotheses C25a/b/c + C25d neg-ctrl evaluated honestly vs falsifiers", "4/4 reported"},
    {"C26_RightsDensityGradient", "Rights-dense vs simple-rights ecosystems differ in rights conflict >= 3 SE", "|t_stat| >= 3.0, se>=floor"},
    {"C27_PortabilityO0",         "Clean -Wall -Wextra -Wpedantic build & -O0 small-mode hash parity", "warnings=0, O0=O2"},
    {"C28_ZeroAllocHotLoop",      "Zero heap allocations inside sh_evaluate_scenario_pairs; tracked <= 150", "loop_allocs=0, tracked<=150"},
    {"C29_StageManifest",         "Every stage S001..S219 has >=1 real artifact in manifest/disk", "219/219 stages"},
    {"C30_TheoryDocRefs",         "Explanation doc >= 47 theory points referencing real C functions/files", ">=47 points"}
};

static const char *k_family_names[SH_NUM_FAMILIES] = {
    "PemilikHakMaster", "PenerbitMusik", "AgenKlirens", "KuratorKatalog",
    "PengelolaMetadata", "AuditorRoyalti", "MediatorSengketa", "PengawasWilayah",
    "PenilaiLisensi", "PengelolaSublisensi", "PenjagaMasaBerlaku", "AnalisPembajakan",
    "NegosiatorKontrak", "PencatatRegistri", "PengaturKolektif", "PengawasSync",
    "PengelolaSampel", "KoordinatorTerjemahan", "PengawasDubbing", "PengelolaMerchandise",
    "PenjagaKarakter", "ManajerKolaborasi", "PengaturHakSiar", "KuratorArsipBerita",
    "PengelolaJurnal", "PenjagaGeodata", "KuratorDataset", "PengawasDataLatih",
    "ModeratorUGC", "RestorerDomainPublik", "PengelolaCitraMuseum", "KuratorEdukasi",
    "PengaturHakIklan", "PengawasHakModding", "KoordinatorSuara", "PengelolaFont",
    "PenilaiDesainArsitektur", "AuditorKepatuhanOSS", "PengelolaHakAcara", "SertifikatorKejelasan"
};

static const char *k_tier_names[SH_ROLES_PER_FAMILY] = {
    "KoordinatorUtama", "ArsitekSkema", "SpesialisKlirens", "AnalisWilayah",
    "KuratorLisensi", "VerifikatorMeta", "NegosiatorTarif", "OperatorRegistri",
    "PengawasKepatuhan", "MediatorTeknis", "AuditorLapangan"
};

static const char *k_tier_duties[SH_ROLES_PER_FAMILY] = {
    "Mengorkestrasi alokasi hak lintas katalog dan kapasitas klirens",
    "Merancang struktur pembagian royalti serta batas masa berlaku",
    "Menjalankan klirens langsung dan antrian izin penggunaan",
    "Memeriksa kecocokan wilayah lisensi dan pembatasan geografis",
    "Menyeleksi unit karya yang siap ditawarkan atau disublisensikan",
    "Memvalidasi kelengkapan metadata dan kejelasan rantai kepemilikan",
    "Menghitung tarif biaya transaksi dan kompensasi sublisensi",
    "Mencatat perubahan status hak pada buku besar registri sintetis",
    "Mengawasi kebocoran konten serta kedaluwarsa masa pakai",
    "Menengahi sengketa antara pemilik hak dan platform pengguna",
    "Mengaudit jejak interaksi pasangan dan konservasi unit lisensi"
};

void sh_registry_init(ShRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));

    for (uint16_t f = 0; f < SH_NUM_FAMILIES; ++f) {
        for (uint16_t t = 0; t < SH_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * SH_ROLES_PER_FAMILY + t);
            ShRole *r = &reg->roles[rid];
            r->role_id = rid;
            r->family_id = (uint8_t)f;
            r->tier = (uint8_t)t;
            snprintf(r->name, sizeof(r->name), "R%03u_%s_%s", rid, k_family_names[f], k_tier_names[t]);
            snprintf(r->jobdesk, sizeof(r->jobdesk), "[%s/%s] %s",
                     k_family_names[f], k_tier_names[t], k_tier_duties[t]);
            r->auth_cap_u = (int32_t)(24 + ((f * 7 + t * 5) % 48));
            r->action_mask = SH_ACT_OFFER | SH_ACT_CLEAR;
            if (t % 2 == 0) r->action_mask |= SH_ACT_SUBLIC;
            if (t == 5 || t == 10 || (f % 4 == 0)) r->action_mask |= SH_ACT_AUDIT_META;
            if (t == 6 || (f % 5 == 1)) r->action_mask |= SH_ACT_COLLECT;
            if (t == 9 || f == 6) r->action_mask |= SH_ACT_MEDIATE;
            if (t >= 8 || f == 11) r->action_mask |= SH_ACT_ENFORCE;
        }
    }

    for (uint16_t e = 0; e < SH_NUM_ENTITIES; ++e) {
        ShEntity *ent = &reg->entities[e];
        uint16_t eco_id = (uint16_t)(e / SH_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % SH_NUM_ROLES);
        uint64_t eseed = sh_derive_entity_seed(master_seed, e);
        ShRng rng;
        sh_xoshiro256_init(&rng, eseed);

        const ShEcosystemDef *eco = &k_ecosystems[eco_id];
        ent->entity_id = e;
        ent->role_id = role_id;
        ent->eco_id = eco_id;
        ent->territory_id = (uint8_t)((e + sh_xoshiro256_range(&rng, 8)) % 8);
        ent->rights_type = (uint8_t)((e + eco->rights_density + sh_xoshiro256_range(&rng, 6)) % 6);
        ent->catalog_units = (int32_t)(65 + sh_xoshiro256_range(&rng, 75));
        ent->demand_units = (int32_t)(55 + sh_xoshiro256_range(&rng, 80));
        ent->meta_quality_bp = (int32_t)(5200 + (2 - eco->rights_density) * 650 + (int32_t)sh_xoshiro256_range(&rng, 2600));
        if (ent->meta_quality_bp > 9900) ent->meta_quality_bp = 9900;
        ent->ownership_clarity_bp = (int32_t)(5000 + (2 - eco->rights_density) * 700 + (int32_t)sh_xoshiro256_range(&rng, 2500));
        if (ent->ownership_clarity_bp > 9900) ent->ownership_clarity_bp = 9900;
        ent->clearance_cap_u = eco->clear_cap_u + (int32_t)sh_xoshiro256_range(&rng, 24);
        ent->royalty_expect_bp = eco->royalty_bp + (int32_t)sh_xoshiro256_range(&rng, 400);

        reg->role_usage[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool sh_registry_audit(const ShRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0;
    uint16_t min_r = UINT16_MAX;
    for (uint16_t r = 0; r < SH_NUM_ROLES; ++r) {
        if (reg->role_usage[r] == 0) unused++;
        if (reg->role_usage[r] < min_r) min_r = reg->role_usage[r];
    }
    uint16_t min_e = UINT16_MAX;
    for (uint16_t eco = 0; eco < SH_NUM_ECOSYSTEMS; ++eco) {
        if (reg->eco_counts[eco] < min_e) min_e = reg->eco_counts[eco];
    }
    uint16_t dups = 0;
    for (uint16_t i = 0; i < SH_NUM_ROLES; ++i) {
        for (uint16_t j = (uint16_t)(i + 1); j < SH_NUM_ROLES; ++j) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) {
                dups++;
            }
        }
    }
    uint16_t bad = 0;
    for (uint16_t e = 0; e < SH_NUM_ENTITIES; ++e) {
        if (reg->entities[e].role_id >= SH_NUM_ROLES || reg->entities[e].eco_id >= SH_NUM_ECOSYSTEMS) {
            bad++;
        }
    }
    if (unused_roles) *unused_roles = unused;
    if (min_role_use) *min_role_use = min_r;
    if (min_eco_cnt) *min_eco_cnt = min_e;
    if (dup_jobdesks) *dup_jobdesks = dups;
    if (bad_entities) *bad_entities = bad;
    return unused == 0 && min_r >= 3 && min_e == SH_ENTITIES_PER_ECO && dups == 0 && bad == 0;
}
