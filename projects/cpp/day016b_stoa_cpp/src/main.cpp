#include "output.hpp"
#include <cstdlib>
#include <cstring>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        return stoa::run_small_mode("out", 4, nullptr);
    }
    std::string cmd = argv[1];
    std::string out_dir = "out";
    std::string small_out = "out";
    int32_t workers = 8;

    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (std::strcmp(argv[i], "--small-out") == 0 && i + 1 < argc) {
            small_out = argv[++i];
        } else if (std::strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = std::atoi(argv[++i]);
        }
    }

    if (cmd == "small") {
        return stoa::run_small_mode(out_dir, workers, nullptr);
    }
    if (cmd == "run") {
        return stoa::run_full_mode(out_dir, small_out, workers);
    }
    if (cmd == "bench") {
        return stoa::run_bench_mode(out_dir, workers);
    }
    if (cmd == "workers") {
        int32_t w = (argc >= 3) ? std::atoi(argv[2]) : 1;
        return stoa::run_workers_parity(w);
    }
    if (cmd == "finalize") {
        return stoa::run_finalize(out_dir, small_out);
    }
    return 1;
}
