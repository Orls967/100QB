#ifndef CHRONOS_EVAL_HPP
#define CHRONOS_EVAL_HPP

#include <string>
#include <vector>

namespace chronos {

inline constexpr const char* kStatusTercapai       = "tercapai";
inline constexpr const char* kStatusSebagian       = "sebagian";
inline constexpr const char* kStatusBelumTercapai  = "belum tercapai";
inline constexpr const char* kStatusHampa          = "hampa";
inline constexpr const char* kStatusBelumDiketahui = "belum diketahui";

struct VacuousFlag {
    std::string criterion;
    std::string trigger;
};

struct CriterionResult {
    std::string id;
    std::string name;
    std::string status;
    double measured = 0.0;
    double threshold = 0.0;

    bool is_anchor = false;
    double anchor_value = 0.0;
    double estimate = 0.0;
    double abs_error = 0.0;
    double tolerance = 0.0;
    std::string method;

    bool has_stochastic = false;
    double se = 0.0;
    double se_floor = 1e-12;
    double t_stat = 0.0;
    double cohen_d = 0.0;

    std::string detail;
};

struct CriteriaSummary {
    int total = 0;
    int tercapai = 0;
    int sebagian = 0;
    int belum_tercapai = 0;
    int hampa = 0;
    int belum_diketahui = 0;
};

bool check_vacuous(double se, double se_floor, double t_stat, double cohen_d, std::string& reason);
std::string evaluate_threshold(double measured, double threshold, const std::string& cmp, bool partial_ok, bool is_vacuous);
std::string evaluate_range(double measured, double lo, double hi, bool partial_ok, bool is_vacuous);
CriteriaSummary summarize_criteria(const std::vector<CriterionResult>& criteria);
double ols_log_slope(const std::vector<double>& xs, const std::vector<double>& ys);

} // namespace chronos

#endif
