#pragma once
#include "config.hpp"
#include "model.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct TelemetryBucket {
    int bucket_id;
    int start_step;
    int end_step;
    double mean_exposure;
    double mean_availability;
    double mean_cost;
};

std::vector<TelemetryBucket> compute_lag_telemetry_buckets(
    const std::vector<ScenarioResult>& results);

std::string format_telemetry_buckets_csv(
    const std::vector<TelemetryBucket>& buckets);

} // namespace fed
