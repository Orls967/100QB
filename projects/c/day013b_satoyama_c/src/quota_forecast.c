#include "quota_forecast.h"

#include <math.h>
#include <string.h>

void sy_analyze_quota_forecast(const SyRegistry *reg,
                               const SyEcoAgg *eco_agg,
                               const SyDeepAnalytics *deep,
                               SyQuotaForecastReport *out) {
    memset(out, 0, sizeof(*out));

    double clr_sum = 0.0, risk_sum = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        const SyEcosystemSpec *es = &reg->ecosystems[e];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[e];
        SyEcoForecast *ef = &out->ecosystems[e];

        ef->eco_id = (uint16_t)e;
        ef->baseline_demand_ph = (double)es->base_demand_ph;
        double seas_mult = (es->season == SEASON_STRONG) ? 1.48 :
                           ((es->season == SEASON_MODERATE) ? 1.22 : 1.06);
        ef->peak_forecast_ph = ef->baseline_demand_ph * seas_mult;

        double tot_avail = (double)(el->served_ph + el->waitlisted_ph + el->diverted_ph);
        ef->waitlist_clearance_rate = (tot_avail > 0.0)
                                          ? ((double)el->served_ph / tot_avail)
                                          : 0.0;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        double rej_r = (double)el->rejected_ph / off;
        double wait_r = (double)el->waitlisted_ph / off;
        ef->saturation_risk_score = rej_r * 0.65 + wait_r * 0.35;
        ef->high_risk = (ef->saturation_risk_score > 0.35);
        if (ef->high_risk) out->high_risk_count++;

        ef->dynamic_price_yield = (double)el->served_ph * 0.001 *
                                  (1.0 + (double)es->eco_fragility_bp / 20000.0);

        clr_sum += ef->waitlist_clearance_rate;
        risk_sum += ef->saturation_risk_score;
    }

    out->mean_clearance_rate = clr_sum / (double)SY_NUM_ECOSYSTEMS;
    out->mean_saturation_risk = risk_sum / (double)SY_NUM_ECOSYSTEMS;

    double p_cost_0 = deep->prices[0].mean_cost_k;
    double p_cost_4 = deep->prices[SY_NUM_PRICES - 1U].mean_cost_k;
    out->price_revenue_efficiency = (p_cost_0 > 1e-6) ? (p_cost_4 / p_cost_0) : 1.0;
}

bool sy_verify_quota_forecast_invariants(const SyQuotaForecastReport *rep) {
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(rep->ecosystems[e].peak_forecast_ph) ||
            !isfinite(rep->ecosystems[e].waitlist_clearance_rate) ||
            !isfinite(rep->ecosystems[e].saturation_risk_score) ||
            !isfinite(rep->ecosystems[e].dynamic_price_yield)) {
            return false;
        }
        if (rep->ecosystems[e].waitlist_clearance_rate < 0.0 ||
            rep->ecosystems[e].waitlist_clearance_rate > 1.0 + 1e-9) {
            return false;
        }
    }
    return isfinite(rep->mean_clearance_rate) &&
           isfinite(rep->mean_saturation_risk) &&
           isfinite(rep->price_revenue_efficiency);
}
