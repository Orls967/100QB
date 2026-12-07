#pragma once

#include <string>
#include <vector>

namespace komorebi {

inline constexpr size_t kNumStages = 165;

struct StageRecord {
    std::string code;
    char group = 'A';
    std::string title;
};

bool EmitStages(const std::string& out_dir, const std::string& run_hash, std::vector<StageRecord>& out_records);

}  // namespace komorebi
