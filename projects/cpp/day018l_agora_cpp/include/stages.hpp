#pragma once
#include "model.hpp"
#include "registry.hpp"
#include <cstddef>
#include <vector>

namespace agora {

struct StageTiming {
    std::size_t stage_id;
    const char* label;
    int64_t duration_us;
};

struct SimulationPipelineResult {
    Registry registry;
    std::size_t distinct_ecosystems;
    std::size_t unused_roles;
    std::size_t min_entities_per_role;
    bool catalog_ok;
    bool hand_ok;
    bool trace_ok;
    double placebo_diff;
    std::vector<ScenarioRow> rows;
    std::vector<TraceEntry> traces;
    std::vector<StageTiming> stages;
};

SimulationPipelineResult ExecuteAgoraPipeline(bool small_mode, std::size_t workers);

} // namespace agora
