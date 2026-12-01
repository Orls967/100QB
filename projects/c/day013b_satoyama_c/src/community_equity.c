#include "community_equity.h"

#include <math.h>
#include <string.h>

static const uint16_t k_comm_ecos[SY_COMMUNITY_ECOS] = {10U, 14U, 17U, 18U, 27U, 35U, 40U, 44U};

void sy_analyze_community_equity(const SyRegistry *reg,
                                 const SyAnalyticsSummary *ana,
                                 const SyEcoAgg *eco_agg,
                                 SyCommunityEquityReport *out) {
    memset(out, 0, sizeof(*out));

    double consent_sum = 0.0;
    double min_s = 1.0, max_s = 0.0;

    for (uint32_t i = 0; i < SY_COMMUNITY_ECOS; ++i) {
        uint16_t eid = k_comm_ecos[i];
        const SyEcoMetricResult *em = &ana->eco_metrics[eid];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[eid];
        SyCommunityStat *cs = &out->sites[i];

        cs->eco_id = eid;
        cs->name = reg->ecosystems[eid].name;
        cs->served_share = em->served_ratio;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        cs->conflict_intensity = (double)eco_agg->eco_conflict[eid] / off;
        cs->resident_consent_idx = 1.0 - (cs->conflict_intensity * 0.08 + em->density_reject_ratio * 0.4);
        if (cs->resident_consent_idx < 0.0) cs->resident_consent_idx = 0.0;
        if (cs->resident_consent_idx > 1.0) cs->resident_consent_idx = 1.0;

        if (cs->served_share < min_s) min_s = cs->served_share;
        if (cs->served_share > max_s) max_s = cs->served_share;
        consent_sum += cs->resident_consent_idx;
    }

    out->mean_consent_idx = consent_sum / (double)SY_COMMUNITY_ECOS;

    double homestay_s = ana->eco_metrics[27].served_ratio;
    double hotel_s = ana->eco_metrics[26].served_ratio;
    out->homestay_to_hotel_ratio = (hotel_s > 1e-9) ? (homestay_s / hotel_s) : 0.0;
    out->cultural_load_balance = (max_s > 1e-9) ? (min_s / max_s) : 0.0;
}

bool sy_verify_community_equity_invariants(const SyCommunityEquityReport *rep) {
    for (uint32_t i = 0; i < SY_COMMUNITY_ECOS; ++i) {
        if (!isfinite(rep->sites[i].resident_consent_idx) ||
            !isfinite(rep->sites[i].served_share) ||
            !isfinite(rep->sites[i].conflict_intensity)) {
            return false;
        }
        if (rep->sites[i].resident_consent_idx < 0.0 ||
            rep->sites[i].resident_consent_idx > 1.0 + 1e-9) {
            return false;
        }
    }
    return isfinite(rep->mean_consent_idx) &&
           isfinite(rep->homestay_to_hotel_ratio) &&
           isfinite(rep->cultural_load_balance);
}
