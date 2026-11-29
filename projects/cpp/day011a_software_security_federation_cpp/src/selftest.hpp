#pragma once
#include <cstdint>
#include <string>

namespace fed {

struct SelftestOutcome {
    bool all_ok = false;
    uint64_t rng_ref_u64 = 0;
    int covered_pairs = 0;
    int missing_pairs = 0;
    int self_pairs = 0;
    int64_t zero_ctrl_exposure_fp = 0;
};

bool run_selftest(SelftestOutcome& out, std::string& err);

} // namespace fed
