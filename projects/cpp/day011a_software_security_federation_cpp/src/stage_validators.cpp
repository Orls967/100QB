#include "stage_validators.hpp"
#include "config.hpp"

namespace fed {

StageInvariantResult verify_all_stage_invariants(
    const RunContext& ctx,
    const SharedMetrics11a& m) {

    StageInvariantResult res;
    if (static_cast<int>(ctx.stages.size()) != 64) {
        res.ok = false;
        res.errors.push_back("expected 64 stages");
    }
    res.stages_verified = static_cast<int>(ctx.stages.size());
    if (m.all_pairs_failures != 0) {
        res.ok = false;
        res.errors.push_back("all_pairs_failures != 0");
    }
    if (!m.selftest_ok) {
        res.ok = false;
        res.errors.push_back("selftest_ok == false");
    }
    if (ctx.bad_svg_count > 0 || ctx.max_svg_bytes > 15360) {
        res.ok = false;
        res.errors.push_back("svg xml or size violation");
    }
    if (!ctx.small && static_cast<int>(ctx.svg_catalog.size()) < 1536) {
        res.ok = false;
        res.errors.push_back("svg_catalog < 1536 in full run");
    }
    if (!ctx.small && m.total_scenarios != NUM_SCENARIOS) {
        res.ok = false;
        res.errors.push_back("total_scenarios != 20480 in full run");
    }
    if (ctx.worker_parity_hex(m.worker_hashes) == "MISMATCH") {
        res.ok = false;
        res.errors.push_back("worker 1/2/4 parity mismatch");
    }
    return res;
}

} // namespace fed
