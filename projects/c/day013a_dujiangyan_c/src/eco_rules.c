#include "eco_rules.h"

#include <math.h>
#include <string.h>

static double clamp_bp(double x) {
    if (x < 0.0) return 0.0;
    if (x > 10000.0) return 10000.0;
    return x;
}

DjEcoDomainEval dj_eval_ecosystem_domain_rule(const DjEcosystemSpec *eco,
                                              const DjWaterLedger *l,
                                              int64_t qrej_kl,
                                              int64_t conflict_sum) {
    DjEcoDomainEval ev;
    memset(&ev, 0, sizeof(ev));
    ev.eco_id = eco->id;
    if (l->offered_kl <= 0) return ev;

    double off = (double)l->offered_kl;
    double util = (double)l->utilized_kl / off;
    double recy = (double)l->recycled_kl / off;
    double stor = (double)l->stored_kl / off;
    double loss = (double)l->lost_kl / off;
    double rejt = (double)l->rejected_kl / off;
    double qrej = (double)qrej_kl / off;
    double conf = (double)conflict_sum / (off + 1.0);

    double score = 0.0;
    double pen = 0.0;
    bool gate = true;

    switch (eco->id) {
        case 0: /* PaddyLowland: flood coverage & low salinity */
            score = (util * 0.72 + stor * 0.20 + recy * 0.08 - qrej * 0.30) * 10000.0;
            pen = (loss * 0.40 + qrej * 0.60) * 10000.0;
            gate = (util >= 0.35);
            break;
        case 1: /* PaddyTerraced: gravity return flow & seepage control */
            score = (util * 0.55 + recy * 0.32 + stor * 0.13 - loss * 0.25) * 10000.0;
            pen = (loss * 0.65 + rejt * 0.35) * 10000.0;
            gate = (recy >= 0.02);
            break;
        case 2: /* MaizeBelt: moisture index */
            score = (util * 0.68 + stor * 0.22 + (1.0 - qrej) * 0.10) * 10000.0;
            pen = (rejt * 0.50 + loss * 0.50) * 10000.0;
            gate = (util >= 0.30);
            break;
        case 3: /* SugarcaneEstate: seasonal peak demand */
            score = (util * 0.74 + stor * 0.18 + recy * 0.08 - conf * 0.15) * 10000.0;
            pen = (conf * 0.40 + rejt * 0.60) * 10000.0;
            gate = (util >= 0.32);
            break;
        case 4: /* PalmPlantation: canopy retention */
            score = (util * 0.62 + (1.0 - loss) * 0.22 + stor * 0.16) * 10000.0;
            pen = (loss * 0.55 + qrej * 0.45) * 10000.0;
            gate = (loss <= 0.35);
            break;
        case 5: /* RubberSmallholder: tapping stability */
            score = (util * 0.58 + (1.0 - qrej) * 0.24 + recy * 0.18) * 10000.0;
            pen = (qrej * 0.50 + loss * 0.50) * 10000.0;
            gate = (qrej <= 0.45);
            break;
        case 6: /* CoffeeHighland: strict clarity */
            score = ((1.0 - qrej) * 0.45 + util * 0.42 + recy * 0.13) * 10000.0;
            pen = (qrej * 0.80 + loss * 0.20) * 10000.0;
            gate = (qrej <= 0.35);
            break;
        case 7: /* CocoaAgroforest: shade evaporation reduction */
            score = (util * 0.56 + (1.0 - loss) * 0.28 + stor * 0.16) * 10000.0;
            pen = (loss * 0.70 + rejt * 0.30) * 10000.0;
            gate = (loss <= 0.30);
            break;
        case 8: /* TeaTerrace: ultra-strict salinity purity */
            score = ((1.0 - qrej) * 0.50 + util * 0.38 + (1.0 - loss) * 0.12) * 10000.0;
            pen = (qrej * 0.85 + conf * 0.15) * 10000.0;
            gate = (qrej <= 0.40);
            break;
        case 9: /* VegetableMarket: fast rotation & low turbidity */
            score = (util * 0.64 + (1.0 - qrej) * 0.24 + recy * 0.12) * 10000.0;
            pen = (qrej * 0.60 + rejt * 0.40) * 10000.0;
            gate = (util >= 0.28);
            break;
        case 10: /* OrchardCooperative: seasonal quota priority */
            score = (util * 0.60 + stor * 0.24 + recy * 0.16 - conf * 0.10) * 10000.0;
            pen = (conf * 0.50 + rejt * 0.50) * 10000.0;
            gate = (util >= 0.25);
            break;
        case 11: /* AquaculturePonds: exchange flow & salinity buffer */
            score = (util * 0.52 + recy * 0.30 + stor * 0.18 - qrej * 0.20) * 10000.0;
            pen = (qrej * 0.55 + loss * 0.45) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 12: /* LivestockWatering: high uptime continuity */
            score = (util * 0.70 + stor * 0.20 + (1.0 - rejt) * 0.10) * 10000.0;
            pen = (rejt * 0.70 + conf * 0.30) * 10000.0;
            gate = (util >= 0.30);
            break;
        case 13: /* GreenhouseHydroponic: EC compliance & high reuse */
            score = ((1.0 - qrej) * 0.42 + recy * 0.34 + util * 0.24) * 10000.0;
            pen = (qrej * 0.90 + loss * 0.10) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 14: /* UrbanParks: high reuse share */
            score = (recy * 0.44 + util * 0.40 + stor * 0.16) * 10000.0;
            pen = (loss * 0.50 + rejt * 0.50) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 15: /* PeriUrbanGardens: flexible turn rotation */
            score = (util * 0.58 + recy * 0.26 + (1.0 - conf) * 0.16) * 10000.0;
            pen = (conf * 0.45 + rejt * 0.55) * 10000.0;
            gate = (util >= 0.20);
            break;
        case 16: /* ReservoirOps: large storage buffer */
            score = (stor * 0.42 + util * 0.40 + (1.0 - loss) * 0.18) * 10000.0;
            pen = (loss * 0.60 + rejt * 0.40) * 10000.0;
            gate = (stor >= 0.01 || util >= 0.25);
            break;
        case 17: /* MainCanalNetwork: conveyance efficiency */
            score = (util * 0.66 + (1.0 - loss) * 0.24 + stor * 0.10) * 10000.0;
            pen = (loss * 0.75 + conf * 0.25) * 10000.0;
            gate = (loss <= 0.35);
            break;
        case 18: /* PumpingStations: lift availability */
            score = (util * 0.68 + stor * 0.18 + (1.0 - rejt) * 0.14) * 10000.0;
            pen = (rejt * 0.60 + loss * 0.40) * 10000.0;
            gate = (util >= 0.25);
            break;
        case 19: /* GroundwaterWells: drawdown balance */
            score = (stor * 0.36 + util * 0.48 + recy * 0.16) * 10000.0;
            pen = (loss * 0.30 + rejt * 0.70) * 10000.0;
            gate = (util >= 0.20);
            break;
        case 20: /* RainwaterHarvest: clean capture */
            score = ((1.0 - qrej) * 0.38 + stor * 0.32 + util * 0.30) * 10000.0;
            pen = (loss * 0.50 + qrej * 0.50) * 10000.0;
            gate = (qrej <= 0.40);
            break;
        case 21: /* RechargeBasins: infiltration & reuse */
            score = (stor * 0.38 + recy * 0.34 + util * 0.28) * 10000.0;
            pen = (rejt * 0.60 + loss * 0.40) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 22: /* WetlandBuffer: turbidity filtration */
            score = (recy * 0.38 + (1.0 - qrej) * 0.32 + stor * 0.30) * 10000.0;
            pen = (qrej * 0.50 + loss * 0.50) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 23: /* DeltaDistributaries: tail equity */
            score = (util * 0.62 + (1.0 - qrej) * 0.22 + recy * 0.16 - conf * 0.20) * 10000.0;
            pen = (qrej * 0.55 + conf * 0.45) * 10000.0;
            gate = (util >= 0.15);
            break;
        case 24: /* EstuarySalinity: salt barrier */
            score = ((1.0 - qrej) * 0.52 + util * 0.32 + recy * 0.16) * 10000.0;
            pen = (qrej * 0.80 + rejt * 0.20) * 10000.0;
            gate = (qrej <= 0.75);
            break;
        case 25: /* TidalGates: periodic seal */
            score = ((1.0 - qrej) * 0.46 + stor * 0.24 + util * 0.30) * 10000.0;
            pen = (qrej * 0.70 + loss * 0.30) * 10000.0;
            gate = (qrej <= 0.75);
            break;
        case 26: /* HighlandSprings: top quality baseflow */
            score = ((1.0 - qrej) * 0.50 + util * 0.38 + (1.0 - loss) * 0.12) * 10000.0;
            pen = (qrej * 0.70 + loss * 0.30) * 10000.0;
            gate = (qrej <= 0.30);
            break;
        case 27: /* KarstSprings: conduit seepage */
            score = (util * 0.54 + (1.0 - qrej) * 0.30 + stor * 0.16 - loss * 0.20) * 10000.0;
            pen = (loss * 0.65 + qrej * 0.35) * 10000.0;
            gate = (loss <= 0.35);
            break;
        case 28: /* VolcanicSprings: stable mineral baseflow */
            score = ((1.0 - qrej) * 0.48 + util * 0.38 + stor * 0.14) * 10000.0;
            pen = (qrej * 0.65 + loss * 0.35) * 10000.0;
            gate = (qrej <= 0.30);
            break;
        case 29: /* DrylandRainfed: deficit mitigation */
            score = (util * 0.65 + stor * 0.22 + recy * 0.13) * 10000.0;
            pen = (rejt * 0.55 + loss * 0.45) * 10000.0;
            gate = (util >= 0.15);
            break;
        case 30: /* WaterUserAssociations: compliance & mediation */
            score = (util * 0.56 + recy * 0.24 + (1.0 - conf) * 0.20) * 10000.0;
            pen = (conf * 0.60 + rejt * 0.40) * 10000.0;
            gate = (util >= 0.20);
            break;
        case 31: /* HydropowerCoupling: non-consumptive return flow */
            score = (recy * 0.46 + util * 0.34 + stor * 0.20) * 10000.0;
            pen = (loss * 0.50 + rejt * 0.50) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 32: /* IndustrialIntake: mandatory reuse */
            score = (recy * 0.42 + util * 0.40 + (1.0 - qrej) * 0.18) * 10000.0;
            pen = (qrej * 0.50 + rejt * 0.50) * 10000.0;
            gate = (recy >= 0.01);
            break;
        case 33: /* MunicipalSupply: highest reliability */
            score = (util * 0.66 + (1.0 - qrej) * 0.24 + stor * 0.10) * 10000.0;
            pen = (qrej * 0.75 + rejt * 0.25) * 10000.0;
            gate = (util >= 0.25);
            break;
        case 34: /* FloodRetention: peak shaving storage */
            score = (stor * 0.45 + util * 0.35 + recy * 0.20) * 10000.0;
            pen = (rejt * 0.65 + loss * 0.35) * 10000.0;
            gate = (stor >= 0.01 || util >= 0.20);
            break;
        case 35: /* DroughtReserve: strategic reserve release */
            score = (stor * 0.48 + util * 0.36 + (1.0 - loss) * 0.16) * 10000.0;
            pen = (loss * 0.50 + rejt * 0.50) * 10000.0;
            gate = (stor >= 0.01 || util >= 0.20);
            break;
        case 36: /* WastewaterReuse: maximum recovery */
            score = (recy * 0.52 + util * 0.32 + (1.0 - qrej) * 0.16) * 10000.0;
            pen = (rejt * 0.60 + loss * 0.40) * 10000.0;
            gate = (recy >= 0.02);
            break;
        case 37: /* DesalinationPlants: brine & salinity control */
            score = ((1.0 - qrej) * 0.44 + util * 0.36 + recy * 0.20) * 10000.0;
            pen = (qrej * 0.60 + loss * 0.40) * 10000.0;
            gate = (util >= 0.20);
            break;
        case 38: /* FogHarvest: pure low-loss yield */
            score = ((1.0 - qrej) * 0.46 + (1.0 - loss) * 0.28 + util * 0.26) * 10000.0;
            pen = (loss * 0.60 + qrej * 0.40) * 10000.0;
            gate = (loss <= 0.30);
            break;
        default: /* 39: SedimentManagement: turbidity trap */
            score = ((1.0 - qrej) * 0.42 + util * 0.38 + stor * 0.20) * 10000.0;
            pen = (qrej * 0.70 + rejt * 0.30) * 10000.0;
            gate = (util >= 0.20);
            break;
    }

    ev.primary_score_bp = clamp_bp(score);
    ev.secondary_penalty_bp = clamp_bp(pen);
    ev.effective_efficiency = (util + recy * 0.6 + stor * 0.4);
    ev.domain_gate_passed = gate;
    return ev;
}

bool dj_verify_all_40_eco_domain_rules(const DjRegistry *reg) {
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        DjWaterLedger l = {10000, 6200, 1200, 800, 700, 1100};
        if (!dj_ledger_is_balanced(&l)) return false;
        DjEcoDomainEval ev = dj_eval_ecosystem_domain_rule(&reg->ecosystems[e], &l, 400, 200);
        if (!isfinite(ev.primary_score_bp) || !isfinite(ev.secondary_penalty_bp)) return false;
        if (ev.primary_score_bp <= 0.0 || ev.primary_score_bp > 10000.0) return false;
    }
    return true;
}
