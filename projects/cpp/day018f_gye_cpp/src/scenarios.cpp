#include "scenarios.hpp"

#include <cstdio>

namespace gye {

std::vector<ScenarioSpec> build_all_scenarios() {
    std::vector<ScenarioSpec> specs;
    specs.reserve(FULL_SCENARIO_COUNT);
    std::size_t id = 0;
    for (std::size_t d = 0; d < NUM_DISRUPTIONS; ++d) {
        for (std::size_t h = 0; h < NUM_HAZ_REGIMES; ++h) {
            for (std::size_t m = 0; m < NUM_MEMB_REGIMES; ++m) {
                for (std::size_t c = 0; c < NUM_CAP_LEVELS; ++c) {
                    for (std::size_t r = 0; r < NUM_PAYOUT_RULES; ++r) {
                        // CRN: same base seed across policies (POL_0..POL_8) for identical (d,h,m,c,r)
                        const std::uint64_t crn_seed =
                            0x9e3779b97f4a7c15ULL ^
                            (static_cast<std::uint64_t>(d) * 1000003ULL) ^
                            (static_cast<std::uint64_t>(h) * 1000033ULL) ^
                            (static_cast<std::uint64_t>(m) * 1000037ULL) ^
                            (static_cast<std::uint64_t>(c) * 1000039ULL) ^
                            (static_cast<std::uint64_t>(r) * 1000081ULL);
                        for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
                            ScenarioSpec s;
                            s.id = id++;
                            s.disruption = d;
                            s.haz_regime = h;
                            s.memb_regime = m;
                            s.cap_level = c;
                            s.payout_rule = r;
                            s.pol = p;
                            s.seed = crn_seed;
                            specs.push_back(s);
                        }
                    }
                }
            }
        }
    }
    return specs;
}

std::vector<ScenarioSpec> build_small_scenarios() {
    std::vector<ScenarioSpec> specs;
    const std::size_t d_list[4] = {0, 1, 5, 8};
    const std::size_t h_list[3] = {0, 2, 8};
    const std::size_t m_list[2] = {0, 2};
    const std::size_t c_list[2] = {1, 2};
    const std::size_t r_list[2] = {1, 3};
    std::size_t id = 0;
    for (std::size_t d : d_list) {
        for (std::size_t h : h_list) {
            for (std::size_t m : m_list) {
                for (std::size_t c : c_list) {
                    for (std::size_t r : r_list) {
                        const std::uint64_t crn_seed =
                            0x9e3779b97f4a7c15ULL ^
                            (static_cast<std::uint64_t>(d) * 1000003ULL) ^
                            (static_cast<std::uint64_t>(h) * 1000033ULL) ^
                            (static_cast<std::uint64_t>(m) * 1000037ULL) ^
                            (static_cast<std::uint64_t>(c) * 1000039ULL) ^
                            (static_cast<std::uint64_t>(r) * 1000081ULL);
                        for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
                            ScenarioSpec s;
                            s.id = id++;
                            s.disruption = d;
                            s.haz_regime = h;
                            s.memb_regime = m;
                            s.cap_level = c;
                            s.payout_rule = r;
                            s.pol = p;
                            s.seed = crn_seed;
                            specs.push_back(s);
                        }
                    }
                }
            }
        }
    }
    return specs;
}

std::vector<std::size_t> select_sample_indices() {
    std::vector<std::size_t> idx;
    idx.reserve(60);
    for (std::size_t k = 0; k < 60; ++k) {
        idx.push_back(k);
    }
    return idx;
}

std::string scenario_csv_header(bool include_scenario_col) {
    std::string hdr;
    if (include_scenario_col) {
        hdr += "_scenario,";
    }
    hdr += "scenario_id,disruption,haz_regime,memb_regime,cap_level,payout_rule,pol,"
           "expected_pairs,observed_pairs,missing_pairs,self_pairs,"
           "initial_reserve_fund_unit,premium_collected_fund_unit,reinsurance_received_fund_unit,"
           "claims_paid_fund_unit,admin_cost_fund_unit,reinsurance_premium_paid_fund_unit,"
           "final_reserve_fund_unit,reserve_depletion_unit,"
           "initial_open_claim_unit,filed_claim_unit,paid_claim_unit,denied_claim_unit,final_open_claim_unit,"
           "initial_insured_value_unit,enrolled_value_unit,withdrawn_value_unit,expired_value_unit,final_insured_value_unit,"
           "member_exit_unit,basis_risk_gap_unit,median_payout_delay_tick,solvency_ratio,"
           "loss_correlation_index,insured_value_retention_ratio,median_recovery_tick,pair_score_mean,max_ledger_residual";
    return hdr;
}

std::string scenario_csv_row(const ScenarioResult& r, bool include_scenario_col) {
    char buf[1024];
    int pos = 0;
    if (include_scenario_col) {
        pos += std::snprintf(buf + pos, sizeof(buf) - static_cast<std::size_t>(pos), "sc_%05zu,", r.scenario_id);
    }
    std::snprintf(
        buf + pos,
        sizeof(buf) - static_cast<std::size_t>(pos),
        "%zu,%zu,%zu,%zu,%zu,%zu,%zu,"
        "%zu,%zu,%zu,%zu,"
        "%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,"
        "%lld,%lld,%lld,%lld,%lld,"
        "%lld,%lld,%lld,%lld,%lld,"
        "%lld,%lld,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%lld",
        r.scenario_id, r.disruption, r.haz_regime, r.memb_regime, r.cap_level, r.payout_rule, r.pol,
        r.expected_pairs, r.observed_pairs, r.missing_pairs, r.self_pairs,
        static_cast<long long>(r.initial_reserve_fund_unit),
        static_cast<long long>(r.premium_collected_fund_unit),
        static_cast<long long>(r.reinsurance_received_fund_unit),
        static_cast<long long>(r.claims_paid_fund_unit),
        static_cast<long long>(r.admin_cost_fund_unit),
        static_cast<long long>(r.reinsurance_premium_paid_fund_unit),
        static_cast<long long>(r.final_reserve_fund_unit),
        static_cast<long long>(r.reserve_depletion_unit),
        static_cast<long long>(r.initial_open_claim_unit),
        static_cast<long long>(r.filed_claim_unit),
        static_cast<long long>(r.paid_claim_unit),
        static_cast<long long>(r.denied_claim_unit),
        static_cast<long long>(r.final_open_claim_unit),
        static_cast<long long>(r.initial_insured_value_unit),
        static_cast<long long>(r.enrolled_value_unit),
        static_cast<long long>(r.withdrawn_value_unit),
        static_cast<long long>(r.expired_value_unit),
        static_cast<long long>(r.final_insured_value_unit),
        static_cast<long long>(r.member_exit_unit),
        static_cast<long long>(r.basis_risk_gap_unit),
        r.median_payout_delay_tick,
        r.solvency_ratio,
        r.loss_correlation_index,
        r.insured_value_retention_ratio,
        r.median_recovery_tick,
        r.pair_score_mean,
        static_cast<long long>(r.max_ledger_residual));
    return std::string(buf);
}

} // namespace gye
