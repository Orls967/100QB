#include "audit.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>

namespace annona::audit {

RegistryAudit check_registry(const registry::Registry& reg) noexcept {
    RegistryAudit a;
    a.entities = registry::kNumEntities;
    a.roles = registry::kNumRoles;
    a.ecosystems = registry::kNumEcosystems;
    a.entities_per_eco = registry::kEntitiesPerEco;
    a.min_role_usage = registry::kNumEntities;

    for (int r = 0; r < registry::kNumRoles; ++r) {
        int c = reg.role_counts[r];
        if (c == 0) a.unused_roles++;
        if (c < a.min_role_usage) a.min_role_usage = c;
    }
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        if (reg.eco_counts[e] != registry::kEntitiesPerEco) a.invalid_entities++;
    }
    for (int i = 0; i < registry::kNumEntities; ++i) {
        const auto& ent = reg.entities[i];
        if (ent.role_id < 0 || ent.role_id >= registry::kNumRoles ||
            ent.ecosystem_id < 0 || ent.ecosystem_id >= registry::kNumEcosystems) {
            a.invalid_entities++;
        }
    }
    a.ok = (a.unused_roles == 0 && a.min_role_usage >= 3 && a.invalid_entities == 0);
    return a;
}

int check_ledgers(const std::vector<model::ScenarioResult>& results) noexcept {
    int fail = 0;
    for (const auto& r : results) {
        if (r.order_ledger_residual != 0 || r.stock_ledger_residual != 0 || r.storage_ledger_residual != 0) {
            ++fail;
        }
    }
    return fail;
}

void check_all_pairs(const std::vector<model::ScenarioResult>& results, int& pair_fail, int& self_sum) noexcept {
    pair_fail = 0;
    self_sum = 0;
    for (const auto& r : results) {
        if (r.observed_pairs != registry::kDirectedPairs || r.missing_pairs != 0 || r.self_pairs != 0) {
            ++pair_fail;
        }
        self_sum += r.self_pairs;
    }
}

void check_finite_and_bounds(const std::vector<model::ScenarioResult>& results, int& non_finite, int& oob) noexcept {
    non_finite = 0;
    oob = 0;
    for (const auto& r : results) {
        double vals[7] = {
            r.price_peak_unit, r.order_wait_tick, r.smallholder_wait_tick,
            r.grain_wait_tick, r.export_wait_tick, r.supply_access_gap_ratio, r.pair_interaction_score
        };
        for (double v : vals) {
            if (!std::isfinite(v)) ++non_finite;
        }
        if (r.fulfilled_order_unit < 0 || r.lapsed_order_unit < 0 ||
            r.distributed_stock_unit < 0 || r.spoiled_stock_unit < 0 ||
            r.price_peak_unit < 0.0 || r.supply_access_gap_ratio < 0.0 || r.supply_access_gap_ratio > 1.0001 ||
            r.median_recovery_tick < 0.0) {
            ++oob;
        }
    }
}

int check_constant_columns(const std::vector<model::ScenarioResult>& results) noexcept {
    if (results.size() < 2) return 0;
    const auto& f0 = results[0];
    bool v[14] = {};
    for (std::size_t i = 1; i < results.size(); ++i) {
        const auto& r = results[i];
        if (r.fulfilled_order_unit != f0.fulfilled_order_unit) v[0] = true;
        if (r.lapsed_order_unit != f0.lapsed_order_unit) v[1] = true;
        if (r.distributed_stock_unit != f0.distributed_stock_unit) v[2] = true;
        if (r.spoiled_stock_unit != f0.spoiled_stock_unit) v[3] = true;
        if (r.price_peak_unit != f0.price_peak_unit) v[4] = true;
        if (r.order_wait_tick != f0.order_wait_tick) v[5] = true;
        if (r.smallholder_wait_tick != f0.smallholder_wait_tick) v[6] = true;
        if (r.grain_wait_tick != f0.grain_wait_tick) v[7] = true;
        if (r.export_wait_tick != f0.export_wait_tick) v[8] = true;
        if (r.no_show_idle_storage_unit != f0.no_show_idle_storage_unit) v[9] = true;
        if (r.offseason_idle_storage_unit != f0.offseason_idle_storage_unit) v[10] = true;
        if (r.supply_access_gap_ratio != f0.supply_access_gap_ratio) v[11] = true;
        if (r.median_recovery_tick != f0.median_recovery_tick) v[12] = true;
        if (r.pair_interaction_score != f0.pair_interaction_score) v[13] = true;
    }
    int c = 0;
    for (bool b : v) {
        if (!b) ++c;
    }
    return c;
}

bool verify_trace(const std::vector<model::TraceRecord>& records) noexcept {
    if (records.empty()) return false;
    int prev_sc = -1;
    int prev_tick = -1;
    for (const auto& rec : records) {
        if (rec.scenario_id != prev_sc) {
            prev_sc = rec.scenario_id;
            prev_tick = -1;
        }
        if (rec.tick < prev_tick || rec.tick < 0 || rec.tick >= registry::kNumTimeSteps) {
            return false;
        }
        if (rec.event == nullptr || rec.event[0] == '\0') {
            return false;
        }
        prev_tick = rec.tick;
    }
    return true;
}

static std::string trim_str(const std::string& s) {
    std::size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    std::size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

LineCounts count_cpp_lines(const std::string& project_root) {
    LineCounts lc;
    namespace fs = std::filesystem;
    for (const char* sub : {"src", "include"}) {
        fs::path dir = fs::path(project_root) / sub;
        if (!fs::exists(dir)) continue;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            if (ext != ".cpp" && ext != ".hpp") continue;
            std::ifstream in(entry.path());
            std::string line;
            bool in_block = false;
            bool in_catalog = false;
            while (std::getline(in, line)) {
                lc.total_lines++;
                std::string s = trim_str(line);
                if (in_block) {
                    auto pos = s.find("*/");
                    if (pos != std::string::npos) {
                        s = trim_str(s.substr(pos + 2));
                        in_block = false;
                    } else {
                        continue;
                    }
                }
                auto blk = s.find("/*");
                if (blk != std::string::npos) {
                    auto end_blk = s.find("*/", blk + 2);
                    if (end_blk != std::string::npos) {
                        s = trim_str(s.substr(0, blk) + " " + s.substr(end_blk + 2));
                    } else {
                        s = trim_str(s.substr(0, blk));
                        in_block = true;
                    }
                }
                auto sl = s.find("//");
                if (sl != std::string::npos) {
                    s = trim_str(s.substr(0, sl));
                }
                if (s.empty() || s == "{" || s == "}" || s == "};" || s == ");") {
                    continue;
                }
                lc.logic_lines_total++;
                if (s.find("constexpr std::array<const char*") != std::string::npos ||
                    s.find("constexpr std::array<int, kNumEcosystems>") != std::string::npos ||
                    s.find("constexpr std::array<uint8_t, kNumEcosystems>") != std::string::npos) {
                    in_catalog = true;
                    lc.logic_lines_catalog++;
                    continue;
                }
                if (in_catalog) {
                    lc.logic_lines_catalog++;
                    if (s == "};") in_catalog = false;
                    continue;
                }
                lc.logic_lines_non_catalog++;
            }
        }
    }
    return lc;
}

} // namespace annona::audit
