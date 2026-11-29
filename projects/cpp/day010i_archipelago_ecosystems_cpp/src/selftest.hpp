#pragma once
#include <cstdint>
#include <string>

namespace nawasagara {

struct SelftestOutcome {
    uint64_t rng_ref_u64 = 0;
    int64_t max_mass_bal_err_fp = 0;
    int64_t zero_harv_bio_fp = 0;
    int64_t heavy_harv_bio_fp = 0;
    int64_t budget_units_fp = 0;
    int64_t jain_balanced_fp = 0;
    int64_t jain_skewed_fp = 0;
    bool all_ok = false;
};

bool run_selftest(SelftestOutcome& out, std::string& err_msg);

} // namespace nawasagara
