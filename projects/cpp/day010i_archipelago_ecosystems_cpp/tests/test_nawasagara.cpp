#include "rng.hpp"
#include "scenario.hpp"
#include "selftest.hpp"
#include "stats.hpp"
#include <iostream>
#include <stdexcept>

using namespace nawasagara;

int main() {
    SelftestOutcome st;
    std::string err;
    if (!run_selftest(st, err) || !st.all_ok) {
        std::cerr << "selftest failed: " << err << "\n";
        return 1;
    }
    auto jobs = build_factorial_jobs(true);
    auto hash_for = [&](int w) {
        auto recs = run_factorial(jobs, w);
        uint64_t h = FNV_OFFSET;
        for (const auto& r : recs) {
            std::string line = fmt_fp4(r.total_bio_fp) + ":" + fmt_fp4(r.mangrove_recruit) + ":" + fmt_fp4(r.coral_cover);
            h = fnv1a_str(line.data(), line.size(), h);
        }
        return h;
    };
    uint64_t h1 = hash_for(1);
    uint64_t h2 = hash_for(2);
    uint64_t h4 = hash_for(4);
    if (h1 != h2 || h2 != h4) {
        std::cerr << "worker parity mismatch\n";
        return 1;
    }
    auto s1 = sample_crn_shock(5, 17);
    auto s2 = sample_crn_shock(5, 17);
    if (s1.seed != s2.seed || s1.dist_mult_fp != s2.dist_mult_fp) {
        std::cerr << "CRN shock mismatch\n";
        return 1;
    }
    std::cout << "[test_nawasagara] 3/3 tests passed | rng=" << std::hex << st.rng_ref_u64 << std::dec << "\n";
    return 0;
}
