#include "audit.hpp"

namespace transhumance {

RegistryAudit check_registry(const Registry& reg) {
    RegistryAudit a;
    a.entities = reg.entities.size();
    a.roles = reg.roles.size();
    a.ecosystems = reg.ecosystems.size();
    a.min_role_usage = NUM_ENTITIES;

    for (std::size_t c : reg.role_counts) {
        if (c == 0) a.unused_roles += 1;
        if (c < a.min_role_usage) a.min_role_usage = c;
    }
    for (std::size_t c : reg.eco_counts) {
        if (c != ENTITIES_PER_ECO) a.invalid_entities += 1;
    }
    for (const auto& ent : reg.entities) {
        if (ent.role_id >= NUM_ROLES || ent.ecosystem_id >= NUM_ECOSYSTEMS) {
            a.invalid_entities += 1;
        }
    }
    a.ok = (a.unused_roles == 0 && a.min_role_usage >= 3 && a.invalid_entities == 0);
    return a;
}

bool verify_reference_trace(
    const std::vector<std::string>& scenarios,
    const std::vector<std::size_t>& ticks,
    const std::vector<std::string>& events) {
    if (ticks.empty() || ticks.size() != events.size() || ticks.size() != scenarios.size()) {
        return false;
    }
    std::string prev_sc;
    long long prev_tick = -1;
    for (std::size_t i = 0; i < ticks.size(); ++i) {
        if (scenarios[i] != prev_sc) {
            prev_sc = scenarios[i];
            prev_tick = -1;
        }
        long long tk = static_cast<long long>(ticks[i]);
        if (tk < prev_tick || ticks[i] >= NUM_TIME_STEPS || events[i].empty()) {
            return false;
        }
        prev_tick = tk;
    }
    return true;
}

} // namespace transhumance
