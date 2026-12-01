#include "heritage_buffers.h"

#include <math.h>
#include <string.h>

static const uint16_t k_her_ecos[SY_HERITAGE_ECOS] = {
    13U, 14U, 15U, 16U, 17U, 18U, 41U, 42U, 43U, 45U
};

void sy_analyze_heritage_buffers(const SyRegistry *reg,
                                 const SyEcoAgg *eco_agg,
                                 const SyAnalyticsSummary *ana,
                                 SyHeritageBufferReport *out) {
    memset(out, 0, sizeof(*out));

    double rev_sum = 0.0, qa_sum = 0.0;
    for (uint32_t i = 0; i < SY_HERITAGE_ECOS; ++i) {
        uint16_t eid = k_her_ecos[i];
        const SyEcoMetricResult *em = &ana->eco_metrics[eid];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[eid];
        SyHeritageSiteStat *hs = &out->sites[i];

        hs->eco_id = eid;
        hs->name = reg->ecosystems[eid].name;
        hs->reverence_score = (1.0 - em->density_reject_ratio) * 0.65 + em->served_ratio * 0.35;
        if (hs->reverence_score < 0.0) hs->reverence_score = 0.0;
        if (hs->reverence_score > 1.0) hs->reverence_score = 1.0;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        hs->queue_absorb_ratio = (double)(el->waitlisted_ph + el->diverted_ph) / off;
        hs->buffer_strained = (hs->reverence_score < 0.35);
        if (hs->buffer_strained) out->strained_count++;

        rev_sum += hs->reverence_score;
        qa_sum += hs->queue_absorb_ratio;
    }

    out->mean_reverence_score = rev_sum / (double)SY_HERITAGE_ECOS;
    out->mean_queue_absorb = qa_sum / (double)SY_HERITAGE_ECOS;
}

bool sy_verify_heritage_buffer_invariants(const SyHeritageBufferReport *rep) {
    for (uint32_t i = 0; i < SY_HERITAGE_ECOS; ++i) {
        if (!isfinite(rep->sites[i].reverence_score) ||
            !isfinite(rep->sites[i].queue_absorb_ratio)) {
            return false;
        }
        if (rep->sites[i].reverence_score < 0.0 ||
            rep->sites[i].reverence_score > 1.0 + 1e-9) {
            return false;
        }
    }
    return isfinite(rep->mean_reverence_score) && isfinite(rep->mean_queue_absorb);
}
