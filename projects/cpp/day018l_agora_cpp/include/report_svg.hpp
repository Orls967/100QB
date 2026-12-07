#pragma once
#include "model.hpp"
#include "registry.hpp"
#include "stats.hpp"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace agora {

inline constexpr std::size_t kFullSvgCount = 6600;
inline constexpr std::size_t kSmallSvgCount = 24;

std::pair<std::vector<std::string>, std::string> GenerateSvgs(
    const std::string& out_dir,
    const std::vector<ScenarioRow>& rows,
    const std::vector<PolicyCrnSummary>& policies,
    const std::vector<EcosystemBenchmark>& ecos,
    std::size_t target_count
);

} // namespace agora
