#pragma once
#include "grid.hpp"
#include "metrics.hpp"
#include <string>
#include <vector>

namespace symposion {

struct AnchorEntry {
    std::string id;
    std::string title;
    std::string method;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
    std::string status;
};

struct HypothesisEntry {
    std::string id;
    std::string title;
    std::string status;
    double measured = 0.0;
    double threshold = 0.0;
    bool is_stochastic = false;
    double se = 0.0;
    double se_floor = 1e-12;
    double t_stat = 0.0;
    double cohen_d = 0.0;
};

struct CriterionEntry {
    std::string id;
    std::string title;
    std::string status;
    std::string measured;
    std::string threshold;
    bool is_anchor = false;
    std::string method;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
    bool is_stochastic = false;
    double se = 0.0;
    double se_floor = 1e-12;
    double t_stat = 0.0;
    double cohen_d = 0.0;
};

struct EvalBundle {
    double z_crit = 0.0;
    bool fail_main = false;
    bool vacuous_detector_tested = false;
    std::vector<AnchorEntry> anchors;
    std::vector<HypothesisEntry> hypotheses;
    std::vector<CriterionEntry> criteria;
    std::vector<VacuousFlag> vacuous_flags;
    int count_tercapai = 0;
    int count_sebagian = 0;
    int count_belum = 0;
    int count_hampa = 0;
    int count_unknown = 0;
};

EvalBundle evaluate_all(const GridOutput& g, bool parity_ok, bool o0_o2_ok, bool loop_allocs_zero);

} // namespace symposion
