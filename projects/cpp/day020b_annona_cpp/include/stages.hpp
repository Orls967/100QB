#pragma once

#include <string>
#include <vector>

namespace annona::stages {

struct StageEntry {
    std::string stage_id;
    std::string group;
    std::string title;
    std::string artifact;
    std::string status;
};

std::vector<StageEntry> build_all_stages();

} // namespace annona::stages
