#include "model.h"
#include "eco_rules.h"
#include "rng.h"

#include <string.h>

void sy_ledger_add(SyQuotaLedger *dst, const SyQuotaLedger *src) {
    dst->offered_ph += src->offered_ph;
    dst->served_ph += src->served_ph;
    dst->diverted_ph += src->diverted_ph;
    dst->rejected_ph += src->rejected_ph;
    dst->noshow_ph += src->noshow_ph;
    dst->waitlisted_ph += src->waitlisted_ph;
}

bool sy_ledger_is_balanced(const SyQuotaLedger *l) {
    int64_t out_sum = l->served_ph + l->diverted_ph + l->rejected_ph +
                      l->noshow_ph + l->waitlisted_ph;
    return l->offered_ph >= 0 &&
           l->served_ph >= 0 &&
           l->diverted_ph >= 0 &&
           l->rejected_ph >= 0 &&
           l->noshow_ph >= 0 &&
           l->waitlisted_ph >= 0 &&
           l->offered_ph == out_sum;
}

SyTransferOutput sy_evaluate_quota_transfer(const SyTransferInput *in) {
    SyTransferOutput out;
    memset(&out, 0, sizeof(out));

    int64_t offer = (in->offer_ph > 0) ? (int64_t)in->offer_ph : 0;
    out.ledger.offered_ph = offer;
    if (offer == 0) {
        return out;
    }

    int64_t ns_ppm = sy_clamp_i64((int64_t)in->noshow_ppm, 0, 1000000);
    int64_t noshow = (offer * ns_ppm) / 1000000LL;
    if (noshow > offer) noshow = offer;
    int64_t avail = offer - noshow;

    int32_t eff_tol = in->strict_daily_quota ? ((in->tol_density_bp * 85) / 100) : in->tol_density_bp;
    bool density_fail = (in->eff_density_bp > eff_tol);
    bool permit_fail = (in->permit_margin < -35);

    if (density_fail || permit_fail) {
        int64_t div_bp = sy_clamp_i64((int64_t)in->divert_bp, 0, 9000);
        int64_t diverted = (avail * div_bp) / 10000LL;
        int64_t rejected = avail - diverted;

        out.ledger.noshow_ph = noshow;
        out.ledger.diverted_ph = diverted;
        out.ledger.rejected_ph = rejected;
        out.density_rejected = density_fail;
        if (in->eff_density_bp > in->tol_density_bp) {
            out.overcrowding_impact = ((int64_t)(in->eff_density_bp - in->tol_density_bp) * avail) / 10000LL;
        }
        out.conflict_impact = ((int64_t)in->conflict_bp * (permit_fail ? 16 : 9)) / 1000LL;
        out.cost_k = (diverted * (int64_t)in->service_cost_bp) / 10000LL;
        return out;
    }

    int64_t cap = (in->carrying_cap_ph > 0) ? (int64_t)in->carrying_cap_ph : 0;
    int64_t dem = (in->demand_ph > 0) ? (int64_t)in->demand_ph : 0;
    int64_t max_srv = (cap < dem) ? cap : dem;
    int64_t served = (avail < max_srv) ? avail : max_srv;
    int64_t rem = avail - served;

    int64_t wcap = (in->waitlist_cap_ph > 0) ? (int64_t)in->waitlist_cap_ph : 0;
    int64_t waitlisted = (rem < wcap) ? rem : wcap;
    int64_t rem2 = rem - waitlisted;

    int64_t div_bp = sy_clamp_i64((int64_t)in->divert_bp, 0, 9000);
    int64_t diverted = (rem2 * div_bp) / 10000LL;
    int64_t rejected = rem2 - diverted;

    out.ledger.noshow_ph = noshow;
    out.ledger.served_ph = served;
    out.ledger.waitlisted_ph = waitlisted;
    out.ledger.diverted_ph = diverted;
    out.ledger.rejected_ph = rejected;

    out.overcrowding_impact = (served * (int64_t)in->eff_density_bp) / 10000LL;
    out.eco_damage_impact = (served * (int64_t)in->fragility_bp * (int64_t)in->eff_density_bp) / 100000000LL;
    out.conflict_impact = ((int64_t)in->conflict_bp * (served < dem ? 7 : 3)) / 1000LL;
    out.cost_k = ((served + waitlisted) * (int64_t)in->service_cost_bp) / 10000LL;
    out.exp_quality_sum = (served * (int64_t)in->exp_quality_bp) / 10000LL;
    return out;
}

SyEcoMetricResult sy_compute_ecosystem_metric(const SyEcosystemSpec *eco,
                                              const SyQuotaLedger *l,
                                              int64_t density_rej_ph,
                                              int64_t conflict_sum) {
    SyEcoMetricResult res;
    memset(&res, 0, sizeof(res));
    res.eco_id = eco->id;
    res.eco_name = eco->name;
    res.metric_name = eco->metric_name;
    res.benchmark_target_bp = eco->benchmark_target_bp;
    res.balanced = sy_ledger_is_balanced(l);

    if (l->offered_ph <= 0) {
        return res;
    }

    double off = (double)l->offered_ph;
    res.served_ratio = (double)l->served_ph / off;
    res.divert_ratio = (double)l->diverted_ph / off;
    res.density_reject_ratio = (double)density_rej_ph / off;

    SyEcoDomainEval ev = sy_eval_ecosystem_domain_rule(eco, l, density_rej_ph, conflict_sum);
    res.specific_metric_bp = ev.primary_score_bp;
    res.meets_benchmark = (ev.primary_score_bp >= (double)eco->benchmark_target_bp * 0.55);
    return res;
}

bool sy_verify_model_fixtures_and_negatives(void) {
    SyTransferInput f1 = {
        .offer_ph = 1000,
        .demand_ph = 700,
        .eff_density_bp = 3500,
        .tol_density_bp = 6000,
        .noshow_ppm = 100000, /* 10% -> 100 noshow, 900 avail */
        .carrying_cap_ph = 800,
        .waitlist_cap_ph = 150,
        .divert_bp = 2000,    /* 20% of 50 -> 10 diverted, 40 rejected */
        .permit_margin = 10,
        .service_cost_bp = 500,
        .fragility_bp = 5000,
        .conflict_bp = 1000,
        .exp_quality_bp = 8000,
        .strict_daily_quota = false
    };
    SyTransferOutput o1 = sy_evaluate_quota_transfer(&f1);
    if (!sy_ledger_is_balanced(&o1.ledger)) return false;
    if (o1.ledger.noshow_ph != 100 || o1.ledger.served_ph != 700 ||
        o1.ledger.waitlisted_ph != 150 || o1.ledger.diverted_ph != 10 ||
        o1.ledger.rejected_ph != 40) {
        return false;
    }

    /* Negative Control 1: Zero carrying capacity -> served must be 0 */
    SyTransferInput neg_cap = f1;
    neg_cap.carrying_cap_ph = 0;
    SyTransferOutput o_cap = sy_evaluate_quota_transfer(&neg_cap);
    if (!sy_ledger_is_balanced(&o_cap.ledger) || o_cap.ledger.served_ph != 0) {
        return false;
    }

    /* Negative Control 2: Extreme density -> served=0, density_rejected=true */
    SyTransferInput neg_den = f1;
    neg_den.eff_density_bp = 11000;
    SyTransferOutput o_den = sy_evaluate_quota_transfer(&neg_den);
    if (!sy_ledger_is_balanced(&o_den.ledger) || o_den.ledger.served_ph != 0 ||
        !o_den.density_rejected) {
        return false;
    }

    /* Negative Control 3: Zero offer -> all outputs 0 */
    SyTransferInput neg_off = f1;
    neg_off.offer_ph = 0;
    SyTransferOutput o_off = sy_evaluate_quota_transfer(&neg_off);
    if (!sy_ledger_is_balanced(&o_off.ledger) || o_off.ledger.offered_ph != 0 ||
        o_off.ledger.served_ph != 0 || o_off.ledger.noshow_ph != 0) {
        return false;
    }

    return true;
}

bool sy_verify_ecosystem_fixtures_150(const SyRegistry *reg) {
    /* 3 fixtures per ecosystem x 50 ecosystems = 150 fixtures */
    for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
        const SyEcosystemSpec *es = &reg->ecosystems[eco];
        for (int k = 0; k < 3; ++k) {
            SyTransferInput in;
            memset(&in, 0, sizeof(in));
            in.offer_ph = es->base_quota_ph;
            in.demand_ph = es->base_demand_ph;
            in.eff_density_bp = (k == 2) ? (es->tol_density_bp + 2500) : (es->tol_density_bp / 2);
            in.tol_density_bp = es->tol_density_bp;
            in.noshow_ppm = es->noshow_ppm;
            in.carrying_cap_ph = (k == 1) ? 0 : es->carrying_cap_ph;
            in.waitlist_cap_ph = es->waitlist_cap_ph;
            in.divert_bp = es->divert_bp;
            in.permit_margin = 10;
            in.service_cost_bp = 400;
            in.fragility_bp = es->eco_fragility_bp;
            in.conflict_bp = 500;
            in.exp_quality_bp = 7500;
            in.strict_daily_quota = false;

            SyTransferOutput out = sy_evaluate_quota_transfer(&in);
            if (!sy_ledger_is_balanced(&out.ledger)) return false;
            if (k == 1 && out.ledger.served_ph != 0) return false;
            if (k == 2 && !out.density_rejected) return false;
        }
    }
    return true;
}
