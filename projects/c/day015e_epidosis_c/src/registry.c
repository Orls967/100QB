#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const char *EP_ECO_NAMES[EP_NUM_ECOSYSTEMS] = {
    "E00_CerealBanks",
    "E01_TuberBanks",
    "E02_FruitBanks",
    "E03_WildRelatives",
    "E04_LegumeBanks",
    "E05_OilseedBanks",
    "E06_ForageBanks",
    "E07_MedicinalFloraBanks",
    "E08_CryoMeristemVaults",
    "E09_FieldGenebanks",
    "E10_InVitroCollections",
    "E11_PollenVaults",
    "E12_ViabilityTestLabs",
    "E13_GerminationChambers",
    "E14_MoistureControlRooms",
    "E15_RegenerationPlots",
    "E16_IsolationCages",
    "E17_QuarantineGreenhouses",
    "E18_AccessionRegistries",
    "E19_PassportDataDesks",
    "E20_ExchangeClearinghouses",
    "E21_DuplicateSafetyVaults",
    "E22_ColdChainCouriers",
    "E23_PackingDespatchHubs",
    "E24_CommunitySeedHouses",
    "E25_DrylandSeedStores",
    "E26_HighlandSeedStores",
    "E27_CoastalSeedStores",
    "E28_BackupPowerStations",
    "E29_PathogenScreeningLabs"
};

static const char *EP_FAMILY_NAMES[EP_NUM_FAMILIES] = {
    "KuratorAksesi",
    "AnalisViabilitas",
    "KoordinatorRegenerasi",
    "PetugasPertukaran",
    "PengelolaGudangDingin",
    "PencatatPasporAksesi",
    "TeknisiKrio",
    "PengawasKelembapan",
    "AnalisPerkecambahan",
    "PengelolaKebunLapangan",
    "PetugasKarantina",
    "PengelolaDuplikatCadangan",
    "KoordinatorPengiriman",
    "PenilaiRisikoKontaminasi",
    "PengelolaLahanIsolasi",
    "PencatatSilangVarietas",
    "TeknisiPengeringan",
    "PengelolaBankKomunitas",
    "OperatorListrikCadangan",
    "PenyaringPatogen",
    "PemeliharaKerabatLiar",
    "AuditorKonservasiFederasi"
};

static const char *EP_TIER_LABELS[EP_ROLES_PER_FAMILY] = {
    "Junior", "Lapangan", "Madya", "Analis", "Senior",
    "Spesialis", "Koordinator", "Pengawas", "Lead", "Auditor",
    "KepalaUnit", "Arsitek", "Penasihat", "Direktur", "Utama"
};

static const char *EP_FAMILY_FOCUS[EP_NUM_FAMILIES] = {
    "inventarisasi lot aksesi benih",
    "uji viabilitas dan daya kecambah",
    "penjadwalan regenerasi berkala lot",
    "pemenuhan pertukaran antarbank",
    "operasi ruang simpan dingin",
    "validasi data paspor dan taksonomi",
    "pemeliharaan meristem kriogenik",
    "kontrol kelembapan kemasan kedap",
    "pemantauan ruang perkecambahan",
    "kelola kebun koleksi lapangan",
    "karantina material masuk baru",
    "sinkronisasi duplikat cadangan",
    "pengiriman rantai dingin antarbank",
    "penilaian risiko patogen & silang",
    "isolasi penyerbukan plot regenerasi",
    "pencatatan silang & kemurnian varietas",
    "pengeringan awal lot sebelum simpan",
    "koordinasi bank benih komunitas",
    "kelangsungan daya cadangan gudang",
    "penyaringan kesehatan benih bebas hama",
    "konservasi aksesi kerabat liar",
    "audit konservasi neraca federasi"
};

const char *ep_eco_name(uint8_t eco_id) {
    if (eco_id >= EP_NUM_ECOSYSTEMS) return "E_UNKNOWN";
    return EP_ECO_NAMES[eco_id];
}

const char *ep_family_name(uint8_t fam_id) {
    if (fam_id >= EP_NUM_FAMILIES) return "F_UNKNOWN";
    return EP_FAMILY_NAMES[fam_id];
}

void ep_registry_init(EpRegistry *reg) {
    memset(reg, 0, sizeof(*reg));

    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        EpEcosystemSpec *es = &reg->ecosystems[e];
        es->ecosystem_id = e;
        snprintf(es->name, sizeof(es->name), "%s", EP_ECO_NAMES[e]);
        es->lot_base_u = 88 + (int32_t)((e * 13U) % 52U);
        es->decay_sens_bp = 550 + (int32_t)((e * 149U) % 640U);
        es->transit_loss_bp = 180 + (int32_t)((e * 83U) % 340U);
        es->regen_cost_bp = 7200 + (int32_t)((e * 241U) % 3100U);
        es->bench_fulfill_bp = 5200 + (int32_t)((e * 167U) % 1900U);
    }

    for (uint16_t r = 0U; r < EP_NUM_ROLES; ++r) {
        EpRole *rl = &reg->roles[r];
        uint8_t fam = (uint8_t)(r / EP_ROLES_PER_FAMILY);
        uint8_t tier = (uint8_t)(r % EP_ROLES_PER_FAMILY);
        rl->role_id = r;
        rl->family_id = fam;
        rl->tier = tier;
        rl->auth_cap_u = (uint16_t)(46U + tier * 9U + (fam % 6U) * 5U);
        rl->action_mask = (uint16_t)(EP_ACT_OFFER | EP_ACT_TRANSFER | EP_ACT_RETAIN);
        if (fam == 1U || fam == 8U || fam == 19U) rl->action_mask |= EP_ACT_TEST;
        if (fam == 2U || fam == 9U || fam == 14U) rl->action_mask |= EP_ACT_REGEN;
        if (fam == 11U || fam == 4U || fam == 6U) rl->action_mask |= EP_ACT_BACKUP;
        if (fam == 21U || fam == 5U || fam == 10U) rl->action_mask |= EP_ACT_AUDIT;
        snprintf(rl->id_str, sizeof(rl->id_str), "R%03u", (unsigned)r);
        snprintf(rl->name, sizeof(rl->name), "%s_%s", EP_FAMILY_NAMES[fam], EP_TIER_LABELS[tier]);
        snprintf(rl->jobdesk, sizeof(rl->jobdesk), "R%03u:%s_%s:%s",
                 (unsigned)r, EP_FAMILY_NAMES[fam], EP_TIER_LABELS[tier], EP_FAMILY_FOCUS[fam]);
    }

    EpRng rng;
    ep_rng_seed(&rng, ep_derive_seed(EP_MASTER_SEED, 105ULL, 205ULL));

    for (uint16_t i = 0U; i < EP_NUM_ENTITIES; ++i) {
        EpEntity *ent = &reg->entities[i];
        uint8_t eco = (uint8_t)(i / EP_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(i % EP_NUM_ROLES);
        uint64_t rv = ep_rng_next(&rng);

        ent->entity_id = i;
        ent->role_id = role_id;
        ent->ecosystem_id = eco;
        ent->viability_cls = (uint8_t)((rv >> 3) % 5U);
        ent->regen_priority_cls = (uint8_t)((rv >> 7) % 5U);
        ent->status = (uint8_t)((rv >> 11) % 3U);

        int32_t eco_base = reg->ecosystems[eco].lot_base_u;
        ent->accession_offer_u = eco_base + (int32_t)((rv >> 15) % 44U);
        ent->exchange_demand_u = 68 + (int32_t)((rv >> 21) % 62U) + (int32_t)(eco % 6U) * 4;
        ent->vault_cap_u = 20 + (int32_t)((rv >> 27) % 30U) + (int32_t)(reg->roles[role_id].tier * 2U);
        ent->viability_bp = 4800 + (int32_t)((rv >> 33) % 3800U) + (int32_t)(eco % 5U) * 160;
        snprintf(ent->id_str, sizeof(ent->id_str), "ENT_%04u", (unsigned)i);
    }
}

bool ep_registry_audit(const EpRegistry *reg, uint32_t *unused_roles,
                       uint32_t *min_role_use, uint32_t *min_eco_cnt,
                       uint32_t *dup_jobdesks) {
    uint32_t role_cnt[EP_NUM_ROLES] = {0};
    uint32_t eco_cnt[EP_NUM_ECOSYSTEMS] = {0};
    uint64_t jhashes[EP_NUM_ROLES] = {0};
    uint32_t dups = 0U;

    for (uint16_t i = 0U; i < EP_NUM_ENTITIES; ++i) {
        const EpEntity *e = &reg->entities[i];
        if (e->role_id < EP_NUM_ROLES) role_cnt[e->role_id]++;
        if (e->ecosystem_id < EP_NUM_ECOSYSTEMS) eco_cnt[e->ecosystem_id]++;
    }

    uint32_t unused = 0U;
    uint32_t min_r = EP_NUM_ENTITIES;
    for (uint16_t r = 0U; r < EP_NUM_ROLES; ++r) {
        if (role_cnt[r] == 0U) unused++;
        if (role_cnt[r] < min_r) min_r = role_cnt[r];
        jhashes[r] = ep_fnv1a64(reg->roles[r].jobdesk, strlen(reg->roles[r].jobdesk));
        for (uint16_t k = 0U; k < r; ++k) {
            if (jhashes[k] == jhashes[r] &&
                strcmp(reg->roles[k].jobdesk, reg->roles[r].jobdesk) == 0) {
                dups++;
            }
        }
    }

    uint32_t min_e = EP_NUM_ENTITIES;
    for (uint8_t ec = 0U; ec < EP_NUM_ECOSYSTEMS; ++ec) {
        if (eco_cnt[ec] < min_e) min_e = eco_cnt[ec];
    }

    *unused_roles = unused;
    *min_role_use = min_r;
    *min_eco_cnt = min_e;
    *dup_jobdesks = dups;
    return (unused == 0U) && (min_r >= 3U) && (min_e == EP_ENTITIES_PER_ECO) && (dups == 0U);
}
