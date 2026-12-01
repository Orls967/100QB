#include "model.h"
#include "eco_rules.h"
#include "rng.h"

#include <string.h>

void dj_ledger_add(DjWaterLedger *dst, const DjWaterLedger *src) {
    dst->offered_kl += src->offered_kl;
    dst->utilized_kl += src->utilized_kl;
    dst->recycled_kl += src->recycled_kl;
    dst->rejected_kl += src->rejected_kl;
    dst->lost_kl += src->lost_kl;
    dst->stored_kl += src->stored_kl;
}

bool dj_ledger_is_balanced(const DjWaterLedger *l) {
    int64_t out_sum = l->utilized_kl + l->recycled_kl + l->rejected_kl +
                      l->lost_kl + l->stored_kl;
    return l->offered_kl >= 0 &&
           l->utilized_kl >= 0 &&
           l->recycled_kl >= 0 &&
           l->rejected_kl >= 0 &&
           l->lost_kl >= 0 &&
           l->stored_kl >= 0 &&
           l->offered_kl == out_sum;
}

DjTransferOutput dj_evaluate_water_transfer(const DjTransferInput *in) {
    DjTransferOutput out;
    memset(&out, 0, sizeof(out));

    int64_t offer = (in->offer_kl > 0) ? (int64_t)in->offer_kl : 0;
    out.ledger.offered_kl = offer;
    if (offer == 0) {
        return out;
    }

    int64_t loss_ppm = dj_clamp_i64((int64_t)in->loss_ppm, 0, 1000000);
    int64_t lost = (offer * loss_ppm) / 1000000LL;
    if (lost > offer) lost = offer;
    int64_t avail = offer - lost;

    bool sal_fail = (in->eff_sal_ppm > in->tol_sal_ppm);
    bool turb_fail = (in->eff_turb_ntu > in->tol_turb_ntu);
    bool rights_fail = (in->rights_margin < -40);

    /* Strict salinity quota rejects marginal salinity earlier */
    if (in->strict_sal_quota && (in->eff_sal_ppm * 10 > in->tol_sal_ppm * 8)) {
        sal_fail = true;
    }

    if (sal_fail || turb_fail || rights_fail) {
        int64_t reuse_bp = dj_clamp_i64((int64_t)in->reuse_bp, 0, 9000);
        int64_t recycled = (avail * reuse_bp) / 10000LL;
        int64_t rejected = avail - recycled;

        out.ledger.lost_kl = lost;
        out.ledger.recycled_kl = recycled;
        out.ledger.rejected_kl = rejected;
        out.quality_rejected = (sal_fail || turb_fail);
        out.crop_fail_impact = (in->demand_kl > 0) ? (int64_t)in->demand_kl : 0;
        out.conflict_impact = ((int64_t)in->conflict_bp * (rights_fail ? 18 : 10)) / 1000LL;
        out.cost_k = (avail * (int64_t)in->tariff_cost_bp) / 10000LL;
        return out;
    }

    int64_t cap = (in->canal_cap_kl > 0) ? (int64_t)in->canal_cap_kl : 0;
    int64_t dem = (in->demand_kl > 0) ? (int64_t)in->demand_kl : 0;
    int64_t max_use = (cap < dem) ? cap : dem;
    int64_t utilized = (avail < max_use) ? avail : max_use;
    int64_t rem = avail - utilized;

    int64_t store_cap = (in->store_cap_kl > 0) ? (int64_t)in->store_cap_kl : 0;
    int64_t stored = (rem < store_cap) ? rem : store_cap;
    int64_t rem2 = rem - stored;

    int64_t reuse_bp = dj_clamp_i64((int64_t)in->reuse_bp, 0, 9000);
    int64_t recycled = (rem2 * reuse_bp) / 10000LL;
    int64_t rejected = rem2 - recycled;

    out.ledger.lost_kl = lost;
    out.ledger.utilized_kl = utilized;
    out.ledger.stored_kl = stored;
    out.ledger.recycled_kl = recycled;
    out.ledger.rejected_kl = rejected;

    out.quality_ok_kl = (in->eff_sal_ppm <= in->tol_sal_ppm &&
                         in->eff_turb_ntu <= in->tol_turb_ntu) ? utilized : 0;
    out.salt_impact = (utilized * (int64_t)in->eff_sal_ppm) / 1000LL;
    out.crop_fail_impact = (dem > utilized) ? (dem - utilized) : 0;
    out.conflict_impact = ((int64_t)in->conflict_bp * (utilized < dem ? 8 : 3)) / 1000LL;
    out.cost_k = ((utilized + stored) * (int64_t)in->tariff_cost_bp) / 10000LL;
    return out;
}

DjEcoMetricResult dj_compute_ecosystem_metric(const DjEcosystemSpec *eco,
                                              const DjWaterLedger *l,
                                              int64_t quality_rej_kl,
                                              int64_t conflict_sum) {
    DjEcoMetricResult res;
    memset(&res, 0, sizeof(res));
    res.eco_id = eco->id;
    res.eco_name = eco->name;
    res.metric_name = eco->metric_name;
    res.benchmark_target_bp = eco->benchmark_target_bp;
    res.balanced = dj_ledger_is_balanced(l);

    if (l->offered_kl <= 0) {
        return res;
    }

    double off = (double)l->offered_kl;
    double util = (double)l->utilized_kl / off;
    double qrej = (double)quality_rej_kl / off;

    res.utilization_ratio = util;
    res.quality_reject_ratio = qrej;

    DjEcoDomainEval ev = dj_eval_ecosystem_domain_rule(eco, l, quality_rej_kl, conflict_sum);
    res.specific_metric_bp = ev.primary_score_bp;
    res.meets_benchmark = (ev.primary_score_bp >= (double)eco->benchmark_target_bp * 0.55);
    return res;
}

bool dj_verify_model_fixtures_and_negatives(void) {
    /* Fixture 1: Nominal transfer, exact hand calculation */
    DjTransferInput f1 = {
        .offer_kl = 1000,
        .demand_kl = 700,
        .eff_sal_ppm = 300,
        .tol_sal_ppm = 800,
        .eff_turb_ntu = 40,
        .tol_turb_ntu = 100,
        .loss_ppm = 100000, /* 10% -> 100 lost, 900 avail */
        .canal_cap_kl = 800,
        .store_cap_kl = 150,
        .reuse_bp = 2000,   /* 20% of remaining 50 -> 10 recycled, 40 rejected */
        .rights_margin = 10,
        .tariff_cost_bp = 500,
        .conflict_bp = 1000,
        .strict_sal_quota = false
    };
    DjTransferOutput o1 = dj_evaluate_water_transfer(&f1);
    if (!dj_ledger_is_balanced(&o1.ledger)) return false;
    if (o1.ledger.lost_kl != 100 || o1.ledger.utilized_kl != 700 ||
        o1.ledger.stored_kl != 150 || o1.ledger.recycled_kl != 10 ||
        o1.ledger.rejected_kl != 40) {
        return false;
    }

    /* Negative Control 1: Zero capacity -> utilized must be 0 */
    DjTransferInput neg_cap = f1;
    neg_cap.canal_cap_kl = 0;
    DjTransferOutput o_cap = dj_evaluate_water_transfer(&neg_cap);
    if (!dj_ledger_is_balanced(&o_cap.ledger) || o_cap.ledger.utilized_kl != 0) {
        return false;
    }

    /* Negative Control 2: Excessive salinity -> utilized=0, quality_rejected=true */
    DjTransferInput neg_sal = f1;
    neg_sal.eff_sal_ppm = 2000;
    DjTransferOutput o_sal = dj_evaluate_water_transfer(&neg_sal);
    if (!dj_ledger_is_balanced(&o_sal.ledger) || o_sal.ledger.utilized_kl != 0 ||
        !o_sal.quality_rejected) {
        return false;
    }

    /* Negative Control 3: Zero offer -> all outputs 0 */
    DjTransferInput neg_off = f1;
    neg_off.offer_kl = 0;
    DjTransferOutput o_off = dj_evaluate_water_transfer(&neg_off);
    if (!dj_ledger_is_balanced(&o_off.ledger) || o_off.ledger.offered_kl != 0 ||
        o_off.ledger.utilized_kl != 0 || o_off.ledger.lost_kl != 0) {
        return false;
    }

    return true;
}

bool dj_verify_ecosystem_fixtures_120(const DjRegistry *reg) {
    /* 3 fixtures per ecosystem x 40 ecosystems = 120 fixtures */
    for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
        const DjEcosystemSpec *es = &reg->ecosystems[eco];
        for (int k = 0; k < 3; ++k) {
            DjTransferInput in;
            memset(&in, 0, sizeof(in));
            in.offer_kl = es->base_supply_kl;
            in.demand_kl = es->base_demand_kl;
            in.eff_sal_ppm = (k == 2) ? (es->tol_sal_ppm + 500) : (es->tol_sal_ppm / 2);
            in.tol_sal_ppm = es->tol_sal_ppm;
            in.eff_turb_ntu = es->tol_turb_ntu / 2;
            in.tol_turb_ntu = es->tol_turb_ntu;
            in.loss_ppm = es->base_loss_ppm;
            in.canal_cap_kl = (k == 1) ? 0 : es->base_cap_kl;
            in.store_cap_kl = es->store_cap_kl;
            in.reuse_bp = es->reuse_bp;
            in.rights_margin = 10;
            in.tariff_cost_bp = 400;
            in.conflict_bp = 500;
            in.strict_sal_quota = false;

            DjTransferOutput out = dj_evaluate_water_transfer(&in);
            if (!dj_ledger_is_balanced(&out.ledger)) return false;
            if (k == 1 && out.ledger.utilized_kl != 0) return false;
            if (k == 2 && !out.quality_rejected) return false;
        }
    }
    return true;
}
