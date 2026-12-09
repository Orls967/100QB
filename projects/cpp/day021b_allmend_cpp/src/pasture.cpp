#include "pasture.hpp"
#include "forage.hpp"
#include "scenarios.hpp"
#include <algorithm>
#include <cmath>

namespace allmend {

PastureStepOutput GrowAndGrazePasture(const PastureStepInput& in, PastureState& st) {
    int cyc = in.tick % CYCLE_TICKS;
    if (in.graz_regime == 7) {
        cyc = (in.tick + 15) % CYCLE_TICKS;
    }
    bool is_summer = cyc < SUMMER_TICKS;
    if (in.disruption == 4 && in.tick >= 95 && in.tick < 120) {
        is_summer = false; // D4_EarlyFrost forces early move to WinterPens
    }

    double phase = static_cast<double>(cyc) / static_cast<double>(CYCLE_TICKS);
    double grow_wave = 0.55 + 0.45 * std::sin(2.0 * 3.14159265358979323846 * phase);

    double grow_mult = 1.0;
    switch (in.grow_regime) {
        case 0: grow_mult = 1.22; break; // GROW_0_LushStable
        case 1: grow_mult = 1.00; break; // GROW_1_ModerateStable
        case 2: grow_mult = 0.85 + 0.35 * grow_wave; break; // GROW_2_PeriodicSeasonal
        case 3: // GROW_3_LongTailDrought
            grow_mult = (in.weather_shock < -1.1) ? 0.55 : 0.96;
            break;
        default: // GROW_4_DryClusterCorrelated
            grow_mult = 0.88;
            break;
    }

    bool disr_on = is_disruption_active(in.disruption, in.tick);
    if (disr_on && (in.disruption == 1 || in.disruption == 9)) {
        grow_mult *= 0.55; // D1_SummerDrought / D9_CompoundDroughtTrespass
    }
    if (disr_on && in.disruption == 7) {
        grow_mult *= 0.72; // D7_HayShortage stresses forage reserves
    }

    double base_regrow = is_summer ? 560.0 : 260.0;
    double raw_regrow = base_regrow * grow_mult * (0.90 + 0.20 * in.noise_u);
    int64_t regrown = static_cast<int64_t>(std::llround(raw_regrow));
    if (regrown < 0) regrown = 0;

    int64_t headroom = in.max_forage_cap - in.forage_stock;
    if (headroom < 0) headroom = 0;
    if (regrown > headroom) regrown = headroom;

    int64_t avail = in.forage_stock + regrown;

    // Herd grazing demand (each admitted herd consumes ~14 forage-units, trespassers consume ~18)
    int64_t want_graze = in.admitted_herds * 14 + in.trespass_herds * 16;
    if (!in.placebo_zero && in.policy == 1) {
        // POL_1 dynamic fee trims excess grazing when forage is tight
        if (avail < (in.max_forage_cap * 45) / 100) {
            want_graze = (want_graze * 86) / 100;
        }
    }

    int64_t grazed = std::min(avail, want_graze);
    int64_t after_graze = avail - grazed;

    // Trampling loss occurs when herd density exceeds pasture carrying threshold (0.72..0.90)
    double load_ratio = static_cast<double>(in.admitted_herds + in.trespass_herds * 2) /
                        std::max(1.0, static_cast<double>(in.max_forage_cap) / 180.0);
    double trample_frac = 0.04 + 0.14 * std::max(0.0, load_ratio - 0.60);
    if (!in.placebo_zero) {
        if (in.policy == 2) trample_frac *= 0.64; // POL_2 strict rest rotation cuts trampling
        else if (in.policy == 1) trample_frac *= 0.78; // POL_1 dynamic fee
        else if (in.policy == 3) trample_frac *= 0.85; // POL_3 extra water & reserve paddocks
        else if (in.policy == 8) trample_frac *= 0.70; // POL_8 shared budget
    }
    if (trample_frac > 0.35) trample_frac = 0.35;

    int64_t trampled = static_cast<int64_t>(std::llround(static_cast<double>(grazed) * trample_frac));
    if (trampled > after_graze) trampled = after_graze;
    if (trampled < 0) trampled = 0;

    int64_t new_stock = avail - grazed - trampled;
    double depl = 1.0 - (static_cast<double>(new_stock) / std::max(1.0, static_cast<double>(in.max_forage_cap)));
    if (depl < 0.0) depl = 0.0;
    if (depl > 1.0) depl = 1.0;

    for (int c = 0; c < NUM_CLUSTERS; ++c) {
        double c_fac = 1.0;
        if (in.grow_regime == 4 && c < 2) c_fac = 0.78;
        st.cluster_biomass[c] = (static_cast<double>(new_stock) / NUM_CLUSTERS) * c_fac;
        if (depl > 0.55) {
            st.recovery_streak[c]++;
        } else if (st.recovery_streak[c] > 0) {
            st.recovery_streak[c]--;
        }
    }

    return {regrown, grazed, trampled, new_stock, depl, is_summer};
}

} // namespace allmend
