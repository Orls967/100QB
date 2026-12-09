#include "grid.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    chronos::Config cfg = chronos::default_config();

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) {
            std::string m = argv[++i];
            if (m == "small") cfg = chronos::small_config();
            else cfg = chronos::default_config();
        } else if (arg == "--workers" && i + 1 < argc) {
            cfg.workers = std::atoi(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            cfg.out_dir = argv[++i];
        } else if (arg == "--seed" && i + 1 < argc) {
            cfg.seed = std::strtoull(argv[++i], nullptr, 10);
        }
    }

    chronos::Report rep = chronos::run_pipeline(cfg);
    std::cout << "Chronos (" << cfg.mode << ") completed in " << rep.runtime_seconds
              << "s | workers=" << rep.workers << " | checksum=" << rep.grid_checksum_fnv1a << "\n";
    std::cout << "Criteria summary: total=" << rep.criteria_summary.total
              << " tercapai=" << rep.criteria_summary.tercapai
              << " sebagian=" << rep.criteria_summary.sebagian
              << " belum_tercapai=" << rep.criteria_summary.belum_tercapai
              << " hampa=" << rep.criteria_summary.hampa
              << " belum_diketahui=" << rep.criteria_summary.belum_diketahui << "\n";
    return 0;
}
