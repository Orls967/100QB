#include "forest.h"
#include "scenarios.h"
#include <math.h>

IriaiCapProfile iriai_cap_profile(uint8_t cap_level, uint8_t policy, int placebo_zero) {
    IriaiCapProfile p;
    switch (cap_level) {
        case 0: p = (IriaiCapProfile){4200, 7400, 32, 22}; break;
        case 1: p = (IriaiCapProfile){5400, 9200, 44, 30}; break;
        case 2: p = (IriaiCapProfile){6800, 11400, 58, 38}; break;
        default: p = (IriaiCapProfile){8400, 13800, 74, 48}; break;
    }
    if (!placebo_zero) {
        if (policy == 3) {
            p.max_wood_cap = (p.max_wood_cap * 122) / 100;
            p.depot_quota_cap = (p.depot_quota_cap * 128) / 100;
        } else if (policy == 8) {
            p.max_wood_cap = (p.max_wood_cap * 115) / 100;
            p.depot_quota_cap = (p.depot_quota_cap * 118) / 100;
        }
    }
    return p;
}

int iriai_disruption_active(uint8_t disr, int tick) {
    int cyc = tick % IRIAI_CYCLE_TICKS;
    switch (disr) {
        case 1: return cyc >= 30 && cyc < 80; // D1_ColdFuelSurge
        case 2: return cyc >= 40 && cyc < 80; // D2_PoachingWave
        case 3: return tick < 420 && cyc >= 50 && cyc < 90; // D3_DrySpellDieback
        case 4: return tick >= 10 && tick < 120; // D4_BarkBeetlePest
        case 5: return tick >= 220 && tick < 330; // D5_TrailWashout
        case 6: return tick < 420 && cyc >= 25 && cyc < 55; // D6_BrushFireEdge
        case 7: return tick >= 120 && tick < 150; // D7_NurseryShortfall
        case 8: return tick >= 210 && tick < 300; // D8_RangerShortage
        case 9: return cyc >= 30 && cyc < 80; // D9_CompoundColdPoach
        default: return 0;
    }
}

IriaiForestOut iriai_regenerate_and_harvest_wood(const IriaiForestIn* in, IriaiForestState* st) {
    int cyc = in->tick % IRIAI_CYCLE_TICKS;
    if (in->fuel_regime == 7) cyc = (in->tick + 15) % IRIAI_CYCLE_TICKS;
    int is_peak = cyc < IRIAI_PEAK_TICKS;

    double phase = (double)cyc / (double)IRIAI_CYCLE_TICKS;
    double wave = 0.60 + 0.40 * sin(2.0 * 3.14159265358979323846 * phase);

    double regen_mult = 1.0;
    switch (in->regen_regime) {
        case 0: regen_mult = 1.24; break;
        case 1: regen_mult = 1.00; break;
        case 2: regen_mult = 0.85 + 0.35 * wave; break;
        case 3: regen_mult = (in->weather_shock < -1.1) ? 0.58 : 0.96; break;
        default: regen_mult = 0.88; break;
    }

    int disr_on = iriai_disruption_active(in->disruption, in->tick);
    if (disr_on && (in->disruption == 3 || in->disruption == 4)) regen_mult *= 0.58;
    if (disr_on && in->disruption == 6) regen_mult *= 0.70;

    double base_regrow = is_peak ? 760.0 : 860.0;
    int64_t regrown = (int64_t)llround(base_regrow * regen_mult * (0.90 + 0.20 * in->noise_u)) + in->replant_boost;
    if (regrown < 0) regrown = 0;

    int64_t headroom = in->max_wood_cap - in->standing_wood;
    if (headroom < 0) headroom = 0;
    if (regrown > headroom) regrown = headroom;

    int64_t avail = in->standing_wood + regrown;
    int64_t want_harvest = in->supplied_fuel * 14;
    if (!in->placebo_zero && in->policy == 1 && avail < (in->max_wood_cap * 48) / 100) {
        want_harvest = (want_harvest * 86) / 100;
    }

    int64_t harvested = want_harvest < avail ? want_harvest : avail;
    int64_t after_harv = avail - harvested;

    double poach_base = (is_peak ? 28.0 : 12.0) + (double)in->fuel_regime * 1.8;
    if (disr_on && (in->disruption == 2 || in->disruption == 9)) poach_base *= 2.35;
    if (disr_on && in->disruption == 1) poach_base *= 1.20;
    if (!in->placebo_zero) {
        if (in->policy == 2) poach_base *= 0.62;
        else if (in->policy == 1) poach_base *= 0.78;
        else if (in->policy == 4) poach_base *= 0.72;
        else if (in->policy == 3) poach_base *= 0.88;
        else if (in->policy == 8) poach_base *= 0.66;
    }
    int64_t poached = (int64_t)llround(poach_base + (in->noise_u - 0.5) * 8.0);
    if (poached < 0) poached = 0;
    if (poached > after_harv) poached = after_harv;

    int64_t new_stock = avail - harvested - poached;
    double depl = 1.0 - ((double)new_stock / (in->max_wood_cap > 0 ? (double)in->max_wood_cap : 1.0));
    if (depl < 0.0) depl = 0.0;
    if (depl > 1.0) depl = 1.0;
    double ws_risk = depl * (disr_on && in->disruption == 3 ? 1.15 : 0.85);
    if (ws_risk > 1.0) ws_risk = 1.0;

    for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
        double cf = (in->regen_regime == 4 && c < 2) ? 0.78 : 1.0;
        st->cluster_stock[c] = ((double)new_stock / IRIAI_NUM_CLUSTERS) * cf;
        if (depl > 0.55) st->recovery_streak[c]++;
        else if (st->recovery_streak[c] > 0) st->recovery_streak[c]--;
    }

    return (IriaiForestOut){regrown, harvested, poached, new_stock, depl, ws_risk, is_peak};
}
