#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"

namespace transhumance {

struct TraceRecord {
    std::string scenario;
    std::size_t tick = 0;
    std::string event;
};

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& spec,
    std::vector<TraceRecord>* trace_out = nullptr);

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    std::size_t num_workers,
    std::vector<TraceRecord>* trace_out = nullptr);

} // namespace transhumance
