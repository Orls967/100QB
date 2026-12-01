#include "sanitation_waste.h"

#include <math.h>
#include <string.h>

void sy_analyze_sanitation_waste(const SyRegistry *reg,
                                 const SyEcoAgg *eco_agg,
                                 const SyAnalyticsSummary *ana,
                                 SySanitationWasteReport *out) {
    memset(out, 0, sizeof(*out));

    double san_base = ana->eco_metrics[49].served_ratio;
    double med_base = ana->eco_metrics[48].served_ratio;
    double cov_sum = 0.0, med_sum = 0.0;

    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        const SyEcosystemSpec *es = &reg->ecosystems[e];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[e];
        SyEcoSanitationStat *st = &out->sites[e];

        st->eco_id = (uint16_t)e;
        double cat_wt = (es->category == CAT_HUB) ? 0.85 :
                        ((es->category == CAT_CULTURE) ? 1.15 : 0.95);
        st->waste_load_ph = (double)el->served_ph * cat_wt * 0.01;
        out->total_waste_load_ph += st->waste_load_ph;

        double load_ratio = ana->eco_metrics[e].served_ratio;
        st->sanitation_coverage = (load_ratio > 0.0) ? (san_base / (load_ratio + 0.5)) : 1.0;
        if (st->sanitation_coverage > 1.0) st->sanitation_coverage = 1.0;

        double frag = (double)es->eco_fragility_bp / 10000.0;
        st->medical_buffer_ratio = med_base * (1.1 - frag * 0.3);
        if (st->medical_buffer_ratio < 0.0) st->medical_buffer_ratio = 0.0;
        if (st->medical_buffer_ratio > 1.0) st->medical_buffer_ratio = 1.0;

        st->overload_risk = (st->sanitation_coverage < 0.25);
        if (st->overload_risk) out->overload_risk_count++;

        cov_sum += st->sanitation_coverage;
        med_sum += st->medical_buffer_ratio;
    }

    out->mean_sanitation_coverage = cov_sum / (double)SY_NUM_ECOSYSTEMS;
    out->mean_medical_buffer = med_sum / (double)SY_NUM_ECOSYSTEMS;
}

bool sy_verify_sanitation_waste_invariants(const SySanitationWasteReport *rep) {
    if (!isfinite(rep->total_waste_load_ph) ||
        !isfinite(rep->mean_sanitation_coverage) ||
        !isfinite(rep->mean_medical_buffer)) {
        return false;
    }
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(rep->sites[e].waste_load_ph) ||
            !isfinite(rep->sites[e].sanitation_coverage) ||
            !isfinite(rep->sites[e].medical_buffer_ratio)) {
            return false;
        }
        if (rep->sites[e].sanitation_coverage < 0.0 ||
            rep->sites[e].sanitation_coverage > 1.0 + 1e-9) {
            return false;
        }
    }
    return true;
}
