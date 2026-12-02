#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

const XtEcosystemDef k_ecosystems[XT_NUM_ECOSYSTEMS] = {
    { 0, "E00", "E00_CellularUrban",           1, 6600, 320, 420, 38, 2200, 1200, 6500, "urban_cell_reuse_bp"},
    { 1, "E01", "E01_CellularRural",           1, 5800, 260, 560, 44, 2400,  950, 6900, "rural_reach_bp"},
    { 2, "E02", "E02_FixedWirelessAccess",     0, 6200, 290, 380, 46, 2100,  900, 6800, "fwa_link_avail_bp"},
    { 3, "E03", "E03_BroadcastRadio",          0, 6800, 520, 280, 40, 1400, 1100, 6600, "bcast_audio_snr_bp"},
    { 4, "E04", "E04_BroadcastTv",             0, 7100, 580, 340, 34, 1300, 1300, 6400, "tv_mux_fill_bp"},
    { 5, "E05", "E05_PublicSafetyRadio",       2, 7600, 440, 220, 32, 1200, 1500, 6200, "ps_preempt_bp"},
    { 6, "E06", "E06_AviationComms",           2, 8200, 480, 190, 28,  900, 1700, 5900, "avia_clean_ch_bp"},
    { 7, "E07", "E07_MaritimeComms",           2, 7400, 400, 310, 34, 1100, 1400, 6300, "maritime_distress_bp"},
    { 8, "E08", "E08_RailwaySignaling",        2, 7900, 460, 210, 30, 1000, 1600, 6000, "rail_signal_lock_bp"},
    { 9, "E09", "E09_UtilityTelemetry",        1, 6400, 310, 290, 48, 1900,  850, 7000, "util_poll_bp"},
    {10, "E10", "E10_IoTLowPower",             0, 4900, 180, 350, 62, 3100,  500, 7900, "iot_duty_cycle_bp"},
    {11, "E11", "E11_SatelliteUplink",         1, 7500, 390, 360, 30, 1350, 1650, 6100, "sat_up_eirp_bp"},
    {12, "E12", "E12_SatelliteDownlink",       1, 7200, 360, 480, 36, 1600, 1450, 6300, "sat_down_cnr_bp"},
    {13, "E13", "E13_MicrowaveBackhaul",       1, 7000, 340, 270, 42, 1750, 1250, 6600, "mw_fade_margin_bp"},
    {14, "E14", "E14_WifiUnlicensed",          0, 4600, 150, 390, 66, 3500,  400, 8100, "wifi_cca_share_bp"},
    {15, "E15", "E15_IndustrialPrivateNetworks",1, 6900, 380, 240, 40, 1650, 1300, 6500, "ind_slice_iso_bp"},
    {16, "E16", "E16_EmergencyRelief",         2, 7300, 410, 260, 36, 1500, 1400, 6200, "relief_rapid_alloc_bp"},
    {17, "E17", "E17_CommunityRadio",          0, 5200, 220, 310, 54, 2700,  600, 7500, "comm_local_air_bp"},
    {18, "E18", "E18_AmateurRadio",            0, 4400, 140, 280, 68, 3600,  300, 8300, "amateur_band_plan_bp"},
    {19, "E19", "E19_ScientificSensing",       2, 8500, 600, 160, 24,  700, 1800, 5600, "sci_quiet_zone_bp"}
};

const XtDisruptionDef k_disruptions[XT_NUM_DISRUPTIONS] = {
    {0, "D0_BaselineCalm",       10000,    0,    0, 10000,    0},
    {1, "D1_SolarStormNoise",     9500,  950,  400,  9200,  650},
    {2, "D2_TrafficSurge",       11800,  380,  550,  8600,  300},
    {3, "D3_TowerFailure",        8300,  260,  600,  7100,  400},
    {4, "D4_LocalJammer",         9100,  880, 1150,  8800,  950},
    {5, "D5_NaturalDisaster",     8200,  420,  980,  6800,  700},
    {6, "D6_RegulatoryShift",     9300,  210,  750,  8900,  450},
    {7, "D7_PowerBlackout",       8000,  310,  620,  6500,  500},
    {8, "D8_HarmonicSpill",       9600,  740,  820,  9000,  850},
    {9, "D9_MassLeaseCompound",  10800,  680, 1050,  7800,  780}
};

const XtSignalDef k_signals[XT_NUM_SIGNALS] = {
    {0, "S0_UltraCleanSIR",      9600,  400},
    {1, "S1_HighIsolation",      8900,  750},
    {2, "S2_StandardClean",      8200, 1100},
    {3, "S3_ModerateTraffic",    7400, 1550},
    {4, "S4_AdjacentLeakage",    6500, 2050},
    {5, "S5_UrbanCongested",     5600, 2550},
    {6, "S6_HighInterference",   4600, 3100},
    {7, "S7_DegradedSpectrum",   3500, 3650},
    {8, "S8_SevereInterference", 2400, 4200}
};

const XtCostDef k_costs[XT_NUM_COSTS] = {
    {0, "C0_ZeroFee",            0,  7800},
    {1, "C1_LowCoordFee",      160,  9000},
    {2, "C2_BalancedLease",    360, 10000},
    {3, "C3_HighAuctionCost",  640, 11500},
    {4, "C4_SteepCongestion",  980, 13000}
};

const XtCapacityDef k_capacities[XT_NUM_CAPACITIES] = {
    {0, "CAP_0_50pct",   5000},
    {1, "CAP_1_75pct",   7500},
    {2, "CAP_2_100pct", 10000},
    {3, "CAP_3_125pct", 12500}
};

const XtContractDef k_contracts[XT_NUM_CONTRACTS] = {
    {0, "K0_OpenSharing",    1200, 9600},
    {1, "K1_FixedSlot",      3400, 7400},
    {2, "K2_ExclusiveBand",  6800, 4200},
    {3, "K3_StrictPriority", 5200, 5500}
};

const XtPolicyDef k_policies[XT_NUM_POLICIES] = {
    {0, "POL_0_NoIntervention",        0,    0,   0,    0,    0,    0},
    {1, "POL_1_ChannelAuction",      700,  350,   0,  800, -150,  100},
    {2, "POL_2_DynamicSpectrumShare",1200, 200,   0, 2400,  650,  200},
    {3, "POL_3_TxPowerCap",         -300,  950, 120,  300, -450, 1200},
    {4, "POL_4_MandatoryGuardBand", -650, 1100, 650, -200, -600,  400},
    {5, "POL_5_EmergencyPriority",   450,  300,  50,  250, -300,  300},
    {6, "POL_6_CollectiveLicense",   950,  450,  80, 1600, -250,  250},
    {7, "POL_7_CentralFreqCoord",   1100, 1850, 150,  700, -750,  500},
    {8, "POL_8_BalancedXietong",    1350, 1400, 220, 1400, -550,  650}
};

const XtCriterionMeta k_criteria_meta[XT_NUM_CRITERIA] = {
    {"C01_ExactDimensions",       "680 entities, 220 roles, 20 ecosystems, 420 steps, 110 stages, 64,800 scenarios", "exact match"},
    {"C02_RoleCoverage",          "All 220 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3, dup=0"},
    {"C03_AllPairsBitmap",        "Every scenario observed_pairs=461,720, miss=0, self=0; holed & sens pass", "64800/64800, hole=1"},
    {"C04_ReferenceTrace",        "Reference trace covers unique pairs, valid events, steps 0..419", "valid trace"},
    {"C05_ChannelLedger",         "Independent integer ledger (offered == used+shared+rejected+lost+stored)", "unbalanced=0"},
    {"C06_FiniteBounds",          "All scenario metrics finite and within model bounds", "non_finite=0, oob=0"},
    {"C07_HandFixtures",          "Hand-calculated channel match, interference reject, guard-band & eco fixtures", "all fixtures pass"},
    {"C08_EcosystemDistinct",     "Benchmark 20 ecosystems are substantively distinct", ">=15/20 distinct"},
    {"C09_DeterminismParity",     "Two full runs and worker threads 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C10_OutputVolumes",         ">=64,800 rows, >=4,370 valid XML SVGs <=15KB, >=70,313 manifest entries", "all >= target"},
    {"C11_NoConstantColumns",     "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C12_AntiVacuous",           "vacuous_flags empty or explained; SE<floor or t>1e3 or d>50 marked hampa", "anti-vacuous enforced"},
    {"C13_CRNAndHypotheses",      "CRN 9-policy contrast >=3 SE + locked hypotheses C13a/b/c & C13d neg-ctrl", "reported honestly"},
    {"C14_ArchiveAndSchema",      "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced", "verify OK, schema=OK"},
    {"C15_ScopePortabilityDocs",  "Synthetic scope, -Wall/-Wextra/-Wpedantic/-O0 parity, 0 loop allocs, >=1850 lines, >=23 theory", "all checks pass"}
};

static const char *k_family_names[XT_NUM_FAMILIES] = {
    "KoordinatorFrekuensi", "OperatorMenara", "AuditorInterferensi", "PemberiIzin",
    "PengelolaCadangan", "PemantauSpektrum", "PenilaiDayaPancar", "PengaturGuardBand",
    "PialangKanal", "MediatorSengketa", "PengawasDarurat", "PengelolaBackhaul",
    "KoordinatorSatelit", "PenjagaTelemetri", "PengaturSiaran", "AnalisDerauSurya",
    "KuratorPitaBebas", "PengawasSinyalKereta", "KoordinatorMaritim", "PengaturNavigasiUdara",
    "PenilaiKapasitasPita", "SertifikatorKebersihan"
};

static const char *k_tier_names[XT_ROLES_PER_FAMILY] = {
    "KoordinatorUtama", "ArsitekPita", "SpesialisAlokasi", "AnalisInterferensi",
    "PengawasDaya", "OperatorKanal", "NegosiatorSewa", "PenjagaGuardBand",
    "MediatorTeknis", "AuditorSpektrum"
};

static const char *k_tier_duties[XT_ROLES_PER_FAMILY] = {
    "Mengorkestrasi alokasi spektrum dan koordinasi lintas operator",
    "Merancang pembagian pita dan batas guard-band antar layanan",
    "Menjalankan penjatahan unit kanal-waktu pada menara aktif",
    "Mengukur rasio sinyal-ke-interferensi dan derau kanal berdekatan",
    "Mengawasi batas daya pancar efektif dan pelemahan sinyal",
    "Mengoperasikan slot frekuensi primer dan berbagi dinamis",
    "Menghitung biaya koordinasi dan kompensasi sewa ulang spektrum",
    "Menjaga pita pelindung agar tidak terjadi kebocoran harmonisa",
    "Menengahi sengketa interferensi dan gangguan layanan darurat",
    "Mengaudit cakupan pasangan dan konservasi unit kanal-waktu"
};

void xt_registry_init(XtRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));

    for (uint16_t f = 0; f < XT_NUM_FAMILIES; ++f) {
        for (uint16_t t = 0; t < XT_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * XT_ROLES_PER_FAMILY + t);
            XtRole *r = &reg->roles[rid];
            r->role_id = rid;
            r->family_id = (uint8_t)f;
            r->tier = (uint8_t)t;
            snprintf(r->name, sizeof(r->name), "R%03u_%s_%s", rid, k_family_names[f], k_tier_names[t]);
            snprintf(r->jobdesk, sizeof(r->jobdesk), "[%s/%s] %s",
                     k_family_names[f], k_tier_names[t], k_tier_duties[t]);
            r->auth_cap_u = (int32_t)(28 + ((f * 5 + t * 7) % 44));
            r->action_mask = XT_ACT_OFFER | XT_ACT_USE;
            if (t % 2 == 0) r->action_mask |= XT_ACT_SHARE;
            if (t == 7 || (f % 4 == 0)) r->action_mask |= XT_ACT_GUARD;
            if (t == 3 || t == 9) r->action_mask |= XT_ACT_AUDIT_SIR;
            if (f == 10 || t == 0) r->action_mask |= XT_ACT_PREEMPT;
            if (t == 8 || f == 9) r->action_mask |= XT_ACT_MEDIATE;
        }
    }

    for (uint16_t e = 0; e < XT_NUM_ENTITIES; ++e) {
        XtEntity *ent = &reg->entities[e];
        uint16_t eco_id = (uint16_t)(e / XT_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % XT_NUM_ROLES);
        uint64_t eseed = xt_derive_entity_seed(master_seed, e);
        XtRng rng;
        xt_xoshiro256_init(&rng, eseed);

        const XtEcosystemDef *eco = &k_ecosystems[eco_id];
        ent->entity_id = e;
        ent->role_id = role_id;
        ent->eco_id = eco_id;
        ent->band_zone = (uint8_t)((e + xt_xoshiro256_range(&rng, 6)) % 6);
        ent->service_class = (uint8_t)((e + eco->priority_tier + xt_xoshiro256_range(&rng, 5)) % 5);
        ent->slot_offer_u = (int32_t)(65 + xt_xoshiro256_range(&rng, 70));
        ent->slot_demand_u = (int32_t)(60 + xt_xoshiro256_range(&rng, 75));
        ent->sir_quality_bp = (int32_t)(5400 + eco->priority_tier * 650 + (int32_t)xt_xoshiro256_range(&rng, 2500));
        if (ent->sir_quality_bp > 9800) ent->sir_quality_bp = 9800;
        ent->tx_power_bp = (int32_t)(4800 + (2 - eco->priority_tier) * 700 + (int32_t)xt_xoshiro256_range(&rng, 2600));
        if (ent->tx_power_bp > 9600) ent->tx_power_bp = 9600;
        ent->band_cap_u = eco->band_cap_u + (int32_t)xt_xoshiro256_range(&rng, 22);
        ent->coord_fee_bp = eco->coord_bp + (int32_t)xt_xoshiro256_range(&rng, 350);

        reg->role_usage[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool xt_registry_audit(const XtRegistry *reg, uint16_t *unused_roles, uint16_t *min_role_use,
                       uint16_t *min_eco_cnt, uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0;
    uint16_t min_r = UINT16_MAX;
    for (uint16_t r = 0; r < XT_NUM_ROLES; ++r) {
        if (reg->role_usage[r] == 0) unused++;
        if (reg->role_usage[r] < min_r) min_r = reg->role_usage[r];
    }
    uint16_t min_e = UINT16_MAX;
    for (uint16_t eco = 0; eco < XT_NUM_ECOSYSTEMS; ++eco) {
        if (reg->eco_counts[eco] < min_e) min_e = reg->eco_counts[eco];
    }
    uint16_t dups = 0;
    for (uint16_t i = 0; i < XT_NUM_ROLES; ++i) {
        for (uint16_t j = (uint16_t)(i + 1); j < XT_NUM_ROLES; ++j) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) dups++;
        }
    }
    uint16_t bad = 0;
    for (uint16_t e = 0; e < XT_NUM_ENTITIES; ++e) {
        if (reg->entities[e].role_id >= XT_NUM_ROLES || reg->entities[e].eco_id >= XT_NUM_ECOSYSTEMS) bad++;
    }
    if (unused_roles) *unused_roles = unused;
    if (min_role_use) *min_role_use = min_r;
    if (min_eco_cnt) *min_eco_cnt = min_e;
    if (dup_jobdesks) *dup_jobdesks = dups;
    if (bad_entities) *bad_entities = bad;
    return unused == 0 && min_r >= 3 && min_e == XT_ENTITIES_PER_ECO && dups == 0 && bad == 0;
}
