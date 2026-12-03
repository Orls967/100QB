#include "model.h"
#include "eco_rules.h"
#include <math.h>
#include <string.h>

static const kl_disturbance_t DISTURBANCES[KL_NUM_DIS] = {
    {0, "D0_NominalBaseline",         0.00, 0,   0,   0,  0},
    {1, "D1_LocalBriefOutage",        0.25, 120, 36,  2,  1},
    {2, "D2_CorridorCongestion",      0.35, 150, 140, 4,  2},
    {3, "D3_CorrelatedDemandSpike",   0.48, 200, 90,  6,  3},
    {4, "D4_HubCapacityBottleneck",   0.42, 100, 180, 5,  4},
    {5, "D5_ClusterIsolation",        0.60, 250, 75,  3,  5},
    {6, "D6_IschemiaHeatStress",      0.50, 180, 120, 8,  6},
    {7, "D7_CourierFleetShortage",    0.55, 160, 150, 7,  1},
    {8, "D8_DualCorridorDemand",      0.70, 210, 160, 9,  5},
    {9, "D9_FederationCompoundShock", 0.85, 140, 210, 12, 2}
};

static const kl_policy_spec_t POLICIES[KL_NUM_POL] = {
    {0, "POL_0_Control",               1.00, 1.00, 1.00, 1.00, 0.50, 1.00, 0.00, 1.00},
    {1, "POL_1_HighMatchWeight",       1.85, 0.90, 1.00, 0.95, 0.65, 1.00, 0.00, 1.00},
    {2, "POL_2_IschemiaUrgency",       0.95, 2.10, 0.95, 0.85, 0.48, 1.00, 0.00, 1.02},
    {3, "POL_3_InterClusterBackup",    1.00, 1.05, 1.15, 1.00, 0.50, 0.88, 0.24, 1.04},
    {4, "POL_4_DistanceCapacityRoute", 1.00, 1.00, 1.60, 1.05, 0.50, 1.00, 0.12, 1.05},
    {5, "POL_5_SharedValidationPool",  1.05, 1.05, 1.05, 1.10, 0.50, 1.12, 0.00, 1.04},
    {6, "POL_6_WaitTimeQueuePriority", 1.00, 1.10, 1.00, 1.55, 0.49, 1.02, 0.00, 1.02},
    {7, "POL_7_DisturbanceReserveCap", 1.00, 1.12, 1.05, 1.05, 0.50, 1.00, 0.08, 1.22},
    {8, "POL_8_PackageMatchAndRoute",  1.85, 1.00, 1.60, 1.02, 0.65, 1.00, 0.12, 1.05}
};

static const char *REASON_NAMES[7] = {
    "candidate_selected",
    "wrong_role",
    "incompatible_synthetic_class",
    "route_unavailable",
    "ischemia_expired",
    "low_match_score",
    "capacity_exhausted"
};

int64_t kl_add_i64(int64_t a, int64_t b) {
    if (b > 0 && a > INT64_MAX - b) return INT64_MAX;
    if (b < 0 && a < INT64_MIN - b) return INT64_MIN;
    return a + b;
}

int64_t kl_mul_div_i64(int64_t a, int64_t num, int64_t den) {
    if (den == 0) return 0;
    __int128 tmp = (__int128)a * (__int128)num;
    tmp /= (__int128)den;
    if (tmp > INT64_MAX) return INT64_MAX;
    if (tmp < INT64_MIN) return INT64_MIN;
    return (int64_t)tmp;
}

void kl_ledger_init(kl_ledger_t *l) {
    memset(l, 0, sizeof(*l));
}

int kl_ledger_is_balanced(const kl_ledger_t *l) {
    int64_t rhs = kl_add_i64(l->units_allocated, l->units_rejected);
    rhs = kl_add_i64(rhs, l->units_expired);
    rhs = kl_add_i64(rhs, l->units_pending);
    rhs = kl_add_i64(rhs, l->units_end_stock);
    int64_t tx_rhs = kl_add_i64(l->transferred_in, l->transit_lost);
    return (l->units_available == rhs && l->transferred_out == tx_rhs) ? 1 : 0;
}

void kl_get_disturbance(int dis_idx, kl_disturbance_t *out) {
    int d = (dis_idx < 0 || dis_idx >= KL_NUM_DIS) ? 0 : dis_idx;
    *out = DISTURBANCES[d];
}

void kl_get_policy_spec(int pol_idx, kl_policy_spec_t *out) {
    int p = (pol_idx < 0 || pol_idx >= KL_NUM_POL) ? 0 : pol_idx;
    *out = POLICIES[p];
}

double kl_disturbance_effect(const kl_disturbance_t *d, int step, int cluster_id) {
    if (d->id == 0 || d->duration_steps <= 0) return 0.0;
    if (cluster_id >= d->affected_clusters) return 0.0;
    int end_step = d->start_step + d->duration_steps;
    if (step < d->start_step) return 0.0;
    if (step < end_step) {
        if (d->recovery_mode == 3) {
            double prog = (double)(step - d->start_step) / (double)d->duration_steps;
            return d->amplitude * (0.75 + 0.25 * sin(prog * 3.14159265358979323846));
        }
        return d->amplitude;
    }
    int post = step - end_step;
    if (d->recovery_mode == 1 && post < 12) {
        return d->amplitude * (1.0 - (double)post / 12.0);
    } else if (d->recovery_mode == 2 && post < 30) {
        return d->amplitude * exp(-0.12 * (double)post);
    } else if (d->recovery_mode == 4 && post < 18) {
        return (post < 9) ? d->amplitude * 0.5 : d->amplitude * 0.2;
    } else if (d->recovery_mode == 5 && post < 24) {
        return d->amplitude * exp(-0.08 * (double)post);
    } else if (d->recovery_mode == 6 && post < 20) {
        return d->amplitude * (1.0 - (double)post / 20.0);
    }
    return 0.0;
}

double kl_demand_ar1_step(double base_demand, int step, double prev_dev, double eps,
                          double phi_ar, double dis_amp) {
    double season = 0.22 * sin((2.0 * 3.14159265358979323846 * (double)step) / 90.0);
    double mult = 1.0 + season + phi_ar * prev_dev + 0.12 * eps + 0.40 * dis_amp;
    if (mult < 0.25) mult = 0.25;
    if (mult > 2.80) mult = 2.80;
    return base_demand * mult;
}

const char *kl_reason_name(kl_gate_reason_t r) {
    int idx = (int)r;
    if (idx < 0 || idx >= 7) return "unknown";
    return REASON_NAMES[idx];
}

void kl_eval_pair(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                  int src_id, int rcv_id, int step, double wait_hr,
                  double dis_amp, double cap_avail_ratio, kl_rng_t *rng,
                  kl_pair_eval_t *out) {
    const kl_entity_t *s = &reg->entities[src_id];
    const kl_entity_t *r = &reg->entities[rcv_id];
    kl_policy_spec_t pol;
    kl_get_policy_spec(cfg->pol_idx, &pol);

    out->src_id = src_id;
    out->rcv_id = rcv_id;
    out->step = step;
    out->wait_hr = wait_hr;
    out->dist_su = (double)reg->cluster_dist_su[s->cluster_id][r->cluster_id];
    out->match_score = 0.0;
    out->transit_hr = 0.0;
    out->ischemia_limit_hr = 0.0;
    out->lottery_weight = 0.0;

    if (s->side != KL_BIPARTITE_SOURCE || r->side != KL_BIPARTITE_RECIPIENT) {
        out->reason = KL_REASON_WRONG_ROLE;
        return;
    }

    int class_diff = (s->syn_class > r->syn_class) ? (s->syn_class - r->syn_class) : (r->syn_class - s->syn_class);
    if (class_diff > 1) {
        out->reason = KL_REASON_INCOMPATIBLE_CLASS;
        return;
    }

    uint64_t pseed = kl_derive_seed(cfg->seed, (uint64_t)src_id, (uint64_t)rcv_id, (uint64_t)step);
    kl_rng_t local_rng;
    kl_rng_t *prng = rng ? rng : &local_rng;
    if (!rng) kl_rng_seed(prng, pseed);

    double pair_noise = kl_rng_uniform01(prng);
    if (dis_amp > 0.55 && out->dist_su > 55.0 && pair_noise < (dis_amp - 0.35) && pol.backup_corridor_share < 0.05) {
        out->reason = KL_REASON_ROUTE_UNAVAILABLE;
        return;
    }

    static const double ISC_LIMIT_SCALE[KL_NUM_ISC] = {0.60, 0.72, 0.85, 0.95, 1.05, 1.18, 1.32, 1.50, 1.75};
    double isc_scale = ISC_LIMIT_SCALE[cfg->isc_idx];
    out->transit_hr = kl_eco_sample_transit_hr(s->eco_id, prng, out->dist_su) * (1.0 + 0.35 * dis_amp);
    out->ischemia_limit_hr = kl_eco_sample_ischemia_limit_hr(s->eco_id, prng, isc_scale);

    double elapsed = wait_hr + out->transit_hr;
    if (elapsed > out->ischemia_limit_hr) {
        out->reason = KL_REASON_ISCHEMIA_EXPIRED;
        return;
    }

    out->match_score = kl_eco_sample_match(s->eco_id, prng);
    if (out->match_score < pol.match_threshold) {
        out->reason = KL_REASON_LOW_MATCH;
        return;
    }

    if (cap_avail_ratio <= 0.02) {
        out->reason = KL_REASON_CAPACITY_FULL;
        return;
    }

    double urg_term = 1.0 / (0.5 + (out->ischemia_limit_hr - elapsed));
    double dist_pen = 1.0 / (1.0 + 0.025 * out->dist_su * pol.w_distance);
    double wait_term = 1.0 + 0.08 * wait_hr * pol.w_wait;
    out->lottery_weight = pow(out->match_score, pol.w_match) *
                          (1.0 + pol.w_urgency * urg_term) *
                          dist_pen * wait_term;
    if (out->lottery_weight < 1e-6) out->lottery_weight = 1e-6;
    out->reason = KL_REASON_CANDIDATE_SELECTED;
}

int kl_kleroterion_draw(const kl_pair_eval_t *cands, int n_cands, kl_rng_t *rng) {
    if (!cands || n_cands <= 0) return -1;
    double total_w = 0.0;
    for (int i = 0; i < n_cands; i++) {
        if (cands[i].reason == KL_REASON_CANDIDATE_SELECTED && cands[i].lottery_weight > 0.0) {
            total_w += cands[i].lottery_weight;
        }
    }
    if (total_w <= 0.0) return -1;
    double target = kl_rng_uniform01(rng) * total_w;
    double acc = 0.0;
    int last_valid = -1;
    for (int i = 0; i < n_cands; i++) {
        if (cands[i].reason == KL_REASON_CANDIDATE_SELECTED && cands[i].lottery_weight > 0.0) {
            last_valid = i;
            acc += cands[i].lottery_weight;
            if (acc >= target) return i;
        }
    }
    return last_valid;
}

int kl_verify_model_fixtures_and_negatives(const kl_registry_t *reg) {
    /* Fixture 1: Ledger conservation positive & negative */
    kl_ledger_t led;
    kl_ledger_init(&led);
    led.units_available = 1000;
    led.units_allocated = 620;
    led.units_rejected = 110;
    led.units_expired = 85;
    led.units_pending = 95;
    led.units_end_stock = 90;
    led.transferred_out = 620;
    led.transferred_in = 602;
    led.transit_lost = 18;
    if (!kl_ledger_is_balanced(&led)) return 0;

    led.units_end_stock = 89;
    if (kl_ledger_is_balanced(&led)) return 0; /* Negative control must fail */

    /* Fixture 2: Wrong role gate */
    kl_scenario_cfg_t cfg = {0, 0, 4, 2, 1, 0, 0, 12345ULL};
    kl_pair_eval_t ev;
    int src0 = -1, src1 = -1, rcv0 = -1;
    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        if (reg->entities[i].side == KL_BIPARTITE_SOURCE) {
            if (src0 < 0) src0 = i;
            else if (src1 < 0) src1 = i;
        } else if (rcv0 < 0) {
            rcv0 = i;
        }
        if (src0 >= 0 && src1 >= 0 && rcv0 >= 0) break;
    }
    kl_eval_pair(reg, &cfg, src0, src1, 10, 1.0, 0.0, 1.0, NULL, &ev);
    if (ev.reason != KL_REASON_WRONG_ROLE) return 0;

    /* Fixture 3: Ischemia expiry gate with huge wait_hr */
    kl_eval_pair(reg, &cfg, src0, rcv0, 10, 99.0, 0.0, 1.0, NULL, &ev);
    if (ev.reason != KL_REASON_ISCHEMIA_EXPIRED && ev.reason != KL_REASON_INCOMPATIBLE_CLASS) return 0;

    /* Fixture 4: Safe integer mul_div */
    if (kl_mul_div_i64(1000, 3, 4) != 750) return 0;
    if (kl_mul_div_i64(1000, 3, 0) != 0) return 0;

    /* Fixture 5: Deterministic weighted lottery draw */
    kl_pair_eval_t cands[3];
    memset(cands, 0, sizeof(cands));
    cands[0].reason = KL_REASON_CANDIDATE_SELECTED;
    cands[0].lottery_weight = 1.0;
    cands[1].reason = KL_REASON_ISCHEMIA_EXPIRED;
    cands[1].lottery_weight = 100.0;
    cands[2].reason = KL_REASON_CANDIDATE_SELECTED;
    cands[2].lottery_weight = 3.0;
    kl_rng_t r_lot1, r_lot2;
    kl_rng_seed(&r_lot1, 55555ULL);
    kl_rng_seed(&r_lot2, 55555ULL);
    int pick1 = kl_kleroterion_draw(cands, 3, &r_lot1);
    int pick2 = kl_kleroterion_draw(cands, 3, &r_lot2);
    if (pick1 != pick2 || (pick1 != 0 && pick1 != 2)) return 0;

    return 1;
}
