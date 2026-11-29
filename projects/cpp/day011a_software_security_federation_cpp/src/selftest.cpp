#include "selftest.hpp"
#include "dep_graph.hpp"
#include "model.hpp"
#include "registry.hpp"
#include "rng.hpp"

namespace fed {

bool run_selftest(SelftestOutcome& out, std::string& err) {
    SplitMix64 rng(0x11A02026ULL);
    for (int i = 0; i < 8; ++i) out.rng_ref_u64 = rng.next_u64();

    const auto& reg = canonical_registry();
    if (!reg.validate(err)) return false;

    const auto& graph = canonical_dep_graph();
    if (!graph.audit(err)) return false;

    // Zero-vuln control scenario check + full 65,280 all-pairs audit
    ScenarioParams zero_p{0, "selftest_zero", 0, 0, 0, 1, 2, 0, 0, 0x11A0ULL};
    ScenarioResult zero_r = simulate_scenario(zero_p, reg, graph, nullptr);
    out.covered_pairs = zero_r.directed_pairs_covered;
    out.missing_pairs = zero_r.missing_pairs;
    out.self_pairs = zero_r.self_pairs;
    out.zero_ctrl_exposure_fp = zero_r.exposure_duration_fp;

    if (zero_r.directed_pairs_covered != DIRECTED_PAIRS || zero_r.missing_pairs != 0 || zero_r.self_pairs != 0) {
        err = "all-pairs coverage check failed in selftest";
        return false;
    }
    if (zero_r.exposure_duration_fp != 0 || zero_r.downtime_fp != 0 || zero_r.affected_entities != 0) {
        err = "zero-vuln control produced nonzero exposure";
        return false;
    }

    // Active vuln determinism check
    ScenarioParams act_p{1, "selftest_act", 3, 3, 2, 2, 2, 2, 7, 0x22B0ULL};
    ScenarioResult r1 = simulate_scenario(act_p, reg, graph, nullptr);
    ScenarioResult r2 = simulate_scenario(act_p, reg, graph, nullptr);
    if (r1.interaction_digest_u64 != r2.interaction_digest_u64 ||
        r1.exposure_duration_fp != r2.exposure_duration_fp ||
        r1.directed_pairs_covered != DIRECTED_PAIRS) {
        err = "active scenario determinism or all-pairs check failed";
        return false;
    }

    out.all_ok = true;
    return true;
}

} // namespace fed
