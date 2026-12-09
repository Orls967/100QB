#pragma once
#include <string>
#include <vector>

namespace allmend {

constexpr int TOTAL_STAGES = 165;

struct StageArtifact {
    std::string id;
    std::string group;
    std::string title;
    std::string artifact;
    std::string status;
};

std::vector<StageArtifact> build_all_stages();

} // namespace allmend
