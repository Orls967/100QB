#include "forage.hpp"
#include "scenarios.hpp"

namespace allmend {

CapacityProfile capacity_profile(uint8_t cap_level, uint8_t policy, bool placebo_zero) noexcept {
    CapacityProfile p{};
    switch (cap_level) {
        case 0: p = {4200, 7200, 320, 48, 22}; break;
        case 1: p = {5400, 9000, 460, 64, 30}; break;
        case 2: p = {6800, 11200, 620, 82, 38}; break;
        default: p = {8400, 13600, 800, 104, 48}; break;
    }
    if (!placebo_zero) {
        if (policy == 3) {
            p.max_forage_cap = (p.max_forage_cap * 120) / 100;
            p.water_flow_cap = (p.water_flow_cap * 135) / 100;
        } else if (policy == 8) {
            p.max_forage_cap = (p.max_forage_cap * 114) / 100;
            p.water_flow_cap = (p.water_flow_cap * 124) / 100;
        }
    }
    return p;
}

bool is_disruption_active(uint8_t disr, int tick) noexcept {
    int cyc = tick % CYCLE_TICKS;
    switch (disr) {
        case 1: return cyc >= 30 && cyc < 80; // D1_SummerDrought (50 ticks/cycle)
        case 2: return cyc >= 40 && cyc < 80; // D2_TrespassWave (40 ticks/cycle)
        case 3: return tick < 420 && cyc >= 50 && cyc < 90; // D3_WaterPointDryup
        case 4: return tick >= 95 && tick < 120; // D4_EarlyFrost
        case 5: return tick >= 220 && tick < 330; // D5_FenceBreach
        case 6: return tick < 420 && cyc >= 25 && cyc < 55; // D6_HerdDiseaseQuarantine
        case 7: return tick >= 120 && tick < 150; // D7_HayShortage
        case 8: return tick >= 210 && tick < 300; // D8_TrailLandslide
        case 9: return (cyc >= 30 && cyc < 80); // D9_CompoundDroughtTrespass
        default: return false;
    }
}

double cluster_drought_multiplier(uint8_t disr, uint8_t grow_regime, int cluster, int tick) noexcept {
    double mult = 1.0;
    bool active = is_disruption_active(disr, tick);
    if (grow_regime == 4 && cluster < 2) {
        mult *= 0.78;
    }
    if (active && (disr == 1 || disr == 9)) {
        mult *= (cluster < 4) ? 0.52 : 0.62;
    }
    if (active && disr == 3 && (cluster == 0 || cluster == 2)) {
        mult *= 0.75;
    }
    if (active && disr == 8 && cluster >= 8) {
        mult *= 0.60;
    }
    return mult;
}

double hay_reserve_buffer_factor(uint8_t disr, uint8_t policy, bool placebo_zero, int tick) noexcept {
    double fac = 1.0;
    if (is_disruption_active(disr, tick) && disr == 7) {
        fac *= 0.60;
    }
    if (!placebo_zero) {
        if (policy == 7) fac *= 1.30;
        else if (policy == 3) fac *= 1.15;
        else if (policy == 8) fac *= 1.10;
    }
    return fac;
}

} // namespace allmend
