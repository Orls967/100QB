#pragma once

#include "model.hpp"
#include "registry.hpp"
#include "types.hpp"
#include <string>
#include <vector>

namespace stoa {

struct HandFixtureResult {
    bool queue_fixture_ok = false;
    bool wear_fixture_ok = false;
    bool catalog_fixture_ok = false;
    bool interlib_fixture_ok = false;
    bool all_ok = false;
};

struct TraceAuditResult {
    bool valid = false;
    int32_t rows_checked = 0;
    int32_t out_of_range_steps = 0;
    int32_t invalid_events = 0;
};

struct RowAuditResult {
    int32_t non_finite_count = 0;
    int32_t oob_count = 0;
    int32_t ledger_unbalanced = 0;
    int32_t pair_mismatches = 0;
};

HandFixtureResult run_hand_fixtures();
TraceAuditResult audit_reference_trace(const Registry& reg, const PairNetwork& net);
RowAuditResult audit_all_rows(const std::vector<ScenarioMetrics>& rows);

} // namespace stoa
