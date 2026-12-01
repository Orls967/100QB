#ifndef SY_QUOTA_FORECAST_H
#define SY_QUOTA_FORECAST_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t eco_id;
    double baseline_demand_ph;
    double peak_forecast_ph;
    double waitlist_clearance_rate;
    double dynamic_price_yield;
    double saturation_risk_score;
    bool high_risk;
} SyEcoForecast;

typedef struct {
    SyEcoForecast ecosystems[SY_NUM_ECOSYSTEMS];
    double mean_clearance_rate;
    double mean_saturation_risk;
    double price_revenue_efficiency;
    uint32_t high_risk_count;
} SyQuotaForecastReport;

void sy_analyze_quota_forecast(const SyRegistry *reg,
                               const SyEcoAgg *eco_agg,
                               const SyDeepAnalytics *deep,
                               SyQuotaForecastReport *out);

bool sy_verify_quota_forecast_invariants(const SyQuotaForecastReport *rep);

#endif /* SY_QUOTA_FORECAST_H */
