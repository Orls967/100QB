#include "safety_audit.h"

#include <math.h>
#include <string.h>

static const uint16_t k_risk_ecos[SY_RISK_ECOS] = {1U, 3U, 4U, 6U, 34U, 39U};

void sy_analyze_safety_audit(const SyRegistry *reg,
                             const SyAnalyticsSummary *ana,
                             const SyEcoAgg *eco_agg,
                             SySafetyAuditReport *out) {
    memset(out, 0, sizeof(*out));

    double comp_sum = 0.0;
    for (uint32_t i = 0; i < SY_RISK_ECOS; ++i) {
        uint16_t eid = k_risk_ecos[i];
        const SyEcoMetricResult *em = &ana->eco_metrics[eid];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[eid];
        SyRiskEcoStat *st = &out->sites[i];

        st->eco_id = eid;
        st->name = reg->ecosystems[eid].name;
        st->safety_compliance = 1.0 - em->density_reject_ratio;
        if (st->safety_compliance < 0.0) st->safety_compliance = 0.0;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        st->diversion_fallback_ratio = (double)el->diverted_ph / off;
        st->stress_score = em->density_reject_ratio * 0.7 + ((double)el->noshow_ph / off) * 0.3;
        st->alert = (st->safety_compliance < 0.30);
        if (st->alert) out->alert_count++;
        comp_sum += st->safety_compliance;
    }

    out->med_capacity_ratio = ana->eco_metrics[48].served_ratio;
    out->san_capacity_ratio = ana->eco_metrics[49].served_ratio;
    out->mean_risk_compliance = comp_sum / (double)SY_RISK_ECOS;
}

bool sy_verify_safety_audit_invariants(const SySafetyAuditReport *rep) {
    for (uint32_t i = 0; i < SY_RISK_ECOS; ++i) {
        if (!isfinite(rep->sites[i].safety_compliance) ||
            !isfinite(rep->sites[i].diversion_fallback_ratio) ||
            !isfinite(rep->sites[i].stress_score)) {
            return false;
        }
        if (rep->sites[i].safety_compliance < 0.0 ||
            rep->sites[i].safety_compliance > 1.0 + 1e-9) {
            return false;
        }
    }
    return isfinite(rep->med_capacity_ratio) &&
           isfinite(rep->san_capacity_ratio) &&
           isfinite(rep->mean_risk_compliance);
}
