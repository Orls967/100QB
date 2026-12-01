#include "diversion_graph.h"

#include <math.h>
#include <string.h>

void sy_analyze_diversion_graph(const SyRegistry *reg,
                                const SyEcoAgg *eco_agg,
                                const SyAnalyticsSummary *ana,
                                SyDiversionGraphReport *out) {
    memset(out, 0, sizeof(*out));

    int64_t tot_off = 0, tot_div = 0, tot_wait = 0, tot_rej = 0;
    double cat_srv[3] = {0}, cat_div[3] = {0};

    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        const SyQuotaLedger *el = &eco_agg->eco_ledger[e];
        uint8_t c = (uint8_t)reg->ecosystems[e].category;
        tot_off += el->offered_ph;
        tot_div += el->diverted_ph;
        tot_wait += el->waitlisted_ph;
        tot_rej += el->rejected_ph;

        if (c < 3U) {
            cat_srv[c] += (double)el->served_ph;
            cat_div[c] += (double)el->diverted_ph;
        }

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        out->eco_net_balance[e] = ((double)el->served_ph - (double)el->diverted_ph) / off;
    }

    double sum_srv = cat_srv[0] + cat_srv[1] + cat_srv[2];
    if (sum_srv > 0.0) {
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) {
                out->cat_flow[a][b] = (cat_div[a] * (cat_srv[b] / sum_srv)) / (sum_srv + 1.0);
            }
        }
    }

    if (tot_off > 0) {
        out->total_diversion_eff = (double)tot_div / (double)(tot_div + tot_rej + 1LL);
        out->waitlist_overflow_ratio = (double)tot_wait / (double)tot_off;
    }

    double max_b = -1e300, min_b = 1e300;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (ana->eco_metrics[e].served_ratio > max_b) {
            max_b = ana->eco_metrics[e].served_ratio;
            out->top_sink_eco = (uint16_t)e;
        }
        if (out->eco_net_balance[e] < min_b) {
            min_b = out->eco_net_balance[e];
            out->top_source_eco = (uint16_t)e;
        }
    }
}

bool sy_verify_diversion_graph_invariants(const SyDiversionGraphReport *rep) {
    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {
            if (!isfinite(rep->cat_flow[a][b]) || rep->cat_flow[a][b] < 0.0) return false;
        }
    }
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(rep->eco_net_balance[e])) return false;
    }
    return isfinite(rep->total_diversion_eff) &&
           isfinite(rep->waitlist_overflow_ratio) &&
           rep->total_diversion_eff >= 0.0 &&
           rep->total_diversion_eff <= 1.0 + 1e-9;
}
