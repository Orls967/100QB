#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

const GsEcosystemDef k_ecosystems[GS_NUM_ECOSYSTEMS] = {
    { 0, "E00", "E00_StudentHousing",            1, 6100, 260, 240, 42, 2200,  950, 6700, "student_term_fill_bp"},
    { 1, "E01", "E01_FamilyApartments",          1, 6600, 220, 180, 38, 1800, 1200, 6600, "family_size_fit_bp"},
    { 2, "E02", "E02_SocialHousing",             2, 6400, 240, 150, 34, 1400,  550, 6800, "social_equity_bp"},
    { 3, "E03", "E03_WorkerDormitories",         1, 5800, 310, 260, 48, 2000,  750, 6900, "worker_commute_bp"},
    { 4, "E04", "E04_SeniorLiving",              2, 7400, 190, 140, 32, 1100, 1100, 6400, "senior_access_bp"},
    { 5, "E05", "E05_ShortTermRentals",          0, 5600, 380, 360, 52, 2900, 1650, 6500, "str_turnover_bp"},
    { 6, "E06", "E06_CoLivingSpaces",            0, 5900, 290, 270, 50, 2700, 1300, 6800, "coliv_shared_bp"},
    { 7, "E07", "E07_InformalSettlementUpgrading",2,4800, 450, 320, 44, 1700,  450, 6100, "informal_sanit_bp"},
    { 8, "E08", "E08_EmergencyShelters",         2, 5200, 420, 280, 40, 1200,  200, 6300, "shelter_intake_bp"},
    { 9, "E09", "E09_DisasterRelocation",        2, 5500, 390, 300, 36, 1300,  350, 6200, "reloc_speed_bp"},
    {10, "E10", "E10_RuralHomesteads",           0, 5400, 210, 200, 46, 2100,  800, 7100, "rural_land_fit_bp"},
    {11, "E11", "E11_CooperativeHousing",        1, 6500, 170, 130, 40, 2300,  850, 7200, "coop_tenure_bp"},
    {12, "E12", "E12_HistoricDistrictHomes",     0, 7100, 340, 190, 28, 1250, 1550, 6000, "historic_pres_bp"},
    {13, "E13", "E13_NewTownDevelopments",       1, 6300, 160, 150, 54, 2400, 1150, 7300, "newtown_infra_bp"},
    {14, "E14", "E14_TransitOrientedHousing",    1, 6400, 200, 170, 48, 2250, 1350, 7000, "tod_access_bp"},
    {15, "E15", "E15_MixedUseBuildings",         0, 6200, 250, 210, 46, 2350, 1400, 6800, "mixed_zoning_bp"},
    {16, "E16", "E16_CommercialConversion",      1, 6000, 280, 230, 44, 2500, 1200, 6700, "conv_yield_bp"},
    {17, "E17", "E17_LandBanks",                 1, 5100, 140, 160, 56, 2600,  650, 7500, "landbank_release_bp"},
    {18, "E18", "E18_UtilityConnections",        2, 6800, 230, 190, 44, 1600,  700, 6600, "util_hookup_bp"},
    {19, "E19", "E19_RepairAndMaintenancePools", 1, 6200, 180, 170, 50, 2000,  900, 7000, "repair_uptime_bp"}
};

const GsDisruptionDef k_disruptions[GS_NUM_DISRUPTIONS] = {
    {0, "D0_BaselineCalm",       10000,    0,    0, 10000,    0},
    {1, "D1_UrbanFlood",          9100,  850,  520,  8400,  700},
    {2, "D2_InterestRateHike",    9400,  220,  680,  8900,  250},
    {3, "D3_InMigrationSurge",   11900,  340,  720,  8500,  400},
    {4, "D4_EarthquakeShock",     8100, 1150,  950,  6800, 1050},
    {5, "D5_MassEvictionWave",    9200,  280, 1250,  8600,  450},
    {6, "D6_MaterialCostSpike",   8900,  420,  480,  8300,  550},
    {7, "D7_UtilityOutage",       8600,  580,  640,  7400,  800},
    {8, "D8_RecessionShock",      8700,  360,  920,  8200,  350},
    {9, "D9_EpidemicCompound",    8400,  640, 1080,  7200,  750}
};

const GsHabDef k_habs[GS_NUM_HABS] = {
    {0, "H0_PrimeHabitable",      9500, 9400},
    {1, "H1_WellMaintained",      8800, 8600},
    {2, "H2_StandardUrban",       8100, 7900},
    {3, "H3_ModerateWear",        7300, 7100},
    {4, "H4_AgingUtilities",      6400, 6200},
    {5, "H5_CrowdedSubunit",      5500, 5200},
    {6, "H6_DampStructuralWear",  4500, 4300},
    {7, "H7_UnsafeElectrical",    3500, 3300},
    {8, "H8_SevereSubstandard",   2600, 2400}
};

const GsCostDef k_costs[GS_NUM_COSTS] = {
    {0, "C0_SocialZeroRent",     7200,  100},
    {1, "C1_SubsidizedLow",      8600,  220},
    {2, "C2_BalancedMarket",    10000,  380},
    {3, "C3_HighRentPressure",  11600,  620},
    {4, "C4_SevereAffordCrisis",13200,  920}
};

const GsCapacityDef k_capacities[GS_NUM_CAPACITIES] = {
    {0, "CAP_0_50pct",   5000},
    {1, "CAP_1_75pct",   7500},
    {2, "CAP_2_100pct", 10000},
    {3, "CAP_3_125pct", 12500}
};

const GsContractDef k_contracts[GS_NUM_CONTRACTS] = {
    {0, "K0_FlexibleLease",   1200, 9500},
    {1, "K1_StandardAnnual",  3200, 7400},
    {2, "K2_StrictPermit",    6600, 4500},
    {3, "K3_ProtectedTenure", 4800, 6200}
};

const GsPolicyDef k_policies[GS_NUM_POLICIES] = {
    {0, "POL_0_NoIntervention",      0,    0,    0,    0,   0,   0},
    {1, "POL_1_RentSubsidy",       450,  200,  950,  400, 100, 450},
    {2, "POL_2_AffordableQuota",   850,  350,  650,  700, 120, 550},
    {3, "POL_3_RentCap",           300,  250, 1850,  200,  80, 750},
    {4, "POL_4_PermitFastTrack",  2100,  300,  250,  900, 220, 250},
    {5, "POL_5_VacantConversion", 1850,  650,  400, 1300, 350, 300},
    {6, "POL_6_PriorityQueue",     600,  450,  500,  600, 150, 650},
    {7, "POL_7_DisputeMediation",  400,  350,  350,  450, 180,1450},
    {8, "POL_8_BalancedGongsheng",1450,  800, 1100, 1050, 420, 850}
};

const GsCriterionMeta k_criteria_meta[GS_NUM_CRITERIA] = {
    {"C01_ExactDimensions",       "680 entities, 220 roles, 20 ecosystems, 420 steps, 110 stages, 64,800 scenarios", "exact match"},
    {"C02_RoleCoverage",          "All 220 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3, dup=0"},
    {"C03_AllPairsBitmap",        "Every scenario observed_pairs=461,720, miss=0, self=0; holed & sens pass", "64800/64800, hole=1"},
    {"C04_ReferenceTrace",        "Reference trace covers unique pairs, valid events, steps 0..419", "valid trace"},
    {"C05_HousingLedger",         "Independent integer ledger (offered == occupied+sublet+rejected+lost+stored)", "unbalanced=0"},
    {"C06_FiniteBounds",          "All scenario metrics finite and within model bounds", "non_finite=0, oob=0"},
    {"C07_HandFixtures",          "Hand-calculated household match, habitability reject, arrears & eco fixtures", "all fixtures pass"},
    {"C08_EcosystemDistinct",     "Benchmark 20 ecosystems are substantively distinct", ">=15/20 distinct"},
    {"C09_DeterminismParity",     "Two full runs and worker threads 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C10_OutputVolumes",         ">=64,800 rows, >=4,370 valid XML SVGs <=15KB, >=70,313 manifest entries", "all >= target"},
    {"C11_NoConstantColumns",     "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C12_AntiVacuous",           "vacuous_flags empty or explained; SE<floor or t>1e3 or d>50 marked hampa", "anti-vacuous enforced"},
    {"C13_CRNAndHypotheses",      "CRN 9-policy contrast >=3 SE + 3 single-claim hypotheses + placebo neg-ctrl", "reported honestly"},
    {"C14_ArchiveAndSchema",      "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced", "verify OK, schema=OK"},
    {"C15_ScopePortabilityDocs",  "Synthetic scope, -Wall/-Wextra/-Wpedantic/-O0 parity, 0 loop allocs, >=1850 lines, >=23 theory", "all checks pass"}
};

static const char *k_family_names[GS_NUM_FAMILIES] = {
    "PemilikUnit", "PengelolaGedung", "PenilaiKelayakan", "PetugasAntrian",
    "MediatorSewa", "InspekturBangunan", "KuratorHunianSosial", "PengaturUtilitas",
    "KoordinatorRelokasi", "AnalisKeterjangkauan", "PengelolaKonversi", "PenjagaBankLahan",
    "OperatorAsrama", "PengawasSanitasi", "NegosiatorKontrak", "PencatatTunggakan",
    "KoordinatorTransit", "PemeliharaStruktur", "PenilaiAksesibilitas", "PengawasKepadatan",
    "PengelolaKoperasi", "AuditorPermukiman"
};

static const char *k_tier_names[GS_ROLES_PER_FAMILY] = {
    "KoordinatorUtama", "ArsitekKawasan", "SpesialisAlokasi", "AnalisKelayakan",
    "PengawasUtilitas", "OperatorHunian", "NegosiatorSewa", "InspekturSanitasi",
    "MediatorTeknis", "AuditorLapangan"
};

static const char *k_tier_duties[GS_ROLES_PER_FAMILY] = {
    "Mengorkestrasi alokasi unit hunian-bulan lintas ekosistem kota",
    "Merancang tata guna lahan dan kuota hunian terjangkau",
    "Menjalankan pencocokan rumah tangga-unit dan penjatahan antrian",
    "Memeriksa kelayakan bangunan, sanitasi, dan kepadatan hunian",
    "Mengawasi sambungan air bersih, listrik, dan pemeliharaan gedung",
    "Mengoperasikan kontrak sewa primer serta pengalihan/sub-sewa",
    "Menghitung keterjangkauan sewa, subsidi, dan biaya perpindahan",
    "Menjaga standar kesehatan bangunan dan perbaikan kerusakan",
    "Menengahi sengketa sewa, tunggakan, dan pencegahan penggusuran",
    "Mengaudit cakupan pasangan dan konservasi unit hunian-bulan"
};

void gs_registry_init(GsRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));
    for (uint16_t f = 0; f < GS_NUM_FAMILIES; ++f) {
        for (uint16_t t = 0; t < GS_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * GS_ROLES_PER_FAMILY + t);
            GsRole *r = &reg->roles[rid];
            r->role_id = rid;
            r->family_id = (uint8_t)f;
            r->tier = (uint8_t)t;
            snprintf(r->name, sizeof(r->name), "R%03u_%s_%s", rid, k_family_names[f], k_tier_names[t]);
            snprintf(r->jobdesk, sizeof(r->jobdesk), "[%s/%s] %s",
                     k_family_names[f], k_tier_names[t], k_tier_duties[t]);
            r->auth_cap_u = (int32_t)(26 + ((f * 7 + t * 5) % 44));
            r->action_mask = GS_ACT_OFFER | GS_ACT_OCCUPY;
            if (t % 2 == 0) r->action_mask |= GS_ACT_SUBLET;
            if (t == 3 || t == 7) r->action_mask |= GS_ACT_INSPECT;
            if (t == 4 || f == 19) r->action_mask |= GS_ACT_REPAIR;
            if (t == 8 || f == 4) r->action_mask |= GS_ACT_MEDIATE;
            if (f == 8 || t == 0) r->action_mask |= GS_ACT_RELOCATE;
        }
    }

    for (uint16_t e = 0; e < GS_NUM_ENTITIES; ++e) {
        GsEntity *ent = &reg->entities[e];
        uint16_t eco_id = (uint16_t)(e / GS_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % GS_NUM_ROLES);
        uint64_t eseed = gs_derive_entity_seed(master_seed, e);
        GsRng rng;
        gs_xoshiro256_init(&rng, eseed);

        const GsEcosystemDef *eco = &k_ecosystems[eco_id];
        ent->entity_id = e;
        ent->role_id = role_id;
        ent->eco_id = eco_id;
        ent->district_id = (uint8_t)((e + gs_xoshiro256_range(&rng, 6)) % 6);
        ent->unit_size_cls = (uint8_t)((e + eco->social_tier + gs_xoshiro256_range(&rng, 5)) % 5);
        ent->unit_offer_u = (int32_t)(65 + gs_xoshiro256_range(&rng, 70));
        ent->unit_demand_u = (int32_t)(60 + gs_xoshiro256_range(&rng, 75));
        ent->hab_quality_bp = (int32_t)(5200 + (2 - eco->social_tier) * 450 + (int32_t)gs_xoshiro256_range(&rng, 2800));
        if (ent->hab_quality_bp > 9800) ent->hab_quality_bp = 9800;
        ent->sanit_bp = (int32_t)(5000 + (2 - eco->social_tier) * 500 + (int32_t)gs_xoshiro256_range(&rng, 2800));
        if (ent->sanit_bp > 9800) ent->sanit_bp = 9800;
        ent->bldg_cap_u = eco->unit_cap_u + (int32_t)gs_xoshiro256_range(&rng, 22);
        ent->rent_ask_bp = eco->rent_bp + (int32_t)gs_xoshiro256_range(&rng, 350);

        reg->role_usage[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool gs_registry_audit(const GsRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0, min_r = UINT16_MAX, min_e = UINT16_MAX, dups = 0, bad = 0;
    for (uint16_t r = 0; r < GS_NUM_ROLES; ++r) {
        if (reg->role_usage[r] == 0) unused++;
        if (reg->role_usage[r] < min_r) min_r = reg->role_usage[r];
    }
    for (uint16_t eco = 0; eco < GS_NUM_ECOSYSTEMS; ++eco) {
        if (reg->eco_counts[eco] < min_e) min_e = reg->eco_counts[eco];
    }
    for (uint16_t i = 0; i < GS_NUM_ROLES; ++i) {
        for (uint16_t j = (uint16_t)(i + 1); j < GS_NUM_ROLES; ++j) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) dups++;
        }
    }
    for (uint16_t e = 0; e < GS_NUM_ENTITIES; ++e) {
        if (reg->entities[e].role_id >= GS_NUM_ROLES || reg->entities[e].eco_id >= GS_NUM_ECOSYSTEMS) bad++;
    }
    if (unused_roles) *unused_roles = unused;
    if (min_role_use) *min_role_use = min_r;
    if (min_eco_cnt) *min_eco_cnt = min_e;
    if (dup_jobdesks) *dup_jobdesks = dups;
    if (bad_entities) *bad_entities = bad;
    return unused == 0 && min_r >= 3 && min_e == GS_ENTITIES_PER_ECO && dups == 0 && bad == 0;
}
