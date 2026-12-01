#include "eco_capacity.h"

#include <math.h>
#include <string.h>

void sy_analyze_eco_capacity(const SyRegistry *reg,
                             const SyAnalyticsSummary *ana,
                             const SyEcoAgg *eco_agg,
                             SyEcoCapacityReport *out) {
    memset(out, 0, sizeof(*out));

    double rec_sum = 0.0, conf_sum = 0.0;
    double nat_g = 0.0, cul_g = 0.0, hub_g = 0.0;
    uint32_t n_nat = 0, n_cul = 0, n_hub = 0;

    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        const SyEcosystemSpec *es = &reg->ecosystems[e];
        const SyEcoMetricResult *em = &ana->eco_metrics[e];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[e];
        SyEcoCapacityProfile *p = &out->profiles[e];

        p->eco_id = (uint16_t)e;
        double frag = (double)es->eco_fragility_bp / 10000.0;
        double drej = em->density_reject_ratio;
        p->recovery_margin = (1.0 - frag * 0.5) * (1.0 - drej);
        if (p->recovery_margin < 0.0) p->recovery_margin = 0.0;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        double conf_r = (double)eco_agg->eco_conflict[e] / off;
        p->conflict_headroom = 1.0 - (conf_r * 0.1);
        if (p->conflict_headroom < 0.0) p->conflict_headroom = 0.0;

        p->benchmark_gap_bp = em->specific_metric_bp - (double)es->benchmark_target_bp;
        p->fragile_alert = (es->eco_fragility_bp >= 8000 && p->recovery_margin < 0.45);
        if (p->fragile_alert) out->fragile_alert_count++;
        if (em->meets_benchmark) out->benchmark_pass_count++;

        rec_sum += p->recovery_margin;
        conf_sum += p->conflict_headroom;

        if (es->category == CAT_NATURE) {
            nat_g += p->benchmark_gap_bp;
            n_nat++;
        } else if (es->category == CAT_CULTURE) {
            cul_g += p->benchmark_gap_bp;
            n_cul++;
        } else {
            hub_g += p->benchmark_gap_bp;
            n_hub++;
        }
    }

    out->mean_recovery_margin = rec_sum / (double)SY_NUM_ECOSYSTEMS;
    out->mean_conflict_headroom = conf_sum / (double)SY_NUM_ECOSYSTEMS;
    if (n_nat > 0U) out->nature_mean_gap_bp = nat_g / (double)n_nat;
    if (n_cul > 0U) out->culture_mean_gap_bp = cul_g / (double)n_cul;
    if (n_hub > 0U) out->hub_mean_gap_bp = hub_g / (double)n_hub;
}

bool sy_verify_eco_capacity_invariants(const SyEcoCapacityReport *rep) {
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(rep->profiles[e].recovery_margin) ||
            !isfinite(rep->profiles[e].conflict_headroom) ||
            !isfinite(rep->profiles[e].benchmark_gap_bp)) {
            return false;
        }
        if (rep->profiles[e].recovery_margin < 0.0 ||
            rep->profiles[e].recovery_margin > 1.0 + 1e-9) {
            return false;
        }
    }
    return isfinite(rep->mean_recovery_margin) &&
           isfinite(rep->mean_conflict_headroom);
}
