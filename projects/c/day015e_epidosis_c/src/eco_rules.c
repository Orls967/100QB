#include "eco_rules.h"
#include <math.h>

/* Per-ecosystem viability, decay, transit loss, and regeneration rules (30 ecosystems). */
void ep_eco_eval_step(uint8_t eco_id, uint8_t dis, uint8_t dec,
                      uint8_t dem, uint8_t rule,
                      EpEcoStepAdjust *adj) {
    int32_t viab = 5600 + (int32_t)rule * 160 - (int32_t)dec * 150;
    int32_t decay_bp = 360 + (int32_t)dec * 70 + (int32_t)dis * 75;
    int32_t transit_bp = 190 + (int32_t)dis * 40 + (int32_t)dem * 15;
    int32_t regen_bp = 700 + (int32_t)rule * 120;
    uint16_t interval = 42U;

    switch (eco_id) {
        case 0:  /* E00_CerealBanks (S05 locked) */
            viab += 520; decay_bp -= 90; interval = 60U; break;
        case 1:  /* E01_TuberBanks (S05 locked) */
            viab -= 410; decay_bp += 180; transit_bp += 110; interval = 24U; break;
        case 2:  /* E02_FruitBanks (S05 locked) */
            viab -= 280; decay_bp += 140; regen_bp += 180; interval = 30U; break;
        case 3:  /* E03_WildRelatives (S05 locked) */
            viab += 260; decay_bp -= 50; transit_bp += 60; interval = 48U; break;
        case 4:  /* E04_LegumeBanks */
            viab += 410; decay_bp -= 70; interval = 54U; break;
        case 5:  /* E05_OilseedBanks */
            viab -= 160; decay_bp += 120; interval = 36U; break;
        case 6:  /* E06_ForageBanks */
            viab += 220; decay_bp -= 40; interval = 45U; break;
        case 7:  /* E07_MedicinalFloraBanks */
            viab -= 120; transit_bp += 80; interval = 32U; break;
        case 8:  /* E08_CryoMeristemVaults */
            viab += 680; decay_bp -= 180; regen_bp += 240; interval = 90U; break;
        case 9:  /* E09_FieldGenebanks */
            viab -= 340; decay_bp += (dis == 5U ? 320 : 120); interval = 20U; break;
        case 10: /* E10_InVitroCollections */
            viab += 190; transit_bp += 90; interval = 28U; break;
        case 11: /* E11_PollenVaults */
            viab -= 210; decay_bp += 150; interval = 25U; break;
        case 12: /* E12_ViabilityTestLabs */
            viab += 460; decay_bp -= 110; interval = 40U; break;
        case 13: /* E13_GerminationChambers */
            viab += 330; regen_bp += 210; interval = 38U; break;
        case 14: /* E14_MoistureControlRooms */
            viab += (dis == 1U ? -240 : 390); decay_bp -= 95; interval = 50U; break;
        case 15: /* E15_RegenerationPlots */
            regen_bp += 360; decay_bp += (dis == 5U ? 260 : 60); interval = 26U; break;
        case 16: /* E16_IsolationCages */
            viab += 280; regen_bp += 190; interval = 34U; break;
        case 17: /* E17_QuarantineGreenhouses */
            viab += 140; transit_bp -= 65; interval = 32U; break;
        case 18: /* E18_AccessionRegistries */
            viab += 310; transit_bp -= 75; interval = 48U; break;
        case 19: /* E19_PassportDataDesks */
            viab += 250; transit_bp -= 55; interval = 45U; break;
        case 20: /* E20_ExchangeClearinghouses */
            viab += 290; transit_bp -= (dis == 2U ? -160 : 85); interval = 40U; break;
        case 21: /* E21_DuplicateSafetyVaults */
            viab += 590; decay_bp -= 160; interval = 75U; break;
        case 22: /* E22_ColdChainCouriers */
            transit_bp += (dis == 2U || dis == 4U) ? 240 : -90; interval = 35U; break;
        case 23: /* E23_PackingDespatchHubs */
            transit_bp += (dis == 6U ? 260 : -70); interval = 36U; break;
        case 24: /* E24_CommunitySeedHouses */
            viab -= 180; regen_bp += 140; interval = 30U; break;
        case 25: /* E25_DrylandSeedStores */
            viab += 160; decay_bp += (dis == 4U ? 190 : -40); interval = 42U; break;
        case 26: /* E26_HighlandSeedStores */
            viab += 340; decay_bp -= 85; interval = 52U; break;
        case 27: /* E27_CoastalSeedStores */
            viab -= 150; decay_bp += (dis == 1U ? 220 : 80); interval = 34U; break;
        case 28: /* E28_BackupPowerStations */
            viab += (dis == 0U ? 320 : 210); decay_bp -= 120; interval = 44U; break;
        case 29: /* E29_PathogenScreeningLabs */
            viab += (dis == 3U ? 350 : 240); transit_bp -= 80; interval = 38U; break;
        default:
            break;
    }

    if (viab < 1500) viab = 1500;
    if (decay_bp < 100) decay_bp = 100;
    if (transit_bp < 60) transit_bp = 60;
    if (regen_bp < 200) regen_bp = 200;

    adj->eff_viability_bp = viab;
    adj->eco_decay_bp = decay_bp;
    adj->eco_transit_bp = transit_bp;
    adj->eco_regen_boost_bp = regen_bp;
    adj->regen_interval_steps = interval;
}

void ep_eco_get_storage_rule(uint8_t eco_id, uint8_t rule, EpEcoStorageRule *out) {
    out->eco_id = eco_id;
    out->min_viability_bp = 5800 + (int32_t)rule * 180 + (int32_t)(eco_id % 4U) * 120;
    out->dup_backup_bp = 2000 + (int32_t)rule * 220;
    out->max_transit_loss_bp = 800 - (int32_t)(eco_id % 5U) * 60;
    out->test_cadence_steps = (uint16_t)(30U + (eco_id % 6U) * 5U);
    if (eco_id == 0U || eco_id == 8U || eco_id == 21U) {
        out->dup_backup_bp += 500;
    }
}

bool ep_eco_viability_pass(const EpEntity *ent, uint8_t rule) {
    if (!ent) return false;
    EpEcoStorageRule sr;
    ep_eco_get_storage_rule(ent->ecosystem_id, rule, &sr);
    return ent->viability_bp >= sr.min_viability_bp;
}

int32_t ep_eco_transit_loss_bp(uint8_t eco_id, uint8_t dis, uint8_t pol) {
    int32_t base = 160 + (int32_t)(eco_id % 6U) * 35 + (int32_t)dis * 28;
    if (eco_id == 1U || eco_id == 2U) base += 120;
    if (eco_id == 22U || eco_id == 23U) base -= 60;
    if (pol == 3U || pol == 7U) base = (base * 68) / 100;
    if (pol == 8U) base = (base * 60) / 100;
    if (base < 40) base = 40;
    return base;
}

int32_t ep_eco_regen_recovery_bp(int32_t cur_viab_bp, uint8_t eco_id, uint8_t pol) {
    int32_t boost = 850 + (int32_t)(eco_id % 5U) * 90;
    if (pol == 1U) boost += 650;
    if (pol == 2U) boost += 420;
    if (pol == 8U) boost += 550;
    int32_t next_v = cur_viab_bp + boost;
    if (next_v > 9800) next_v = 9800;
    return next_v;
}

bool ep_eco_benchmark_ok(const EpRegistry *reg, const double eco_fulfill_ratios[EP_NUM_ECOSYSTEMS]) {
    uint32_t ok_cnt = 0U;
    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        double b = (double)reg->ecosystems[e].bench_fulfill_bp / 10000.0;
        if (eco_fulfill_ratios[e] >= 0.15 && eco_fulfill_ratios[e] <= 0.98 && fabs(eco_fulfill_ratios[e] - b) < 0.45) {
            ok_cnt++;
        }
    }
    return ok_cnt == EP_NUM_ECOSYSTEMS;
}

uint32_t ep_eco_distinct_count(const double eco_fulfill_ratios[EP_NUM_ECOSYSTEMS]) {
    uint32_t distinct = 0U;
    for (uint8_t i = 0U; i < EP_NUM_ECOSYSTEMS; ++i) {
        bool uniq = true;
        for (uint8_t j = 0U; j < i; ++j) {
            if (fabs(eco_fulfill_ratios[i] - eco_fulfill_ratios[j]) < 1e-4) {
                uniq = false;
                break;
            }
        }
        if (uniq) distinct++;
    }
    return distinct;
}

const char *ep_disturbance_name(uint8_t dis) {
    static const char *names[EP_NUM_DISTURBANCES] = {
        "D0_PowerOutage", "D1_MoistureBreach", "D2_TransitDelay",
        "D3_PathogenContam", "D4_HeatSpike", "D5_RegenPlotFlood",
        "D6_PackingFailure", "D7_DemandSurge", "D8_LabBacklog", "D9_CompoundShock"
    };
    return (dis < EP_NUM_DISTURBANCES) ? names[dis] : "D_UNKNOWN";
}

const char *ep_decay_regime_name(uint8_t dec) {
    static const char *names[EP_NUM_DECAYS] = {
        "V0_UltraSlow", "V1_CryoStable", "V2_LowDrift",
        "V3_Moderate", "V4_Standard", "V5_Elevated",
        "V6_HumidStress", "V7_FastDecay", "V8_RapidDecay"
    };
    return (dec < EP_NUM_DECAYS) ? names[dec] : "V_UNKNOWN";
}

const char *ep_demand_regime_name(uint8_t dem) {
    static const char *names[EP_NUM_DEMANDS] = {
        "M0_LowBaseline", "M1_Moderate", "M2_Standard",
        "M3_Elevated", "M4_AcuteRequest"
    };
    return (dem < EP_NUM_DEMANDS) ? names[dem] : "M_UNKNOWN";
}

const char *ep_rule_name(uint8_t rule) {
    static const char *names[EP_NUM_RULES] = {
        "R0_FixedCycle", "R1_ThresholdTrigger", "R2_SafetyDuplicate",
        "R3_ExchangePriority", "R4_SharedTesting", "R5_JointFederation"
    };
    return (rule < EP_NUM_RULES) ? names[rule] : "R_UNKNOWN";
}
