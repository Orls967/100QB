#pragma once

#include "cells.hpp"

#include <string>
#include <vector>

namespace utsuroi {

struct AnchorEntry {
    std::string id;
    std::string description;
    double anchor_value;
    double estimate;
    double abs_error;
    double tolerance;
    std::string method;
    bool passed;
    std::string status;
};

struct HypothesisEntry {
    std::string id;
    std::string description;
    bool passed;
    bool vacuous;
    std::string status;
    bool has_stats;
    double se;
    double t_stat;
    double cohen_d;
    std::string detail;
};

struct VacuousFlag {
    std::string criterion;
    std::string trigger;
};

struct CriterionEntry {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
    bool has_anchor = false;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
    std::string method;
};

struct EvalSummary {
    std::vector<AnchorEntry> anchors;
    std::vector<HypothesisEntry> hypotheses;
    std::vector<VacuousFlag> vacuous_flags;
    std::vector<CriterionEntry> criteria;

    bool tw_lit_matched = false;
    bool clt_confirmed = false;
    bool overlap_confirmed = false;
    bool fail_cond_a = false;
    bool fail_cond_b = false;
    bool fail_cond_c = false;
    bool fail_cond_d = false;
    bool placebo_crn_bit_ok = false;
    bool independence_ok = false;
    bool parity_1_vs_4_ok = false;
    int vacuous_probes_passed = 0;
};

bool check_header_independence(const std::string& project_root);
int run_vacuous_detector_probes();

CriterionEntry evaluate_criterion(
    const std::string& id,
    const std::string& desc,
    const std::string& measured,
    const std::string& threshold,
    int tier_state,
    bool is_vacuous = false);

EvalSummary evaluate_all_results(
    const std::vector<CellStats>& cells,
    uint64_t base_seed,
    const std::string& project_root,
    bool parity_1_vs_4_ok,
    bool runs_equal,
    bool has_non_finite,
    const std::string& spec_sha256,
    int tracked_files_count);

}  // namespace utsuroi
