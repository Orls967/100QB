#pragma once

#include "grid.hpp"

#include <string>
#include <vector>

namespace eunomia {

enum class Status {
    Tercapai,
    Sebagian,
    BelumTercapai,
    Hampa,
    BelumDiketahui
};

std::string status_to_string(Status s);

struct VacuousFlag {
    std::string criterion;
    std::string trigger;
};

struct CriterionEntry {
    std::string id;
    std::string title;
    Status status = Status::BelumDiketahui;
    std::string measured;
    std::string threshold;
    bool is_stochastic = false;
    double se = 0.0;
    double se_floor = 1e-12;
    double t_stat = 0.0;
    double cohen_d = 0.0;
    bool is_anchor = false;
    std::string method;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
};

struct AnchorEntry {
    std::string id;
    std::string title;
    std::string method;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
    Status status = Status::BelumDiketahui;
};

struct HypothesisEntry {
    std::string id;
    std::string title;
    Status status = Status::BelumDiketahui;
    double measured = 0.0;
    double threshold = 0.0;
    double se = 0.0;
    double t_stat = 0.0;
    double cohen_d = 0.0;
};

struct CriteriaSummary {
    int tercapai = 0;
    int sebagian = 0;
    int belum_tercapai = 0;
    int hampa = 0;
    int belum_diketahui = 0;
};

struct EvalBundle {
    std::vector<AnchorEntry> anchors;
    std::vector<HypothesisEntry> hypotheses;
    std::vector<CriterionEntry> criteria;
    std::vector<VacuousFlag> vacuous_flags;
    CriteriaSummary summary;

    double p_cont_doc90 = 0.0;
    double p_bgk_doc90 = 0.0;
    double p_cont_uoc125 = 0.0;
    double p_bgk_uoc125 = 0.0;
    double beta_bgk = 0.0;
};

Status evaluate_criterion(bool condition_met,
                          bool partial_met,
                          bool is_stochastic,
                          double se,
                          double se_floor,
                          double t_stat,
                          double cohen_d,
                          const std::string& id,
                          std::vector<VacuousFlag>& vacuous_flags);

EvalBundle evaluate_all(const std::vector<CellResult>& cells,
                        bool parity_ok,
                        bool loop_allocs_ok,
                        bool vacuous_detector_ok,
                        bool schema_ok);

}  // namespace eunomia
