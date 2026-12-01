#include "transport_hubs.h"

#include <math.h>
#include <string.h>

static const uint16_t k_hub_ecos[SY_NUM_HUBS] = {21U, 22U, 23U, 24U, 25U, 46U, 47U};

void sy_analyze_hub_network(const SyRegistry *reg,
                            const SyEcoAgg *eco_agg,
                            const SyAnalyticsSummary *ana,
                            SyHubNetworkReport *out) {
    memset(out, 0, sizeof(*out));

    int64_t tot_off = 0, tot_srv = 0;
    for (uint32_t h = 0; h < SY_NUM_HUBS; ++h) {
        uint16_t eid = k_hub_ecos[h];
        const SyQuotaLedger *el = &eco_agg->eco_ledger[eid];
        SyHubStat *hs = &out->hubs[h];

        hs->eco_id = eid;
        hs->hub_name = reg->ecosystems[eid].name;
        hs->offered_ph = el->offered_ph;
        hs->served_ph = el->served_ph;
        hs->diverted_ph = el->diverted_ph;
        hs->waitlisted_ph = el->waitlisted_ph;

        double off = (el->offered_ph > 0) ? (double)el->offered_ph : 1.0;
        hs->throughput_ratio = (double)(el->served_ph + el->diverted_ph) / off;
        hs->bottleneck_pressure = (double)(el->waitlisted_ph + el->rejected_ph) / off;
        hs->saturated = (hs->bottleneck_pressure > 0.35);
        if (hs->saturated) out->saturated_hub_count++;

        tot_off += el->offered_ph;
        tot_srv += el->served_ph + el->diverted_ph;
    }

    out->total_hub_throughput = (tot_off > 0) ? ((double)tot_srv / (double)tot_off) : 0.0;

    /* Emergency medical (E48) + Waste sanitation (E49) load */
    double med_u = ana->eco_metrics[48].served_ratio;
    double san_u = ana->eco_metrics[49].served_ratio;
    out->med_sanitation_load = 0.5 * (med_u + san_u);

    double nat_srv = 0.0, cul_srv = 0.0, all_srv = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        double s = (double)eco_agg->eco_ledger[e].served_ph;
        all_srv += s;
        if (reg->ecosystems[e].category == CAT_NATURE) nat_srv += s;
        else if (reg->ecosystems[e].category == CAT_CULTURE) cul_srv += s;
    }
    if (all_srv > 0.0) {
        out->nature_feeder_share = nat_srv / all_srv;
        out->culture_feeder_share = cul_srv / all_srv;
    }
}

bool sy_verify_hub_network_invariants(const SyHubNetworkReport *rep) {
    for (uint32_t h = 0; h < SY_NUM_HUBS; ++h) {
        if (!isfinite(rep->hubs[h].throughput_ratio) ||
            !isfinite(rep->hubs[h].bottleneck_pressure)) {
            return false;
        }
        if (rep->hubs[h].throughput_ratio < 0.0 || rep->hubs[h].throughput_ratio > 1.0 + 1e-9) {
            return false;
        }
    }
    if (!isfinite(rep->total_hub_throughput) ||
        !isfinite(rep->med_sanitation_load) ||
        !isfinite(rep->nature_feeder_share) ||
        !isfinite(rep->culture_feeder_share)) {
        return false;
    }
    return (rep->nature_feeder_share + rep->culture_feeder_share <= 1.0 + 1e-9);
}
