#include "stats.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include "stages.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace komorebi {

static void PairedTD(const std::vector<double>& diffs, double& mean_out, double& se_out, double& t_out, double& d_out) {
    const size_t n = diffs.size();
    if (n < 2) {
        mean_out = se_out = t_out = d_out = 0.0;
        return;
    }
    const double nf = static_cast<double>(n);
    double sum = 0.0;
    for (double x : diffs) sum += x;
    mean_out = sum / nf;
    double var = 0.0;
    for (double x : diffs) {
        const double d = x - mean_out;
        var += d * d;
    }
    const double sd = std::sqrt(var / static_cast<double>(n - 1));
    se_out = std::max(sd / std::sqrt(nf), 1e-9);
    t_out = mean_out / se_out;
    d_out = (sd > 1e-12) ? (mean_out / sd) : 0.0;
}

std::vector<PolicyCrnSummary> SummarizePolicies(const std::vector<ScenarioResult>& results) {
    std::vector<PolicyCrnSummary> out(kNumPolicies);
    for (size_t p = 0; p < kNumPolicies; ++p) {
        out[p].policy = static_cast<uint8_t>(p);
    }
    for (const auto& r : results) {
        if (r.policy >= kNumPolicies) continue;
        auto& s = out[r.policy];
        ++s.count;
        s.charged_mean += static_cast<double>(r.charged_vehicle_unit);
        s.balked_mean += static_cast<double>(r.balked_vehicle_unit);
        s.delivered_mean += static_cast<double>(r.delivered_energy_unit);
        s.curtailed_mean += static_cast<double>(r.curtailed_energy_unit);
        s.peak_load_mean += r.peak_load_unit;
        s.queue_wait_mean += r.queue_wait_tick;
        s.flexible_wait_mean += r.flexible_wait_tick;
        s.highway_wait_mean += r.highway_wait_tick;
        s.fleet_wait_mean += r.fleet_wait_tick;
        s.no_show_idle_mean += r.no_show_idle_charger_hour_unit;
        s.offpeak_idle_mean += r.offpeak_idle_charger_hour_unit;
    }
    for (size_t p = 0; p < kNumPolicies; ++p) {
        const double n = static_cast<double>(std::max<size_t>(1, out[p].count));
        out[p].charged_mean /= n;
        out[p].balked_mean /= n;
        out[p].delivered_mean /= n;
        out[p].curtailed_mean /= n;
        out[p].peak_load_mean /= n;
        out[p].queue_wait_mean /= n;
        out[p].flexible_wait_mean /= n;
        out[p].highway_wait_mean /= n;
        out[p].fleet_wait_mean /= n;
        out[p].no_show_idle_mean /= n;
        out[p].offpeak_idle_mean /= n;
    }
    std::vector<double> var_qw(kNumPolicies, 0.0);
    for (const auto& r : results) {
        if (r.policy >= kNumPolicies) continue;
        const double d = r.queue_wait_tick - out[r.policy].queue_wait_mean;
        var_qw[r.policy] += d * d;
    }
    for (size_t p = 0; p < kNumPolicies; ++p) {
        const double n = static_cast<double>(std::max<size_t>(1, out[p].count));
        const double denom = static_cast<double>(std::max<size_t>(1, out[p].count - 1));
        out[p].queue_wait_se = std::max(std::sqrt(var_qw[p] / denom) / std::sqrt(n), 1e-7);
    }
    return out;
}

std::vector<DisruptionSummary> SummarizeDisruptions(const std::vector<ScenarioResult>& results) {
    std::vector<DisruptionSummary> out(kNumDisruptions);
    for (size_t d = 0; d < kNumDisruptions; ++d) {
        out[d].disruption = DisruptionCode(static_cast<Disruption>(d));
    }
    for (const auto& r : results) {
        for (size_t d = 0; d < kNumDisruptions; ++d) {
            if (std::strcmp(r.disruption, out[d].disruption) == 0) {
                ++out[d].count;
                out[d].peak_load_mean += r.peak_load_unit;
                out[d].queue_wait_mean += r.queue_wait_tick;
                out[d].curtailed_mean += static_cast<double>(r.curtailed_energy_unit);
                break;
            }
        }
    }
    for (auto& item : out) {
        const double n = static_cast<double>(std::max<size_t>(1, item.count));
        item.peak_load_mean /= n;
        item.queue_wait_mean /= n;
        item.curtailed_mean /= n;
    }
    return out;
}

double ComputePolicySpread(const std::vector<PolicyCrnSummary>& pols) {
    if (pols.empty()) return 0.0;
    double mn = pols[0].queue_wait_mean;
    double mx = pols[0].queue_wait_mean;
    for (const auto& p : pols) {
        mn = std::min(mn, p.queue_wait_mean);
        mx = std::max(mx, p.queue_wait_mean);
    }
    return mx - mn;
}

std::vector<double> ComputeCapacitySensitivity(const std::vector<ScenarioResult>& results) {
    std::vector<double> means(kNumCapacities, 0.0);
    std::vector<size_t> counts(kNumCapacities, 0);
    for (const auto& r : results) {
        if (r.cap_level < kNumCapacities) {
            means[r.cap_level] += r.queue_wait_tick;
            ++counts[r.cap_level];
        }
    }
    for (size_t c = 0; c < kNumCapacities; ++c) {
        if (counts[c] > 0) {
            means[c] /= static_cast<double>(counts[c]);
        }
    }
    return means;
}

std::vector<double> ComputeRuleSensitivity(const std::vector<ScenarioResult>& results) {
    std::vector<double> means(kNumRules, 0.0);
    std::vector<size_t> counts(kNumRules, 0);
    for (const auto& r : results) {
        for (size_t k = 0; k < kNumRules; ++k) {
            if (std::strcmp(r.rule, OperatingRuleCode(static_cast<OperatingRule>(k))) == 0) {
                means[k] += r.peak_load_unit;
                ++counts[k];
                break;
            }
        }
    }
    for (size_t k = 0; k < kNumRules; ++k) {
        if (counts[k] > 0) {
            means[k] /= static_cast<double>(counts[k]);
        }
    }
    return means;
}

void EvaluateHypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<HypothesisReport>& reports_out,
    std::vector<std::string>& vacuous_flags_out,
    double& interaction_pol1_pol2_out) {
    reports_out.clear();
    vacuous_flags_out.clear();

    const size_t num_base = results.size() / kNumPolicies;
    std::vector<double> h1_da, h1_db, h2_da, h2_db, h3_da, h3_db;
    double h1_ba = 0.0, h1_bb = 0.0, h2_ba = 0.0, h2_bb = 0.0, h3_ba = 0.0, h3_bb = 0.0;
    size_t h1_cnt = 0;
    double inter_p0 = 0.0, inter_p1 = 0.0, inter_p2 = 0.0, inter_p8 = 0.0;

    for (size_t b = 0; b < num_base; ++b) {
        const size_t idx = b * kNumPolicies;
        if (idx + 8 >= results.size()) break;
        const auto& r0 = results[idx];
        const auto& r1 = results[idx + 1];
        const auto& r2 = results[idx + 2];
        const auto& r4 = results[idx + 4];
        const auto& r5 = results[idx + 5];
        const auto& r8 = results[idx + 8];

        if (std::strcmp(r0.disruption, "D2_HeatWave") == 0 || num_base <= 64) {
            h1_da.push_back(r0.peak_load_unit - r2.peak_load_unit);
            h1_db.push_back(r2.flexible_wait_tick - r0.flexible_wait_tick);
            h1_ba += r0.peak_load_unit;
            h1_bb += r0.flexible_wait_tick;
            ++h1_cnt;
        }

        h2_da.push_back(r0.queue_wait_tick - r5.queue_wait_tick);
        h2_db.push_back(r5.no_show_idle_charger_hour_unit - r0.no_show_idle_charger_hour_unit);
        h2_ba += r0.queue_wait_tick;
        h2_bb += r0.no_show_idle_charger_hour_unit;

        h3_da.push_back(r0.highway_wait_tick - r4.highway_wait_tick);
        h3_db.push_back(r4.offpeak_idle_charger_hour_unit - r0.offpeak_idle_charger_hour_unit);
        h3_ba += r0.highway_wait_tick;
        h3_bb += r0.offpeak_idle_charger_hour_unit;

        inter_p0 += r0.peak_load_unit;
        inter_p1 += r1.peak_load_unit;
        inter_p2 += r2.peak_load_unit;
        inter_p8 += r8.peak_load_unit;
    }

    auto build = [&](const char* id, const std::vector<double>& da, const std::vector<double>& db, double ba, double bb, size_t cnt) {
        double ma = 0.0, sea = 0.0, ta = 0.0, coh_a = 0.0;
        double mb = 0.0, seb = 0.0, tb = 0.0, coh_b = 0.0;
        PairedTD(da, ma, sea, ta, coh_a);
        PairedTD(db, mb, seb, tb, coh_b);
        const double nf = static_cast<double>(std::max<size_t>(1, cnt));
        const double eff_a = (ba > 1e-9) ? (ma * nf / ba * 100.0) : 0.0;
        const double eff_b = (bb > 1e-9) ? (mb * nf / bb * 100.0) : 0.0;
        const double se_min = std::min(sea, seb);
        const bool is_vac = std::abs(ta) > 1000.0 || std::abs(tb) > 1000.0 || std::abs(coh_a) > 50.0 || std::abs(coh_b) > 50.0 || se_min < 1e-6;
        if (is_vac) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "%s: ta=%.2f tb=%.2f da=%.2f db=%.2f se_min=%.2e", id, ta, tb, coh_a, coh_b, se_min);
            vacuous_flags_out.emplace_back(buf);
        }
        const bool sup = !is_vac && eff_a >= 5.0 && eff_b >= 3.0 && ta >= 3.0 && tb >= 3.0;
        reports_out.push_back(HypothesisReport{id, sup, is_vac, ta, tb, coh_a, coh_b, eff_a, eff_b, se_min});
    };

    build("H1_POL2_PeakFlexWait", h1_da, h1_db, h1_ba, h1_bb, h1_cnt);
    build("H2_POL5_ReservationNoShow", h2_da, h2_db, h2_ba, h2_bb, num_base);
    build("H3_POL4_HighwayIdle", h3_da, h3_db, h3_ba, h3_bb, num_base);

    const double nf_all = static_cast<double>(std::max<size_t>(1, num_base));
    interaction_pol1_pol2_out = ((inter_p8 - inter_p0) - ((inter_p1 - inter_p0) + (inter_p2 - inter_p0))) / nf_all;
}

std::vector<CriterionEval> EvaluateCriteria(
    size_t scenarios_run,
    uint16_t min_role_cov,
    bool observed_pairs_ok,
    uint64_t missing_pairs_total,
    uint64_t self_pairs_total,
    const AuditSummary& audit,
    bool eco_diff_ok,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    bool worker_parity_ok,
    size_t svg_count,
    size_t svg_chart_types,
    size_t svg_max_bytes,
    size_t svg_unique_hashes,
    size_t manifest_entries,
    const std::vector<std::string>& vacuous_flags,
    const std::vector<PolicyCrnSummary>& policy_summary,
    const std::vector<HypothesisReport>& hypotheses,
    bool archive_verified,
    const std::string& spec_lock_hash,
    size_t logic_lines_non_catalog) {
    std::vector<CriterionEval> out;
    out.reserve(15);

    const bool c01_ok = (scenarios_run == kTotalScenarios && kNumEntities == 1020 && kNumRoles == 330 && kTotalTicks == 630 && kNumStages == 165);
    out.push_back({"C01_DimensionsExact", c01_ok ? "tercapai" : "belum tercapai", static_cast<double>(scenarios_run), static_cast<double>(kTotalScenarios),
                   "entitas=1020, peran=330, tahap=165, skenario=" + std::to_string(scenarios_run)});

    out.push_back({"C02_RoleCoverageAndAssignment", (min_role_cov >= 3) ? "tercapai" : "belum tercapai", static_cast<double>(min_role_cov), 3.0,
                   "min_entitas_per_peran=" + std::to_string(min_role_cov)});

    const bool c03_ok = observed_pairs_ok && missing_pairs_total == 0 && self_pairs_total == 0;
    out.push_back({"C03_AllPairsAudit", c03_ok ? "tercapai" : "belum tercapai", static_cast<double>(kExpectedPairs), static_cast<double>(kExpectedPairs),
                   "missing_pairs=" + std::to_string(missing_pairs_total) + ", self_pairs=" + std::to_string(self_pairs_total)});

    const bool c04_ok = (audit.ref_trace_rows == kTotalTicks && audit.sentinel_trace_rows > 0);
    out.push_back({"C04_ReferenceTraceValid", c04_ok ? "tercapai" : "belum tercapai", static_cast<double>(audit.ref_trace_rows), static_cast<double>(kTotalTicks),
                   "ref_rows=" + std::to_string(audit.ref_trace_rows) + ", sentinel_rows=" + std::to_string(audit.sentinel_trace_rows)});

    out.push_back({"C05_IndependentLedgersZeroResidual", (audit.max_ledger_residual == 0) ? "tercapai" : "belum tercapai", static_cast<double>(audit.max_ledger_residual), 0.0,
                   "max_residual=" + std::to_string(audit.max_ledger_residual)});

    out.push_back({"C06_FiniteAndBoundedMetrics", (audit.non_finite_count == 0) ? "tercapai" : "belum tercapai", static_cast<double>(audit.non_finite_count), 0.0,
                   "non_finite=" + std::to_string(audit.non_finite_count)});

    out.push_back({"C07_HandComputedFixtures", audit.hand_fixtures_ok ? "tercapai" : "belum tercapai", audit.hand_fixtures_ok ? 1.0 : 0.0, 1.0,
                   std::string("hand_fixtures_ok=") + (audit.hand_fixtures_ok ? "true" : "false")});

    out.push_back({"C08_EcosystemControlSubstantiveDiff", eco_diff_ok ? "tercapai" : "belum tercapai", eco_diff_ok ? 30.0 : 0.0, 30.0,
                   "30 ekosistem benchmark kontrol berbeda substantif"});

    const bool c09_ok = !run1_hash.empty() && run1_hash == run2_hash && !small_hash.empty() && worker_parity_ok;
    out.push_back({"C09_DeterminismAndWorkerParity", c09_ok ? "tercapai" : "sebagian", c09_ok ? 1.0 : 0.0, 1.0,
                   std::string("run1==run2=") + (run1_hash == run2_hash ? "true" : "false") + ", worker_parity_ok=" + (worker_parity_ok ? "true" : "false")});

    const bool c10_ok = (scenarios_run == kTotalScenarios && svg_count >= 6555 && svg_chart_types >= 6 && svg_max_bytes <= 15360 && svg_unique_hashes == svg_count && manifest_entries >= 105470);
    out.push_back({"C10_Tier11e15Volumes", c10_ok ? "tercapai" : "sebagian", static_cast<double>(manifest_entries), 105470.0,
                   "svg=" + std::to_string(svg_count) + " (types=" + std::to_string(svg_chart_types) + ", max_b=" + std::to_string(svg_max_bytes) + "), manifest_entries=" + std::to_string(manifest_entries)});

    out.push_back({"C11_NoConstantMetricColumns", (audit.constant_columns == 0) ? "tercapai" : "belum tercapai", static_cast<double>(audit.constant_columns), 0.0,
                   "constant_columns=" + std::to_string(audit.constant_columns)});

    std::string vac_note = "0 flag hampa";
    if (!vacuous_flags.empty()) {
        vac_note.clear();
        for (size_t i = 0; i < vacuous_flags.size(); ++i) {
            if (i > 0) vac_note += "; ";
            vac_note += vacuous_flags[i];
        }
    }
    out.push_back({"C12_AntiVacuousAudit", vacuous_flags.empty() ? "tercapai" : "hampa", static_cast<double>(vacuous_flags.size()), 0.0, vac_note});

    bool any_vac = !vacuous_flags.empty();
    size_t sup_cnt = 0;
    for (const auto& h : hypotheses) {
        if (h.vacuous) any_vac = true;
        if (h.supported) ++sup_cnt;
    }
    bool all_se_ok = true;
    for (const auto& p : policy_summary) {
        if (p.queue_wait_se < 1e-6) all_se_ok = false;
    }
    const char* c13_stat = any_vac ? "hampa" : ((policy_summary.size() == kNumPolicies && all_se_ok) ? "tercapai" : "belum tercapai");
    out.push_back({"C13_CRNAndHypotheses", c13_stat, static_cast<double>(sup_cnt), 3.0,
                   "policies=" + std::to_string(policy_summary.size()) + ", hyp_didukung=" + std::to_string(sup_cnt) + "/3"});

    const bool c14_ok = archive_verified && spec_lock_hash.size() == 64;
    out.push_back({"C14_ArchiveAndSpecLockIntegrity", c14_ok ? "tercapai" : "sebagian", c14_ok ? 1.0 : 0.0, 1.0,
                   std::string("archive_verified=") + (archive_verified ? "true" : "false") + ", spec_len=" + std::to_string(spec_lock_hash.size())});

    out.push_back({"C15_CppPortabilityAndTheory", (logic_lines_non_catalog >= 2775) ? "tercapai" : "belum tercapai", static_cast<double>(logic_lines_non_catalog), 2775.0,
                   "logic_lines_non_catalog=" + std::to_string(logic_lines_non_catalog)});

    return out;
}

}  // namespace komorebi
