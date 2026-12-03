#include "eco_rules.h"
#include <math.h>

/* Per-ecosystem eligibility, reversal sensitivity, price, leakage, and buffer rules (30 ecosystems). */
void tr_eco_eval_step(uint8_t eco_id, uint8_t dis, uint8_t rev,
                      uint8_t price_reg, uint8_t rule,
                      TrEcoStepAdjust *adj) {
    int32_t integ = 5200 + (int32_t)rule * 180 - (int32_t)rev * 140;
    int32_t rev_bp = 420 + (int32_t)rev * 75 + (int32_t)dis * 85;
    int32_t price_bp = 9000 + (int32_t)price_reg * 650;
    int32_t buf_bp = 1600 + (int32_t)rule * 140;
    int32_t leak_bp = 320 + (int32_t)dis * 45;
    uint16_t horizon = 30U;

    switch (eco_id) {
        case 0:  /* E00_NaturalForests */
            integ += 540; buf_bp += 180; leak_bp -= 40; horizon = 50U; break;
        case 1:  /* E01_Plantations */
            integ -= 360; rev_bp += 140; price_bp -= 450; leak_bp += 120; horizon = 25U; break;
        case 2:  /* E02_Mangroves */
            integ += 620; price_bp += 750; rev_bp -= 90; leak_bp -= 60; horizon = 60U; break;
        case 3:  /* E03_AgroForestry */
            integ += 180; buf_bp += 220; leak_bp += 40; horizon = 30U; break;
        case 4:  /* E04_PeatSwamps */
            rev_bp += (dis == 0U || dis == 1U) ? 460 : 190;
            price_bp += 420; buf_bp += 380; leak_bp += 90; horizon = 80U; break;
        case 5:  /* E05_BambooGroves */
            integ += 110; rev_bp -= 130; price_bp -= 220; horizon = 20U; break;
        case 6:  /* E06_DegradedLands */
            integ -= 520; buf_bp += 440; rev_bp += 160; leak_bp += 140; horizon = 35U; break;
        case 7:  /* E07_RiparianBuffers */
            integ += 310; rev_bp -= (dis == 8U ? -240 : 110); horizon = 40U; break;
        case 8:  /* E08_UrbanForests */
            price_bp += 510; integ -= 140; leak_bp -= 80; horizon = 30U; break;
        case 9:  /* E09_CommunityForests */
            integ += 290; rev_bp -= (dis == 6U ? -280 : 120); horizon = 40U; break;
        case 10: /* E10_MountainForests */
            integ += 380; rev_bp += (dis == 3U ? 260 : -60); horizon = 55U; break;
        case 11: /* E11_SavannaWoodlands */
            rev_bp += (dis == 0U ? 320 : 110); integ -= 190; horizon = 25U; break;
        case 12: /* E12_CoastalShelterbelts */
            rev_bp += (dis == 3U || dis == 8U) ? 280 : -80; price_bp += 240; horizon = 45U; break;
        case 13: /* E13_SeedOrchards */
            integ += 220; buf_bp += 190; horizon = 35U; break;
        case 14: /* E14_TimberConcessions */
            integ -= 440; rev_bp += (dis == 4U ? 360 : 150); leak_bp += 210; horizon = 25U; break;
        case 15: /* E15_ReforestationNurseries */
            integ += 150; price_bp += 180; horizon = 20U; break;
        case 16: /* E16_BufferPoolRegistries */
            buf_bp += 560; integ += 260; leak_bp -= 90; horizon = 100U; break;
        case 17: /* E17_VerificationAudits */
            integ += 490; rev_bp -= 110; leak_bp -= 110; horizon = 50U; break;
        case 18: /* E18_FireWatchNetworks */
            rev_bp -= (dis == 0U ? 280 : 140); horizon = 30U; break;
        case 19: /* E19_IllegalLoggingPatrols */
            rev_bp -= (dis == 4U ? 310 : 130); leak_bp -= 70; horizon = 30U; break;
        case 20: /* E20_CarbonMarketDesks */
            price_bp += (dis == 5U ? -550 : 480); horizon = 30U; break;
        case 21: /* E21_InsuranceReservePools */
            buf_bp += 490; rev_bp -= 150; horizon = 75U; break;
        case 22: /* E22_RemoteSensingStations */
            integ += 360; rev_bp -= 95; leak_bp -= 65; horizon = 40U; break;
        case 23: /* E23_LandTenureRegistries */
            integ += (dis == 6U ? -290 : 340); horizon = 60U; break;
        case 24: /* E24_BenefitSharingFunds */
            integ += 270; rev_bp -= 120; horizon = 40U; break;
        case 25: /* E25_ProcessingMills */
            integ -= 280; price_bp -= 310; leak_bp += 160; horizon = 20U; break;
        case 26: /* E26_BiocharKilns */
            integ += 420; rev_bp -= 210; price_bp += 620; horizon = 100U; break;
        case 27: /* E27_WoodProductsStorage */
            integ += 240; rev_bp -= 170; horizon = 50U; break;
        case 28: /* E28_DroughtResponseTeams */
            rev_bp -= (dis == 1U ? 290 : 100); horizon = 30U; break;
        case 29: /* E29_PestOutbreakResponse */
            rev_bp -= (dis == 2U ? 300 : 100); horizon = 30U; break;
        default:
            break;
    }

    if (integ < 1200) integ = 1200;
    if (rev_bp < 120) rev_bp = 120;
    if (price_bp < 2500) price_bp = 2500;
    if (buf_bp < 600) buf_bp = 600;
    if (leak_bp < 60) leak_bp = 60;

    adj->eff_integrity_bp = integ;
    adj->eco_reversal_bp = rev_bp;
    adj->eco_price_bp = price_bp;
    adj->eco_buffer_bp = buf_bp;
    adj->leakage_deduction_bp = leak_bp;
    adj->permanence_horizon_yr = horizon;
}

void tr_eco_get_policy_rule(uint8_t eco_id, uint8_t rule, TrEcoPolicyRule *out) {
    out->eco_id = eco_id;
    out->min_additionality_cls = (rule == 1U) ? 2 : 1;
    out->min_permanence_cls = (rule == 1U || rule == 5U) ? 2 : 1;
    out->base_buffer_bp = 1800 + (int32_t)rule * 200 + (int32_t)(eco_id % 5U) * 120;
    out->max_reversal_cap_bp = 4200 - (int32_t)(eco_id % 4U) * 250;
    out->drawdown_priority = (int32_t)(1U + (eco_id % 6U));
    if (eco_id == 4U || eco_id == 2U) {
        out->base_buffer_bp += 400;
        out->drawdown_priority = 1;
    } else if (eco_id == 16U || eco_id == 21U) {
        out->base_buffer_bp += 600;
        out->drawdown_priority = 2;
    }
}

bool tr_eco_additionality_ok(const TrEntity *ent, uint8_t rule) {
    if (!ent) return false;
    TrEcoPolicyRule pr;
    tr_eco_get_policy_rule(ent->ecosystem_id, rule, &pr);
    if ((int32_t)ent->additionality_cls < pr.min_additionality_cls) return false;
    if ((int32_t)ent->permanence_cls < pr.min_permanence_cls) return false;
    return ent->integrity_bp >= 3600;
}

int32_t tr_eco_leakage_penalty_bp(uint8_t eco_id, uint8_t dis, uint8_t pol) {
    int32_t base = 240 + (int32_t)(eco_id % 7U) * 45 + (int32_t)dis * 30;
    if (eco_id == 14U || eco_id == 25U) base += 180;
    if (eco_id == 16U || eco_id == 17U) base -= 90;
    if (pol == 2U || pol == 6U) base = (base * 70) / 100;
    if (pol == 8U) base = (base * 65) / 100;
    if (base < 50) base = 50;
    return base;
}

int32_t tr_eco_buffer_drawdown_u(int32_t reversed_u, int32_t pool_avail_u,
                                 uint8_t eco_id, uint8_t pol) {
    if (reversed_u <= 0 || pool_avail_u <= 0) return 0;
    int32_t cov_bp = 7200 + (int32_t)(eco_id % 5U) * 200;
    if (pol == 1U) cov_bp += 1800;
    if (pol == 5U) cov_bp += 1200;
    if (pol == 8U) cov_bp += 1500;
    if (cov_bp > 9800) cov_bp = 9800;
    int32_t claim = (reversed_u * cov_bp) / 10000;
    return (claim < pool_avail_u) ? claim : pool_avail_u;
}

uint16_t tr_eco_permanence_horizon_years(uint8_t eco_id, uint8_t perm_cls) {
    TrEcoStepAdjust adj;
    tr_eco_eval_step(eco_id, 0U, 0U, 2U, 0U, &adj);
    uint16_t bonus = (uint16_t)perm_cls * 5U;
    return (uint16_t)(adj.permanence_horizon_yr + bonus);
}

const char *tr_disturbance_name(uint8_t dis) {
    static const char *names[TR_NUM_DISTURBANCES] = {
        "D0_KebakaranBesar",
        "D1_KekeringanPanjang",
        "D2_WabahHama",
        "D3_Badai",
        "D4_PenebanganIlegalMasif",
        "D5_HargaKarbonAnjlok",
        "D6_SengketaLahan",
        "D7_GagalVerifikasiMassal",
        "D8_Banjir",
        "D9_Kombinasi"
    };
    return (dis < TR_NUM_DISTURBANCES) ? names[dis] : "D_UNKNOWN";
}

const char *tr_reversal_regime_name(uint8_t rev) {
    static const char *names[TR_NUM_REVERSALS] = {
        "R0_LowBaseline", "R1_MildSeasonal", "R2_ModerateFire",
        "R3_ElevatedDrought", "R4_HighCompound", "R5_SevereCanopy",
        "R6_ChronicEncroach", "R7_AcuteMultiHazard", "R8_ExtremeCompound"
    };
    return (rev < TR_NUM_REVERSALS) ? names[rev] : "R_UNKNOWN";
}

const char *tr_price_regime_name(uint8_t prc) {
    static const char *names[TR_NUM_PRICES] = {
        "P0_DepressedFloor", "P1_SoftCompliance", "P2_BalancedMarket",
        "P3_TightIntegrity", "P4_PremiumRemoval"
    };
    return (prc < TR_NUM_PRICES) ? names[prc] : "P_UNKNOWN";
}

const char *tr_rule_name(uint8_t rule) {
    static const char *names[TR_NUM_RULES] = {
        "V0_StandardAudit", "V1_StrictAdditionality", "V2_DynamicBuffer",
        "V3_VintagePooling", "V4_FastTrackRegistry", "V5_JointFederation"
    };
    return (rule < TR_NUM_RULES) ? names[rule] : "V_UNKNOWN";
}

bool tr_eco_benchmark_ok(const TrRegistry *reg, const double eco_issued_ratios[TR_NUM_ECOSYSTEMS]) {
    uint32_t ok_cnt = 0U;
    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        double b = (double)reg->ecosystems[e].bench_issued_bp / 10000.0;
        if (eco_issued_ratios[e] >= 0.20 && eco_issued_ratios[e] <= 0.98 && fabs(eco_issued_ratios[e] - b) < 0.45) {
            ok_cnt++;
        }
    }
    return ok_cnt == TR_NUM_ECOSYSTEMS;
}

uint32_t tr_eco_distinct_count(const double eco_issued_ratios[TR_NUM_ECOSYSTEMS]) {
    uint32_t distinct = 0U;
    for (uint8_t i = 0U; i < TR_NUM_ECOSYSTEMS; ++i) {
        bool uniq = true;
        for (uint8_t j = 0U; j < i; ++j) {
            if (fabs(eco_issued_ratios[i] - eco_issued_ratios[j]) < 1e-4) {
                uniq = false;
                break;
            }
        }
        if (uniq) distinct++;
    }
    return distinct;
}
