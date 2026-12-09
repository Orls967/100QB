#include "quotas.h"
#include "scenarios.h"
#include <math.h>

double iriai_compute_quota_priority(uint8_t rule, const IriaiForestState* st, int tick) {
    double sum = 0.0;
    switch (rule) {
        case 0: sum = (double)((tick % 30) + 1) * 1.15; break;
        case 1: {
            double mx = 0.0;
            for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
                if (st->cluster_stock[c] > mx) mx = st->cluster_stock[c];
            }
            sum = mx * 0.05;
            break;
        }
        case 2:
            for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) sum += (double)st->recovery_streak[c] * 1.3;
            break;
        case 3: {
            double s1 = 0.0, s2 = 0.0;
            for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
                double v = st->cluster_stock[c] + 1.0;
                s1 += v; s2 += v * v;
            }
            sum = (s2 > 0.0) ? ((s1 * s1) / (IRIAI_NUM_CLUSTERS * s2) * 20.0) : 0.0;
            break;
        }
        case 4: sum = 19.0 + (double)(tick % 12) * 0.75; break;
        default:
            for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) {
                sum += st->cluster_stock[c] * 0.02 - (double)st->recovery_streak[c] * 0.4;
            }
            break;
    }
    return sum;
}

IriaiQuotaOut iriai_allocate_fuelwood_quotas(const IriaiQuotaIn* in, IriaiQuotaState* q, const IriaiForestState* st) {
    IriaiCapProfile cp = iriai_cap_profile(in->capacity, in->policy, in->placebo_zero);
    int64_t depot_cap = cp.depot_quota_cap;
    int disr_on = iriai_disruption_active(in->disruption, in->tick);
    if (disr_on && in->disruption == 5) depot_cap = (depot_cap * 72) / 100;

    int64_t req = (int64_t)in->poisson_orders;
    if (req < 2) req = 2;

    int64_t h_in = (req * 60) / 100;
    int64_t c_in = req - h_in;
    q->hearth_unmet += h_in;
    q->commercial_unmet += c_in;

    int64_t supply_cap = (int64_t)llround((double)depot_cap / (in->gamma_proc > 0.75 ? in->gamma_proc : 0.75));
    if (supply_cap > in->avail_slots) supply_cap = in->avail_slots;
    if (supply_cap < 1) supply_cap = 1;

    int hearth_pct = 58;
    if (!in->placebo_zero) {
        switch (in->policy) {
            case 2: // POL_2 strict regen closure cuts hearth quota share -> raises hearth_wait_tick
                hearth_pct = 32;
                supply_cap = (supply_cap * 82) / 100;
                break;
            case 5: // POL_5 prebook speeds permit throughput -> cuts permit_wait_tick
                supply_cap = (supply_cap * 126) / 100;
                break;
            case 6: // POL_6 prioritizes small hearths
                hearth_pct = 82;
                break;
            case 7: // POL_7 stove subsidy reduces demand pressure
                supply_cap = (supply_cap * 112) / 100;
                break;
            case 8:
                hearth_pct = 42;
                supply_cap = (supply_cap * 95) / 100;
                break;
            default: break;
        }
    }
    if (in->rule == 4 && hearth_pct < 85) hearth_pct += 12;

    int64_t h_tgt = (supply_cap * hearth_pct) / 100;
    int64_t c_tgt = supply_cap - h_tgt;

    int64_t h_sup = q->hearth_unmet < h_tgt ? q->hearth_unmet : h_tgt;
    int64_t c_sup = q->commercial_unmet < c_tgt ? q->commercial_unmet : c_tgt;
    int64_t rem = supply_cap - (h_sup + c_sup);
    if (rem > 0 && q->commercial_unmet > c_sup) {
        int64_t ex = (q->commercial_unmet - c_sup) < rem ? (q->commercial_unmet - c_sup) : rem;
        c_sup += ex; rem -= ex;
    }
    if (rem > 0 && q->hearth_unmet > h_sup) {
        int64_t ex = (q->hearth_unmet - h_sup) < rem ? (q->hearth_unmet - h_sup) : rem;
        h_sup += ex;
    }

    q->hearth_unmet -= h_sup;
    q->commercial_unmet -= c_sup;
    int64_t supplied = h_sup + c_sup;

    int64_t def_rate = in->is_peak_season ? 7 : 3;
    if (!in->placebo_zero && in->policy == 1) def_rate += 4;
    if (!in->placebo_zero && in->policy == 7) def_rate = def_rate > 2 ? def_rate - 2 : 1;
    int64_t def_h = (q->hearth_unmet * def_rate) / 100;
    int64_t def_c = (q->commercial_unmet * def_rate) / 100;
    q->hearth_unmet -= def_h;
    q->commercial_unmet -= def_c;
    int64_t deferred = def_h + def_c;

    int64_t p_wait = (q->hearth_unmet + q->commercial_unmet) / 10;
    int64_t h_wait = q->hearth_unmet / 6;
    if (!in->placebo_zero && in->policy == 5) p_wait = (p_wait * 70) / 100;
    if (!in->placebo_zero && (in->policy == 2 || in->policy == 1)) h_wait = (h_wait * 135) / 100;

    q->permit_wait_accum += p_wait;
    q->hearth_wait_accum += h_wait;

    double gap = (q->hearth_unmet + q->commercial_unmet > 0)
                     ? (double)q->hearth_unmet / (double)(q->hearth_unmet + q->commercial_unmet)
                     : 0.0;
    if (gap > 1.0) gap = 1.0;

    return (IriaiQuotaOut){
        req, supplied, deferred,
        supplied / 2 < in->avail_slots ? supplied / 2 : in->avail_slots,
        gap, iriai_compute_quota_priority(in->rule, st, in->tick)
    };
}
