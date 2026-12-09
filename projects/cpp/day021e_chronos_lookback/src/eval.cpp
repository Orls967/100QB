#include "eval.hpp"

#include <cmath>
#include <cstdio>

namespace chronos {

bool check_vacuous(double se, double se_floor, double t_stat, double cohen_d, std::string& reason) {
    char buf[128];
    if (se < se_floor) {
        std::snprintf(buf, sizeof(buf), "se=%.3e < se_floor=%.3e", se, se_floor);
        reason = buf;
        return true;
    }
    if (std::abs(t_stat) > 1e3) {
        std::snprintf(buf, sizeof(buf), "|t_stat|=%.3e > 1e3", std::abs(t_stat));
        reason = buf;
        return true;
    }
    if (std::abs(cohen_d) > 50.0) {
        std::snprintf(buf, sizeof(buf), "|cohen_d|=%.3e > 50", std::abs(cohen_d));
        reason = buf;
        return true;
    }
    return false;
}

std::string evaluate_threshold(double measured, double threshold, const std::string& cmp, bool partial_ok, bool is_vacuous) {
    if (std::isnan(measured) || std::isnan(threshold)) return kStatusBelumDiketahui;
    if (is_vacuous) return kStatusHampa;
    bool pass = false;
    if (cmp == "le") pass = (measured <= threshold);
    else if (cmp == "ge") pass = (measured >= threshold);
    else if (cmp == "eq") pass = (measured == threshold);
    else return kStatusBelumDiketahui;

    if (pass) return kStatusTercapai;
    if (partial_ok) return kStatusSebagian;
    return kStatusBelumTercapai;
}

std::string evaluate_range(double measured, double lo, double hi, bool partial_ok, bool is_vacuous) {
    if (std::isnan(measured) || std::isnan(lo) || std::isnan(hi)) return kStatusBelumDiketahui;
    if (is_vacuous) return kStatusHampa;
    if (measured >= lo && measured <= hi) return kStatusTercapai;
    if (partial_ok) return kStatusSebagian;
    return kStatusBelumTercapai;
}

CriteriaSummary summarize_criteria(const std::vector<CriterionResult>& criteria) {
    CriteriaSummary s;
    s.total = static_cast<int>(criteria.size());
    for (const auto& c : criteria) {
        if (c.status == kStatusTercapai) ++s.tercapai;
        else if (c.status == kStatusSebagian) ++s.sebagian;
        else if (c.status == kStatusBelumTercapai) ++s.belum_tercapai;
        else if (c.status == kStatusHampa) ++s.hampa;
        else ++s.belum_diketahui;
    }
    return s;
}

double ols_log_slope(const std::vector<double>& xs, const std::vector<double>& ys) {
    if (xs.size() < 2 || xs.size() != ys.size()) return 0.0;
    std::vector<double> lx, ly;
    lx.reserve(xs.size());
    ly.reserve(ys.size());
    double sx = 0.0, sy = 0.0;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (xs[i] <= 0.0 || ys[i] <= 0.0) continue;
        double x = std::log(xs[i]);
        double y = std::log(ys[i]);
        lx.push_back(x);
        ly.push_back(y);
        sx += x;
        sy += y;
    }
    if (lx.size() < 2) return 0.0;
    double n = static_cast<double>(lx.size());
    double mx = sx / n;
    double my = sy / n;
    double num = 0.0, den = 0.0;
    for (std::size_t i = 0; i < lx.size(); ++i) {
        double dx = lx[i] - mx;
        double dy = ly[i] - my;
        num += dx * dy;
        den += dx * dx;
    }
    return (den > 0.0) ? (num / den) : 0.0;
}

} // namespace chronos
