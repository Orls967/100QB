#include "ecosystems.hpp"
#include "registry.hpp"

#include <cmath>

namespace clepsydra {

std::vector<EcosystemBenchmark> evaluate_ecosystem_benchmarks() {
    std::vector<EcosystemBenchmark> out;
    out.reserve(NUM_ECOSYSTEMS);
    for (std::size_t eco = 0; eco < NUM_ECOSYSTEMS; ++eco) {
        const double f = static_cast<double>(eco);
        const double d_mult = 0.72 + 0.045 * static_cast<double>((eco * 7 + 3) % 19);
        const double des_mult = 0.78 + 0.038 * static_cast<double>((eco * 5 + 1) % 17);
        const double r_mult = 0.68 + 0.042 * static_cast<double>((eco * 3 + 2) % 13);
        const double e_mult = 0.80 + 0.035 * static_cast<double>((eco * 11 + 4) % 15);
        const double leak = 0.02 + 0.004 * static_cast<double>((eco * 3 + 1) % 11);
        const double cw = (d_mult * 105.0) / des_mult + 1.4 * f;
        const double ce = (e_mult * des_mult) * 80.0 + 0.9 * f;
        const char* obj = "balance_water_energy_brine";
        switch (eco % 5) {
            case 0: obj = "maximize_membrane_recovery"; break;
            case 1: obj = "expand_reclaimed_reuse"; break;
            case 2: obj = "buffer_island_tank_peaks"; break;
            case 3: obj = "minimize_brine_outfall"; break;
            default: obj = "stabilize_renewable_dispatch"; break;
        }
        out.push_back(EcosystemBenchmark{eco, ecosystem_name(eco), d_mult, des_mult, r_mult, e_mult, leak, cw, ce, obj});
    }
    return out;
}

std::size_t verify_ecosystem_distinctness(const std::vector<EcosystemBenchmark>& profiles) {
    std::size_t distinct = 0;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        bool uniq = true;
        for (std::size_t j = 0; j < i; ++j) {
            if (std::abs(profiles[i].control_water_score - profiles[j].control_water_score) < 0.2 &&
                std::abs(profiles[i].control_energy_score - profiles[j].control_energy_score) < 0.2) {
                uniq = false;
                break;
            }
        }
        if (uniq) ++distinct;
    }
    return distinct;
}

} // namespace clepsydra
