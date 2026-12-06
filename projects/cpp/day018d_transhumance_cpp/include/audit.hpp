#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "registry.hpp"

namespace transhumance {

struct RegistryAudit {
    std::size_t entities = 0;
    std::size_t roles = 0;
    std::size_t ecosystems = 0;
    std::size_t unused_roles = 0;
    std::size_t min_role_usage = 0;
    std::size_t invalid_entities = 0;
    bool ok = false;
};

RegistryAudit check_registry(const Registry& reg);

bool verify_reference_trace(
    const std::vector<std::string>& scenarios,
    const std::vector<std::size_t>& ticks,
    const std::vector<std::string>& events);

} // namespace transhumance
