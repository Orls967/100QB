#include "telemetry_monitor.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

std::vector<TelemetryBucket> compute_lag_telemetry_buckets(
    const std::vector<ScenarioResult>& results) {

    std::vector<TelemetryBucket> out(NUM_LAG_PROFILES);
    std::array<int, NUM_LAG_PROFILES> cnt{};
    for (int i = 0; i < NUM_LAG_PROFILES; ++i) {
        out[i].bucket_id = i;
        out[i].start_step = i * (NUM_STEPS / NUM_LAG_PROFILES);
        out[i].end_step = (i + 1) * (NUM_STEPS / NUM_LAG_PROFILES) - 1;
    }
    for (const auto& r : results) {
        int b = r.lag_profile;
        out[b].mean_exposure += static_cast<double>(r.exposure_duration_fp) / FP_SCALE;
        out[b].mean_availability += static_cast<double>(r.availability_fp) / FP_SCALE;
        out[b].mean_cost += static_cast<double>(r.cost_fp) / FP_SCALE;
        cnt[b] += 1;
    }
    for (int i = 0; i < NUM_LAG_PROFILES; ++i) {
        double c = std::max(1, cnt[i]);
        out[i].mean_exposure /= c;
        out[i].mean_availability /= c;
        out[i].mean_cost /= c;
    }
    return out;
}

std::string format_telemetry_buckets_csv(
    const std::vector<TelemetryBucket>& buckets) {

    std::ostringstream os;
    os << "bucket_id,start_step,end_step,mean_exposure,mean_availability,mean_cost\n";
    for (const auto& b : buckets) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%d,%d,%d,%.4f,%.4f,%.4f\n",
                      b.bucket_id, b.start_step, b.end_step,
                      b.mean_exposure, b.mean_availability, b.mean_cost);
        os << buf;
    }
    return os.str();
}

} // namespace fed
