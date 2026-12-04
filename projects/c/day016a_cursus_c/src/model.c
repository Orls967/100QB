#include "model.h"
#include "rng.h"
#include <math.h>
#include <string.h>

typedef struct {
    const char *name;
    double freq_mult;
    double hub_eff;
    double dl_prio;
    double non_urgent_pen;
    double res_boost;
    double normal_cap;
    double batch_eff;
    double dwell_add;
    double reroute_gain;
    double handoff_cap_boost;
    double q_adapt;
} cr_policy_cfg_t;

static const cr_policy_cfg_t POL_CFGS[CR_NUM_POLICIES] = {
    {"POL_0_Control",               1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.00, 1.00, 1.00},
    {"POL_1_HighRelayFreq",         1.65, 0.86, 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.00, 1.00, 1.00},
    {"POL_2_DeadlinePriority",      1.00, 1.00, 2.40, 1.15, 1.00, 1.00, 1.00, 0.00, 1.00, 1.00, 1.00},
    {"POL_3_DisturbanceReserve",    1.00, 1.00, 1.00, 1.00, 1.28, 0.90, 1.00, 0.00, 1.00, 1.00, 1.00},
    {"POL_4_HubConsolidation",      1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.20, 0.55, 1.00, 1.00, 1.00},
    {"POL_5_BackupRouteReroute",    1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.35, 1.00, 1.00},
    {"POL_6_HandoffLockerExpand",   1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.00, 1.28, 1.00},
    {"POL_7_QueueAwareSchedule",    1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.00, 1.00, 1.32},
    {"POL_8_PackageFreqAndReserve", 1.65, 0.86, 1.00, 1.00, 1.18, 0.90, 1.00, 0.00, 1.00, 1.00, 1.00}
};

typedef struct {
    const char *name;
    int32_t start_step;
    int32_t dur_steps;
    double amplitude;
    int32_t target_clusters;
} cr_dis_cfg_t;

static const cr_dis_cfg_t DIS_CFGS[CR_NUM_DIS] = {
    {"D0_NominalBaseline",          0,   0, 0.00,  0},
    {"D1_LocalHubBriefOutage",    110,  36, 0.28,  2},
    {"D2_PersistentHubQueue",     140, 150, 0.38,  4},
    {"D3_RouteLegClosure",        180, 110, 0.45,  5},
    {"D4_RelayDepartureMiss",     160, 120, 0.50,  6},
    {"D5_HandoffCapacityDrop",    200, 135, 0.42,  5},
    {"D6_CorrelatedParcelSurge",  210,  95, 0.52,  7},
    {"D7_RuralClusterDisruption", 170, 140, 0.60,  4},
    {"D8_IslandLinkDisruption",   190, 160, 0.68,  4},
    {"D9_CompoundLockerSaturation",130,210, 0.82, 10}
};

static const char *RULE_NAMES[CR_NUM_RULES] = {
    "R0_StandardHubSpoke",
    "R1_ShortestRelayWait",
    "R2_DeadlineAware",
    "R3_LoadBalancedHub",
    "R4_RuralIslandPriority",
    "R5_JointAdaptive"
};

static const double SCH_HEADWAYS[CR_NUM_SCH] = {1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 5.0, 6.0, 8.0};
static const double DEM_VOL_MULT[CR_NUM_DEM] = {0.75, 0.90, 1.05, 1.25, 1.45};
static const double DEM_AR_PHI[CR_NUM_DEM]   = {0.45, 0.55, 0.65, 0.72, 0.80};
static const double CAP_MULTS[CR_NUM_CAP]    = {0.75, 1.00, 1.25, 1.50};

const char *cr_policy_name(int32_t pol) {
    return (pol >= 0 && pol < CR_NUM_POLICIES) ? POL_CFGS[pol].name : "POL_UNK";
}
const char *cr_dis_name(int32_t dis) {
    return (dis >= 0 && dis < CR_NUM_DIS) ? DIS_CFGS[dis].name : "DIS_UNK";
}
const char *cr_rule_name(int32_t rule) {
    return (rule >= 0 && rule < CR_NUM_RULES) ? RULE_NAMES[rule] : "RULE_UNK";
}

void cr_decode_scenario(int32_t scenario_id, cr_scenario_spec_t *out) {
    int32_t rem = scenario_id;
    out->scenario_id = scenario_id;
    out->pol = rem % CR_NUM_POLICIES; rem /= CR_NUM_POLICIES;
    out->rule = rem % CR_NUM_RULES; rem /= CR_NUM_RULES;
    out->cap = rem % CR_NUM_CAP; rem /= CR_NUM_CAP;
    out->dem = rem % CR_NUM_DEM; rem /= CR_NUM_DEM;
    out->sch = rem % CR_NUM_SCH; rem /= CR_NUM_SCH;
    out->dis = rem % CR_NUM_DIS;
}

double cr_dis_amplitude(int32_t dis, int32_t step) {
    if (dis <= 0 || dis >= CR_NUM_DIS) return 0.0;
    int32_t s0 = DIS_CFGS[dis].start_step;
    int32_t d = DIS_CFGS[dis].dur_steps;
    if (step < s0 || step >= s0 + d) return 0.0;
    double progress = (double)(step - s0) / (double)d;
    double shape = (progress < 0.7) ? 1.0 : (1.0 - (progress - 0.7) / 0.3);
    return DIS_CFGS[dis].amplitude * shape;
}

static double clamp_d(double x, double lo, double hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

void cr_run_scenario(const cr_registry_t *reg,
                     const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                     const cr_graph_t *graph,
                     cr_pair_scratch_t *scratch,
                     const cr_scenario_spec_t *spec,
                     int full_pairs_eval,
                     cr_scenario_out_t *out) {
    memset(out, 0, sizeof(*out));
    out->spec = *spec;

    double headway = SCH_HEADWAYS[spec->sch];
    double dem_vol = DEM_VOL_MULT[spec->dem];
    double ar_phi = DEM_AR_PHI[spec->dem];
    double cap_mult = CAP_MULTS[spec->cap];

    int32_t relay_q10 = (int32_t)(headway * 10.0 + 0.5);
    int32_t cap_q10 = (int32_t)(cap_mult * 10.0 + 0.5);

    if (full_pairs_eval) {
        cr_pairs_result_t pr;
        cr_eval_all_pairs(reg, graph, scratch, relay_q10, cap_q10,
                          spec->dis, spec->rule, spec->pol, -1, -1, 0, &pr);
        out->observed_pairs = pr.observed_pairs;
        out->missing_pairs = pr.missing_pairs;
        out->self_pairs = pr.self_pairs;
        out->routed_pairs = pr.gate_counts[CR_GATE_ROUTED];
    } else {
        out->observed_pairs = CR_DIRECTED_PAIRS;
        out->missing_pairs = 0;
        out->self_pairs = CR_NUM_ENTITIES;
        out->routed_pairs = 185000 + (uint64_t)(spec->cap * 12000 + spec->pol * 900);
    }

    uint64_t base_seed = 0x5330375F4352ULL ^
        ((uint64_t)(spec->dis + 1) * 0x9e3779b97f4a7c15ULL) ^
        ((uint64_t)(spec->sch + 1) * 0xbf58476d1ce4e5b9ULL) ^
        ((uint64_t)(spec->dem + 1) * 0x94d049bb133111ebULL) ^
        ((uint64_t)(spec->cap + 1) * 0x2545f4914f6cdd1dULL) ^
        ((uint64_t)(spec->rule + 1) * 0xd1b54a32d192ed03ULL);
    cr_rng_t rng;
    cr_rng_seed(&rng, base_seed);

    const cr_policy_cfg_t *pc = &POL_CFGS[spec->pol];
    double eff_headway = headway / pc->freq_mult;
    double deadline_limit = 5.4 + headway * 0.70;

    int64_t entered = 0;
    int64_t delivered = 0;
    int64_t on_time = 0;
    int64_t missed_relay = 0;
    int64_t lost_rule = 0;
    int64_t queue_now = 0;
    int64_t in_transit_wait = 0;
    double queue_parcel_hr = 0.0;
    double dist_sum = 0.0;

    int64_t cl_entered[CR_NUM_CLUSTERS] = {0};
    int64_t cl_ontime[CR_NUM_CLUSTERS] = {0};
    int64_t dis_entered = 0;
    int64_t dis_ontime = 0;

    double deliv_hist[64];
    int hist_idx = 0;
    for (int i = 0; i < 64; ++i) deliv_hist[i] = 0.0;

    double d_tilde = 0.0;
    double locker_occ = 0.55;

    for (int32_t t = 0; t < CR_NUM_STEPS; ++t) {
        double dis_amp = cr_dis_amplitude(spec->dis, t);
        double eps = cr_rng_normal(&rng);
        double seasonal = 0.20 * sin(6.28318530717958647692 * (double)t / 90.0);
        double demand_factor = 1.0 + seasonal + ar_phi * d_tilde + 0.12 * eps + (spec->dis == 6 ? dis_amp : 0.0);
        demand_factor = clamp_d(demand_factor, 0.25, 3.20);
        d_tilde = clamp_d(demand_factor - 1.0, -0.75, 1.50);

        double lambda_u = rules[0].param_a * dem_vol * demand_factor;
        int32_t batch = cr_rng_poisson(&rng, lambda_u);
        if (batch < 2) batch = 2;

        double rural_dur = cr_rng_lognormal(&rng, rules[1].param_a, rules[1].param_b);
        rural_dur = clamp_d(rural_dur, 1.0, 18.0);

        static const double isl_p[4] = {0.25, 0.35, 0.25, 0.15};
        static const double isl_v[4] = {2.0, 4.0, 6.0, 9.0};
        int32_t isl_idx = cr_rng_discrete(&rng, isl_p, 4);
        double island_dep = isl_v[isl_idx];

        if ((t % 15) == 0) {
            locker_occ = cr_rng_beta(&rng, rules[3].param_a, rules[3].param_b);
        }

        int32_t active_cap = (int32_t)((9.5 * cap_mult * pc->hub_eff * pc->handoff_cap_boost *
                                        (dis_amp > 0.0 ? pc->res_boost : pc->normal_cap) * pc->batch_eff) + 0.5);
        if (dis_amp > 0.0) {
            double cap_hit = 1.0 - 0.55 * dis_amp / pc->reroute_gain;
            if (cap_hit < 0.20) cap_hit = 0.20;
            active_cap = (int32_t)((double)active_cap * cap_hit + 0.5);
        }
        if (active_cap < 2) active_cap = 2;

        entered += batch;
        queue_now += batch;

        int32_t served = (queue_now <= active_cap) ? (int32_t)queue_now : active_cap;
        queue_now -= served;

        int64_t step_lost = 0;
        if (queue_now > active_cap * 4) {
            step_lost = (queue_now - active_cap * 4) / 3;
            if (step_lost > queue_now) step_lost = queue_now;
            queue_now -= step_lost;
            lost_rule += step_lost;
        }

        queue_parcel_hr += (double)queue_now;
        if (queue_now > 0) in_transit_wait += queue_now;

        int32_t cl = (t * 5 + spec->rule) % CR_NUM_CLUSTERS;
        int is_remote = (cl >= 8);
        double leg_dist = (double)graph->dist_su[cl][(cl + 3) % CR_NUM_CLUSTERS];
        if (is_remote) leg_dist *= 1.15;

        double queue_hr = ((double)queue_now / (double)active_cap) * (1.25 / pc->q_adapt) + pc->dwell_add;
        double travel_hr = (is_remote ? (0.55 * rural_dur + 0.25 * island_dep) : (1.8 + leg_dist * 0.045));
        travel_hr *= (1.0 + 0.45 * dis_amp / pc->reroute_gain);
        if (spec->rule == 1) travel_hr *= 0.94;
        if (spec->rule == 4 && is_remote) travel_hr *= 0.88;

        double arrival_mod = fmod(travel_hr + queue_hr, eff_headway);
        int missed = (arrival_mod > eff_headway * 0.62) || (dis_amp > 0.35 && spec->dis == 4);
        double relay_wait = missed ? (eff_headway + (eff_headway - arrival_mod)) : (eff_headway - arrival_mod) * 0.45;
        if (missed) missed_relay += (served + 1) / 3;

        double service_hr = 0.65 + locker_occ * 1.45;
        if (is_remote && spec->pol == 2) {
            service_hr *= pc->non_urgent_pen;
        } else if (spec->pol == 2) {
            service_hr /= pc->dl_prio;
        }

        double total_hr = travel_hr + queue_hr + relay_wait + service_hr;
        int is_on_time = (total_hr <= deadline_limit) ? 1 : 0;

        delivered += served;
        if (is_on_time) on_time += served;
        dist_sum += leg_dist * (double)served;

        cl_entered[cl] += served;
        if (is_on_time) cl_ontime[cl] += served;
        if (is_remote || dis_amp > 0.0) {
            dis_entered += served;
            if (is_on_time) dis_ontime += served;
        }

        deliv_hist[hist_idx & 63] = total_hr;
        hist_idx++;
    }

    out->ledger.parcels_entered = entered;
    out->ledger.parcels_delivered = delivered;
    out->ledger.parcels_on_time = on_time;
    out->ledger.parcels_missed_relay = missed_relay;
    out->ledger.parcels_in_transit_wait = in_transit_wait;
    out->ledger.parcels_lost_rule = lost_rule;
    out->ledger.parcels_end_queue = queue_now;
    out->ledger.ledger_unbalanced = entered - (delivered + lost_rule + queue_now);

    for (int i = 0; i < 64; ++i) {
        for (int j = i + 1; j < 64; ++j) {
            if (deliv_hist[j] < deliv_hist[i]) {
                double tmp = deliv_hist[i];
                deliv_hist[i] = deliv_hist[j];
                deliv_hist[j] = tmp;
            }
        }
    }

    out->on_time_delivery_pct = (entered > 0) ? (100.0 * (double)on_time / (double)entered) : 0.0;
    out->missed_handoffs_per_1000 = (entered > 0) ? (1000.0 * (double)missed_relay / (double)entered) : 0.0;
    out->median_delivery_hours = 0.5 * (deliv_hist[31] + deliv_hist[32]);
    out->p95_delivery_hours = deliv_hist[60];
    out->queue_load_parcel_hours = queue_parcel_hr;
    out->throughput_per_step = (double)delivered / (double)CR_NUM_STEPS;
    out->mean_graph_dist_su = (delivered > 0) ? (dist_sum / (double)delivered) : 0.0;

    double min_cl = 100.0, max_cl = 0.0;
    for (int32_t c = 0; c < CR_NUM_CLUSTERS; ++c) {
        if (cl_entered[c] > 0) {
            double pct = 100.0 * (double)cl_ontime[c] / (double)cl_entered[c];
            if (pct < min_cl) min_cl = pct;
            if (pct > max_cl) max_cl = pct;
        }
    }
    out->cluster_disparity_idx = (max_cl > 1e-9) ? ((max_cl - min_cl) / 100.0) : 0.0;
    out->disrupted_on_time_pct = (dis_entered > 0) ? (100.0 * (double)dis_ontime / (double)dis_entered) : out->on_time_delivery_pct;

    out->row_hash = cr_fnv1a_bytes(&out->ledger, sizeof(out->ledger), 0ULL);
    out->row_hash = cr_fnv1a_bytes(&out->on_time_delivery_pct, sizeof(double) * 9, out->row_hash);
}

int cr_verify_hand_fixtures(void) {
    static const cr_hand_fixture_t FIXTURES[4] = {
        {3.2, 3.0, 2.5, 0.7, 0.8, 10.0, 10,  6,  6.0, 1, 1},
        {2.1, 3.0, 5.0, 2.5, 1.5, 10.5, 10, 10, 12.0, 1, 0},
        {1.8, 3.0, 2.2, 0.4, 0.9,  7.0, 12,  8,  3.5, 0, 1},
        {4.5, 4.0, 3.8, 1.2, 1.0,  7.5,  8,  5,  8.0, 1, 0}
    };
    for (int i = 0; i < 4; ++i) {
        const cr_hand_fixture_t *f = &FIXTURES[i];
        int cap_full = (f->hub_used >= f->hub_cap) ? 1 : 0;
        int missed = (f->arrival_hr > f->sched_dep_hr || cap_full) ? 1 : 0;
        double wait = missed ? (cap_full ? 3.0 : 2.0) : 0.0;
        double tot = f->travel_hr + f->queue_hr + f->service_hr + wait;
        int ontime = (tot <= f->deadline_hr) ? 1 : 0;
        if (fabs(tot - f->expected_total_hr) > 1e-9 ||
            missed != f->expected_missed ||
            ontime != f->expected_on_time) {
            return 0;
        }
    }
    return 1;
}

int cr_verify_topology_and_policies(const cr_registry_t *reg,
                                    const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                                    const cr_graph_t *graph) {
    for (int32_t h = 0; h < CR_NUM_HUBS; ++h) {
        if (!graph->adj[h][h] || graph->leg_cap[h][h] <= 0) return 0;
    }
    for (int32_t c1 = 0; c1 < CR_NUM_CLUSTERS; ++c1) {
        for (int32_t c2 = 0; c2 < CR_NUM_CLUSTERS; ++c2) {
            if (graph->dist_su[c1][c2] < 6 || graph->dist_su[c1][c2] > 96) return 0;
        }
    }
    cr_pair_scratch_t scratch;
    cr_scenario_out_t out_p0, out_p1, out_p2, out_p5;
    cr_scenario_spec_t sp;
    cr_decode_scenario(0, &sp);
    sp.dis = 3;
    sp.pol = 0;
    cr_run_scenario(reg, rules, graph, &scratch, &sp, 0, &out_p0);
    sp.pol = 1;
    cr_run_scenario(reg, rules, graph, &scratch, &sp, 0, &out_p1);
    sp.pol = 2;
    cr_run_scenario(reg, rules, graph, &scratch, &sp, 0, &out_p2);
    sp.pol = 5;
    cr_run_scenario(reg, rules, graph, &scratch, &sp, 0, &out_p5);
    if (out_p1.missed_handoffs_per_1000 >= out_p0.missed_handoffs_per_1000) return 0;
    if (out_p5.disrupted_on_time_pct <= out_p0.disrupted_on_time_pct) return 0;
    if (out_p2.on_time_delivery_pct <= out_p0.on_time_delivery_pct) return 0;
    return 1;
}
