#include "audit.hpp"

#include <algorithm>
#include <unordered_map>

namespace zunft {

RegistryAudit check_registry(const Registry& reg) {
    RegistryAudit ra;
    ra.entities = reg.entities.size();
    ra.roles = reg.roles.size();
    ra.ecosystems = reg.ecosystems.size();

    std::vector<std::size_t> role_counts(NUM_ROLES, 0);
    std::vector<std::size_t> eco_counts(NUM_ECOSYSTEMS, 0);
    std::size_t invalid = 0;

    for (const auto& ent : reg.entities) {
        if (ent.role_id >= NUM_ROLES || ent.ecosystem_id >= NUM_ECOSYSTEMS) {
            ++invalid;
        } else {
            role_counts[ent.role_id] += 1;
            eco_counts[ent.ecosystem_id] += 1;
        }
    }

    std::size_t unused = 0;
    std::size_t min_use = NUM_ENTITIES;
    for (std::size_t c : role_counts) {
        if (c == 0) ++unused;
        min_use = std::min(min_use, c);
    }
    for (std::size_t ec : eco_counts) {
        if (ec != ENTITIES_PER_ECO) ++invalid;
    }

    ra.unused_roles = unused;
    ra.min_role_usage = min_use;
    ra.invalid_entities = invalid;
    ra.ok = (ra.entities == NUM_ENTITIES) &&
            (ra.roles == NUM_ROLES) &&
            (ra.ecosystems == NUM_ECOSYSTEMS) &&
            (ra.unused_roles == 0) &&
            (ra.min_role_usage >= 3) &&
            (ra.invalid_entities == 0);
    return ra;
}

bool verify_reference_trace(
    const std::vector<std::string>& scenarios,
    const std::vector<std::size_t>& ticks,
    const std::vector<std::string>& events) {
    if (scenarios.size() != ticks.size() || scenarios.size() != events.size()) {
        return false;
    }
    if (scenarios.empty()) {
        return false;
    }
    std::unordered_map<std::string, std::size_t> last_tick;
    for (std::size_t i = 0; i < scenarios.size(); ++i) {
        if (scenarios[i].empty() || events[i].empty()) {
            return false;
        }
        auto it = last_tick.find(scenarios[i]);
        if (it != last_tick.end() && ticks[i] <= it->second) {
            return false;
        }
        last_tick[scenarios[i]] = ticks[i];
    }
    return true;
}

} // namespace zunft
