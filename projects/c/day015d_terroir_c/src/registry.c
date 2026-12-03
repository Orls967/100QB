#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const char *TR_ECO_NAMES[TR_NUM_ECOSYSTEMS] = {
    "E00_NaturalForests",
    "E01_Plantations",
    "E02_Mangroves",
    "E03_AgroForestry",
    "E04_PeatSwamps",
    "E05_BambooGroves",
    "E06_DegradedLands",
    "E07_RiparianBuffers",
    "E08_UrbanForests",
    "E09_CommunityForests",
    "E10_MountainForests",
    "E11_SavannaWoodlands",
    "E12_CoastalShelterbelts",
    "E13_SeedOrchards",
    "E14_TimberConcessions",
    "E15_ReforestationNurseries",
    "E16_BufferPoolRegistries",
    "E17_VerificationAudits",
    "E18_FireWatchNetworks",
    "E19_IllegalLoggingPatrols",
    "E20_CarbonMarketDesks",
    "E21_InsuranceReservePools",
    "E22_RemoteSensingStations",
    "E23_LandTenureRegistries",
    "E24_BenefitSharingFunds",
    "E25_ProcessingMills",
    "E26_BiocharKilns",
    "E27_WoodProductsStorage",
    "E28_DroughtResponseTeams",
    "E29_PestOutbreakResponse"
};

static const char *TR_FAMILY_NAMES[TR_NUM_FAMILIES] = {
    "PengelolaHutan",
    "VerifikatorIndependen",
    "PengelolaKolamPenyangga",
    "PenilaiRisikoPembalikan",
    "PetugasRegistriKredit",
    "PenilaiTambahan",
    "PembeliKreditKarbon",
    "AnalisKebocoran",
    "AuditorPermanensi",
    "KoordinatorPatroli",
    "PengawasKebakaran",
    "PengelolaAsuransi",
    "AnalisPenginderaanJauh",
    "PencatatHakLahan",
    "PengelolaDanaManfaat",
    "PengukurStokBiomassa",
    "OperatorKilnBiochar",
    "PenyimpanProdukKayu",
    "KoordinatorKekeringan",
    "PenanganWabahHama",
    "PerancangDiversifikasi",
    "AuditorKepatuhanFederasi"
};

static const char *TR_TIER_LABELS[TR_ROLES_PER_FAMILY] = {
    "Junior", "Lapangan", "Madya", "Analis", "Senior",
    "Spesialis", "Koordinator", "Pengawas", "Lead", "Auditor",
    "KepalaUnit", "Arsitek", "Penasihat", "Direktur", "Utama"
};

static const char *TR_FAMILY_FOCUS[TR_NUM_FAMILIES] = {
    "kelola tegakan & stok karbon",
    "verifikasi proyek & audit lapangan",
    "alokasi & pencairan kolam penyangga",
    "skoring risiko kebakaran & tebang",
    "penerbitan & pembatalan nomor seri",
    "uji tambahan & baseline proyek",
    "penawaran & penyelesaian beli kredit",
    "pemodelan kebocoran lintas batas",
    "pemantauan permanensi multi-dekade",
    "patroli batas kawasan hutan",
    "deteksi dini & kesiapsiagaan api",
    "underwriting asuransi pembalikan",
    "kalibrasi tutupan kanopi satelit",
    "validasi hak guna & sengketa lahan",
    "distribusi manfaat ke masyarakat",
    "inventarisasi biomassa & akar",
    "pirolisis residu kayu ke biochar",
    "pelacakan karbon produk kayu awet",
    "mitigasi kekeringan & irigasi",
    "pengendalian hama tegakan hutan",
    "diversifikasi spesies & kelas umur",
    "audit kepatuhan aturan federasi"
};

const char *tr_eco_name(uint8_t eco_id) {
    if (eco_id >= TR_NUM_ECOSYSTEMS) return "E_UNKNOWN";
    return TR_ECO_NAMES[eco_id];
}

const char *tr_family_name(uint8_t fam_id) {
    if (fam_id >= TR_NUM_FAMILIES) return "F_UNKNOWN";
    return TR_FAMILY_NAMES[fam_id];
}

void tr_registry_init(TrRegistry *reg) {
    memset(reg, 0, sizeof(*reg));

    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        TrEcosystemSpec *es = &reg->ecosystems[e];
        es->ecosystem_id = e;
        snprintf(es->name, sizeof(es->name), "%s", TR_ECO_NAMES[e]);
        es->stock_base_u = 90 + (int32_t)((e * 11U) % 55U);
        es->reversal_sens_bp = 700 + (int32_t)((e * 137U) % 620U);
        es->leakage_bp = 280 + (int32_t)((e * 97U) % 410U);
        es->price_mult_bp = 8800 + (int32_t)((e * 263U) % 3400U);
        es->bench_issued_bp = 5400 + (int32_t)((e * 173U) % 1800U);
    }

    for (uint16_t r = 0U; r < TR_NUM_ROLES; ++r) {
        TrRole *rl = &reg->roles[r];
        uint8_t fam = (uint8_t)(r / TR_ROLES_PER_FAMILY);
        uint8_t tier = (uint8_t)(r % TR_ROLES_PER_FAMILY);
        rl->role_id = r;
        rl->family_id = fam;
        rl->tier = tier;
        rl->auth_cap_u = (uint16_t)(48U + tier * 10U + (fam % 5U) * 6U);
        rl->action_mask = (uint16_t)(TR_ACT_OFFER | TR_ACT_ISSUE | TR_ACT_QUEUE);
        if (fam == 2U || fam == 11U) rl->action_mask |= TR_ACT_BUFFER | TR_ACT_INSURE;
        if (fam == 1U || fam == 5U || fam == 8U || fam == 21U) rl->action_mask |= TR_ACT_VERIFY;
        if (fam == 9U || fam == 10U || fam == 18U || fam == 19U) rl->action_mask |= TR_ACT_PATROL;
        snprintf(rl->id_str, sizeof(rl->id_str), "R%03u", (unsigned)r);
        snprintf(rl->name, sizeof(rl->name), "%s_%s", TR_FAMILY_NAMES[fam], TR_TIER_LABELS[tier]);
        snprintf(rl->jobdesk, sizeof(rl->jobdesk), "R%03u:%s_%s:%s",
                 (unsigned)r, TR_FAMILY_NAMES[fam], TR_TIER_LABELS[tier], TR_FAMILY_FOCUS[fam]);
    }

    TrRng rng;
    tr_rng_seed(&rng, tr_derive_seed(TR_MASTER_SEED, 101ULL, 202ULL));

    for (uint16_t i = 0U; i < TR_NUM_ENTITIES; ++i) {
        TrEntity *ent = &reg->entities[i];
        uint8_t eco = (uint8_t)(i / TR_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(i % TR_NUM_ROLES);
        uint64_t rv = tr_rng_next(&rng);

        ent->entity_id = i;
        ent->role_id = role_id;
        ent->ecosystem_id = eco;
        ent->permanence_cls = (uint8_t)((rv >> 3) % 5U);
        ent->additionality_cls = (uint8_t)((rv >> 7) % 5U);
        ent->status = (uint8_t)((rv >> 11) % 3U);

        int32_t eco_base = reg->ecosystems[eco].stock_base_u;
        ent->carbon_offer_u = eco_base + (int32_t)((rv >> 15) % 45U);
        ent->credit_demand_u = 72 + (int32_t)((rv >> 21) % 64U) + (int32_t)(eco % 7U) * 4;
        ent->buffer_cap_u = 18 + (int32_t)((rv >> 27) % 32U) + (int32_t)(reg->roles[role_id].tier * 2U);
        ent->integrity_bp = 4200 + (int32_t)((rv >> 33) % 3600U) + (int32_t)(eco % 5U) * 180;
        snprintf(ent->id_str, sizeof(ent->id_str), "ENT_%04u", (unsigned)i);
    }
}

bool tr_registry_audit(const TrRegistry *reg, uint32_t *unused_roles,
                       uint32_t *min_role_use, uint32_t *min_eco_cnt,
                       uint32_t *dup_jobdesks) {
    uint32_t role_cnt[TR_NUM_ROLES] = {0};
    uint32_t eco_cnt[TR_NUM_ECOSYSTEMS] = {0};
    uint64_t jhashes[TR_NUM_ROLES] = {0};
    uint32_t dups = 0U;

    for (uint16_t i = 0U; i < TR_NUM_ENTITIES; ++i) {
        const TrEntity *e = &reg->entities[i];
        if (e->role_id < TR_NUM_ROLES) role_cnt[e->role_id]++;
        if (e->ecosystem_id < TR_NUM_ECOSYSTEMS) eco_cnt[e->ecosystem_id]++;
    }

    uint32_t unused = 0U;
    uint32_t min_r = TR_NUM_ENTITIES;
    for (uint16_t r = 0U; r < TR_NUM_ROLES; ++r) {
        if (role_cnt[r] == 0U) unused++;
        if (role_cnt[r] < min_r) min_r = role_cnt[r];
        jhashes[r] = tr_fnv1a64(reg->roles[r].jobdesk, strlen(reg->roles[r].jobdesk));
        for (uint16_t k = 0U; k < r; ++k) {
            if (jhashes[k] == jhashes[r] &&
                strcmp(reg->roles[k].jobdesk, reg->roles[r].jobdesk) == 0) {
                dups++;
            }
        }
    }

    uint32_t min_e = TR_NUM_ENTITIES;
    for (uint8_t ec = 0U; ec < TR_NUM_ECOSYSTEMS; ++ec) {
        if (eco_cnt[ec] < min_e) min_e = eco_cnt[ec];
    }

    *unused_roles = unused;
    *min_role_use = min_r;
    *min_eco_cnt = min_e;
    *dup_jobdesks = dups;
    return (unused == 0U) && (min_r >= 3U) && (min_e == TR_ENTITIES_PER_ECO) && (dups == 0U);
}
