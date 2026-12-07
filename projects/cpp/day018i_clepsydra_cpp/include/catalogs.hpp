#pragma once

#include "registry.hpp"

#include <array>
#include <cstddef>

namespace clepsydra {

struct EcoProcessSpec {
    std::size_t eco_id;
    double ro_pressure_bar;
    double specific_kwh_per_unit;
    double brine_salinity_factor;
    double tank_evap_loss;
    double reuse_polishing_kwh;
    double peak_tariff_elasticity;
};

const std::array<EcoProcessSpec, NUM_ECOSYSTEMS>& eco_process_catalog();
bool verify_process_catalog();

} // namespace clepsydra
