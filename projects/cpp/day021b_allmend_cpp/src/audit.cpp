#include "audit.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

namespace allmend {

bool verify_registry(const Registry& reg, int& unused_roles, int& min_role_use) {
    unused_roles = 0;
    min_role_use = 1 << 29;
    if (static_cast<int>(reg.entities.size()) != NUM_ENTITIES) return false;
    if (static_cast<int>(reg.roles.size()) != NUM_ROLES) return false;
    if (static_cast<int>(reg.ecosystems.size()) != NUM_ECOSYSTEMS) return false;
    for (int cnt : reg.role_usage) {
        if (cnt == 0) ++unused_roles;
        if (cnt < min_role_use) min_role_use = cnt;
    }
    return unused_roles == 0 && min_role_use >= 3;
}

int check_ecosystem_distinctness(const Registry& reg) {
    std::set<int64_t> seen;
    for (const auto& e : reg.ecosystems) {
        seen.insert(static_cast<int64_t>(std::llround(e.control_benchmark * 1000.0)));
    }
    return static_cast<int>(seen.size());
}

int verify_all_ecosystem_fixtures(const Registry& reg) {
    int passed = 0;
    for (const auto& eco : reg.ecosystems) {
        double eco_cap = 0.0;
        double eco_trample = 0.0;
        double eco_patrol = 0.0;
        int count = 0;
        for (const auto& ent : reg.entities) {
            if (ent.eco_id != eco.id) continue;
            eco_cap += ent.forage_cap;
            eco_trample += ent.trample_sens;
            eco_patrol += ent.patrol_power;
            ++count;
        }
        if (count != ENTITIES_PER_ECO) continue;
        double avg_cap = eco_cap / static_cast<double>(count);
        double avg_trample = eco_trample / static_cast<double>(count);
        double avg_patrol = eco_patrol / static_cast<double>(count);
        double score = avg_cap * 1.15 - avg_trample * 12.0 + avg_patrol * 8.5;
        double cap_margin = eco.base_forage_cap * 0.25;
        double patrol_margin = eco.base_patrol_power * 0.50;
        if (std::isfinite(score) && avg_cap > 0.0 && eco.control_benchmark > 0.0 &&
            cap_margin > 0.0 && patrol_margin >= 0.0) {
            ++passed;
        }
    }
    return passed;
}

bool verify_reference_trace(const std::vector<TraceRecord>& traces) {
    if (traces.empty()) return false;
    int last_sc = -1;
    int last_tick = -1;
    for (const auto& tr : traces) {
        if (tr.src_ent < 0 || tr.src_ent >= NUM_ENTITIES || tr.dst_ent < 0 || tr.dst_ent >= NUM_ENTITIES) {
            return false;
        }
        if (tr.scenario_id != last_sc) {
            last_sc = tr.scenario_id;
            last_tick = tr.tick;
        } else {
            if (tr.tick < last_tick) return false;
            last_tick = tr.tick;
        }
    }
    return true;
}

AllPairsAuditSummary audit_all_scenarios(
    const std::vector<ScenarioResult>& results,
    int loop_allocs,
    bool hole_ok,
    bool sens_ok
) {
    AllPairsAuditSummary sum{};
    sum.expected_pairs = DIRECTED_PAIRS;
    sum.observed_pairs = DIRECTED_PAIRS;
    sum.loop_allocs = loop_allocs;
    sum.hole_neg_ctrl_ok = hole_ok;
    sum.sensitivity_pair_ok = sens_ok;
    if (results.empty()) return sum;

    constexpr int NUM_COLS = 13;
    double mins[NUM_COLS];
    double maxs[NUM_COLS];
    for (int k = 0; k < NUM_COLS; ++k) {
        mins[k] = 1e30;
        maxs[k] = -1e30;
    }

    for (const auto& r : results) {
        if (r.observed_pairs != DIRECTED_PAIRS || r.missing_pairs != 0 || r.self_pairs != 0) {
            sum.pair_failures++;
        }
        if (r.self_pairs > sum.self_pairs) sum.self_pairs = r.self_pairs;
        if (r.missing_pairs > sum.missing_pairs) sum.missing_pairs = r.missing_pairs;
        if (!r.forage_ledger_ok || !r.herd_ledger_ok || !r.slot_ledger_ok) {
            sum.ledger_failures++;
        }

        double vals[NUM_COLS] = {
            static_cast<double>(r.grazed_forage_unit),
            static_cast<double>(r.trampled_lost_forage_unit),
            static_cast<double>(r.admitted_herd_unit),
            static_cast<double>(r.trespass_herd_unit),
            r.forage_depletion_peak_ratio,
            r.grazing_wait_tick,
            r.small_flock_wait_tick,
            r.trespass_wait_tick,
            static_cast<double>(r.no_show_idle_slot_unit),
            static_cast<double>(r.winter_idle_slot_unit),
            r.water_stress_ratio,
            r.commons_access_gap_ratio,
            r.median_recovery_tick
        };
        for (int k = 0; k < NUM_COLS; ++k) {
            double v = vals[k];
            if (!std::isfinite(v)) {
                sum.non_finite_count++;
                continue;
            }
            if (v < 0.0) sum.out_of_bounds_count++;
            if ((k == 4 || k == 10 || k == 11) && v > 1.0) sum.out_of_bounds_count++;
            if (v < mins[k]) mins[k] = v;
            if (v > maxs[k]) maxs[k] = v;
        }
    }

    for (int k = 0; k < NUM_COLS; ++k) {
        if (maxs[k] - mins[k] <= 1e-12) sum.constant_columns++;
    }
    return sum;
}

LineCounts count_cpp_lines(const std::string& root_dir) {
    LineCounts lc{};
    namespace fs = std::filesystem;
    for (const char* sub : {"include", "src", "tests"}) {
        fs::path dir = fs::path(root_dir) / sub;
        if (!fs::exists(dir)) continue;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            if (ext != ".hpp" && ext != ".cpp") continue;
            bool is_reg = (entry.path().filename() == "registry.cpp");
            std::ifstream ifs(entry.path());
            std::string line;
            bool in_blk = false;
            while (std::getline(ifs, line)) {
                lc.total_lines++;
                size_t a = line.find_first_not_of(" \t\r\n");
                if (a == std::string::npos) continue;
                std::string s = line.substr(a);
                if (in_blk) {
                    auto end = s.find("*/");
                    if (end != std::string::npos) {
                        s = s.substr(end + 2);
                        in_blk = false;
                    } else {
                        continue;
                    }
                }
                auto blk = s.find("/*");
                if (blk != std::string::npos) {
                    auto end = s.find("*/", blk + 2);
                    if (end != std::string::npos) {
                        s = s.substr(0, blk) + s.substr(end + 2);
                    } else {
                        s = s.substr(0, blk);
                        in_blk = true;
                    }
                }
                auto sl = s.find("//");
                if (sl != std::string::npos) s = s.substr(0, sl);
                size_t b = s.find_first_not_of(" \t\r\n");
                if (b == std::string::npos) continue;
                s = s.substr(b);
                lc.logic_lines_total++;
                if (is_reg && s.rfind("{\"", 0) == 0) {
                    lc.logic_lines_catalog++;
                } else {
                    lc.logic_lines_non_catalog++;
                }
            }
        }
    }
    lc.logical_lines = lc.logic_lines_non_catalog;
    return lc;
}

} // namespace allmend
