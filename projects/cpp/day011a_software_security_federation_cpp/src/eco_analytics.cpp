#include "eco_analytics.hpp"
#include "stats.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace fed {

static double fp_to_d(int64_t v) {
    return static_cast<double>(v) / static_cast<double>(FP_SCALE);
}

double evaluate_source_forge_readiness(const ScenarioResult& r) {
    double patch_step = fp_to_d(r.e0_patch_avail_step_fp);
    double rate = fp_to_d(r.e6_patch_rate_fp);
    return std::max(0.0, 1.0 - (patch_step / static_cast<double>(NUM_STEPS))) * 0.6 + rate * 0.4;
}

double evaluate_registry_index_freshness(const ScenarioResult& r) {
    double yank = fp_to_d(r.e1_yank_update_step_fp);
    double avail = fp_to_d(r.availability_fp);
    return std::max(0.0, 1.0 - (yank / static_cast<double>(NUM_STEPS))) * 0.65 + avail * 0.35;
}

double evaluate_build_foundry_integrity(const ScenarioResult& r) {
    double held = fp_to_d(r.e2_held_artifacts_fp);
    double repro = fp_to_d(r.e2_repro_build_rate_fp);
    return std::min(1.0, held / 30.0) * 0.45 + repro * 0.55;
}

double evaluate_dep_graph_resilience(const ScenarioResult& r) {
    double exp_nodes = fp_to_d(r.e3_transitive_exposed_fp);
    double adopt = fp_to_d(r.e3_safe_adopt_rate_fp);
    return std::max(0.0, 1.0 - (exp_nodes / 256.0)) * 0.5 + adopt * 0.5;
}

double evaluate_image_harbor_hygiene(const ScenarioResult& r) {
    double rev = fp_to_d(r.e4_images_revoked_fp);
    double sig = fp_to_d(r.e4_sig_valid_rate_fp);
    return std::min(1.0, rev / 25.0) * 0.4 + sig * 0.6;
}

double evaluate_disclosure_sentinel_accuracy(const ScenarioResult& r) {
    double det = fp_to_d(r.e5_detect_step_fp);
    double prec = fp_to_d(r.e5_precision_fp);
    return std::max(0.0, 1.0 - (det / static_cast<double>(NUM_STEPS))) * 0.45 + prec * 0.55;
}

double evaluate_production_frontline_sla(const ScenarioResult& r) {
    double exp_dur = fp_to_d(r.e6_prod_exposure_fp);
    double avail = fp_to_d(r.availability_fp);
    return std::max(0.0, 1.0 - exp_dur) * 0.55 + avail * 0.45;
}

static double extract_eco_metric(const ScenarioResult& r, int e) {
    switch (e) {
        case 0: return fp_to_d(r.e0_patch_avail_step_fp);
        case 1: return fp_to_d(r.e1_yank_update_step_fp);
        case 2: return fp_to_d(r.e2_held_artifacts_fp);
        case 3: return fp_to_d(r.e3_transitive_exposed_fp);
        case 4: return fp_to_d(r.e4_images_revoked_fp);
        case 5: return fp_to_d(r.e5_detect_step_fp);
        case 6: return fp_to_d(r.e6_prod_exposure_fp);
        default: return 0.0;
    }
}

std::vector<EcoBenchmarkReport> compute_ecosystem_benchmarks(
    const std::vector<ScenarioResult>& results) {

    const auto& ecos = ecosystem_specs();
    std::vector<EcoBenchmarkReport> reports;
    reports.reserve(NUM_ECOSYSTEMS);

    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
        std::vector<double> all_vals;
        all_vals.reserve(results.size());
        std::array<double, NUM_POLICIES> pol_sum{};
        std::array<int, NUM_POLICIES> pol_cnt{};

        for (const auto& r : results) {
            double v = extract_eco_metric(r, e);
            all_vals.push_back(v);
            pol_sum[r.policy_id] += v;
            pol_cnt[r.policy_id] += 1;
        }

        SummaryStats st = compute_summary(all_vals);
        double p95 = quantile(all_vals, 0.95);

        int best_p = 0, worst_p = 0;
        double best_v = 1e18, worst_v = -1e18;
        for (int p = 0; p < NUM_POLICIES; ++p) {
            double mean_p = pol_cnt[p] > 0 ? (pol_sum[p] / pol_cnt[p]) : 0.0;
            if (mean_p < best_v) { best_v = mean_p; best_p = p; }
            if (mean_p > worst_v) { worst_v = mean_p; worst_p = p; }
        }

        EcoBenchmarkReport rep;
        rep.ecosystem_id = e;
        rep.code = ecos[e].code;
        rep.name = ecos[e].name;
        rep.primary_metric = ecos[e].primary_metric;
        rep.mean_primary = st.mean;
        rep.median_primary = st.median;
        rep.mad_primary = st.mad;
        rep.p95_primary = p95;
        rep.best_policy_val = best_v;
        rep.worst_policy_val = worst_v;
        rep.best_policy_id = best_p;
        rep.worst_policy_id = worst_p;
        rep.spread_ratio = (std::fabs(best_v) > 1e-9) ? (worst_v - best_v) / std::fabs(best_v) : (worst_v - best_v);
        rep.non_constant = (st.max_val - st.min_val) > 1e-6;
        reports.push_back(std::move(rep));
    }
    return reports;
}

std::vector<FederationTradeoffRow> compute_policy_ecosystem_tradeoffs(
    const std::vector<ScenarioResult>& results) {

    const auto& pols = policy_specs();
    std::vector<FederationTradeoffRow> rows(NUM_POLICIES);
    std::array<int, NUM_POLICIES> counts{};

    for (int p = 0; p < NUM_POLICIES; ++p) {
        rows[p].policy_id = p;
        rows[p].policy_code = pols[p].code;
    }

    for (const auto& r : results) {
        int p = r.policy_id;
        rows[p].eco_scores[0] += evaluate_source_forge_readiness(r);
        rows[p].eco_scores[1] += evaluate_registry_index_freshness(r);
        rows[p].eco_scores[2] += evaluate_build_foundry_integrity(r);
        rows[p].eco_scores[3] += evaluate_dep_graph_resilience(r);
        rows[p].eco_scores[4] += evaluate_image_harbor_hygiene(r);
        rows[p].eco_scores[5] += evaluate_disclosure_sentinel_accuracy(r);
        rows[p].eco_scores[6] += evaluate_production_frontline_sla(r);
        counts[p] += 1;
    }

    for (int p = 0; p < NUM_POLICIES; ++p) {
        double c = std::max(1, counts[p]);
        double sum = 0.0;
        for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
            rows[p].eco_scores[e] /= c;
            sum += rows[p].eco_scores[e];
        }
        rows[p].composite_score = sum / NUM_ECOSYSTEMS;
    }
    return rows;
}

std::string format_ecosystem_report_csv(
    const std::vector<EcoBenchmarkReport>& reports) {

    std::ostringstream os;
    os << "ecosystem_id,code,primary_metric,mean,median,mad,p95,best_policy,best_val,worst_policy,worst_val,spread_ratio,non_constant\n";
    for (const auto& r : reports) {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "%d,%s,%s,%.4f,%.4f,%.4f,%.4f,P%d,%.4f,P%d,%.4f,%.4f,%s\n",
                      r.ecosystem_id, r.code.c_str(), r.primary_metric.c_str(),
                      r.mean_primary, r.median_primary, r.mad_primary, r.p95_primary,
                      r.best_policy_id, r.best_policy_val,
                      r.worst_policy_id, r.worst_policy_val,
                      r.spread_ratio, r.non_constant ? "true" : "false");
        os << buf;
    }
    return os.str();
}

std::string format_tradeoff_matrix_csv(
    const std::vector<FederationTradeoffRow>& rows) {

    std::ostringstream os;
    os << "policy_id,policy_code,e0_forge,e1_registry,e2_build,e3_dep,e4_harbor,e5_sentinel,e6_prod,composite\n";
    for (const auto& r : rows) {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "%d,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                      r.policy_id, r.policy_code.c_str(),
                      r.eco_scores[0], r.eco_scores[1], r.eco_scores[2],
                      r.eco_scores[3], r.eco_scores[4], r.eco_scores[5],
                      r.eco_scores[6], r.composite_score);
        os << buf;
    }
    return os.str();
}

} // namespace fed
