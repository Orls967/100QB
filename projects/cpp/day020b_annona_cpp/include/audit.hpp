#pragma once

#include "model.hpp"
#include "registry.hpp"
#include <string>
#include <vector>

namespace annona::audit {

struct RegistryAudit {
    int entities{0};
    int roles{0};
    int ecosystems{0};
    int entities_per_eco{0};
    int unused_roles{0};
    int min_role_usage{0};
    int invalid_entities{0};
    bool ok{false};
};

struct LineCounts {
    int total_lines{0};
    int logic_lines_total{0};
    int logic_lines_catalog{0};
    int logic_lines_non_catalog{0};
};

RegistryAudit check_registry(const registry::Registry& reg) noexcept;
int check_ledgers(const std::vector<model::ScenarioResult>& results) noexcept;
void check_all_pairs(const std::vector<model::ScenarioResult>& results, int& pair_fail, int& self_sum) noexcept;
void check_finite_and_bounds(const std::vector<model::ScenarioResult>& results, int& non_finite, int& oob) noexcept;
int check_constant_columns(const std::vector<model::ScenarioResult>& results) noexcept;
bool verify_trace(const std::vector<model::TraceRecord>& records) noexcept;
LineCounts count_cpp_lines(const std::string& project_root);

} // namespace annona::audit
