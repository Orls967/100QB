#include "ecosystems.h"

#include <math.h>
#include <stdio.h>

void cl_build_profiles(const cl_registry_t *reg, cl_eco_profile_t out[CL_NUM_ECOSYSTEMS]) {
    static const char *kGoals[5] = {
        "minimize_septic_overflow_and_backlog",
        "optimize_desludging_fleet_and_transfer",
        "prevent_drainage_flood_and_blockage",
        "protect_clean_water_kiosk_dispensing",
        "strengthen_monitoring_and_crew_dispatch"
    };
    static const char *kMetrics[5] = {
        "treated_waste_unit",
        "overflow_waste_unit",
        "dispensed_water_unit",
        "contaminated_lost_water_unit",
        "desludge_wait_tick"
    };

    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        int cat = (int)meta->category;
        cl_eco_profile_t *p = &out[e];
        p->id = e;
        snprintf(p->name, sizeof(p->name), "%s", meta->name);
        p->cluster_id = meta->cluster_id;
        snprintf(p->goal, sizeof(p->goal), "%s", kGoals[cat]);
        snprintf(p->primary_metric, sizeof(p->primary_metric), "%s", kMetrics[(e + cat) % 5]);
        p->benchmark_target = 15.0 + 1.25 * (double)e + 0.60 * (double)meta->cluster_id;
        p->waste_gen_rate = 3.4 + 0.19 * (double)(e % 9) + 0.24 * (double)(meta->cluster_id % 4);
        p->water_demand_rate = 4.0 + 0.22 * (double)(e % 7) + 0.26 * (double)cat;
        p->blockage_alpha = 1.45 + 0.08 * (double)(e % 6);
        p->blockage_beta = 5.30 + 0.25 * (double)((e + 2) % 7);
        p->pump_weibull_k = 1.35 + 0.05 * (double)(e % 5);
        p->pump_weibull_scale = 130.0 + 7.0 * (double)(e % 10);
    }
}

void cl_evaluate_benchmarks(const cl_registry_t *reg, cl_eco_benchmark_t out[CL_NUM_ECOSYSTEMS]) {
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        const cl_eco_profile_t *p = &profs[e];
        const cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        double sep_idx = (double)meta->base_septic_cap * 0.55 + (double)meta->base_crew_slots * 0.45;
        double blk_prob = p->blockage_alpha / (p->blockage_alpha + p->blockage_beta);
        double exp_treat = p->waste_gen_rate * (1.0 - blk_prob * 0.5) * (sep_idx / (sep_idx + 10.0));
        double score = exp_treat * 10.5 + p->benchmark_target * 0.42 + (double)meta->base_water_stock * 0.15;
        out[e].eco_id = e;
        snprintf(out[e].name, sizeof(out[e].name), "%s", meta->name);
        out[e].control_score = round(score * 10000.0) / 10000.0;
        out[e].septic_index = sep_idx;
        out[e].expected_treated = exp_treat;
    }
}

int cl_verify_distinctness(const cl_eco_benchmark_t benches[CL_NUM_ECOSYSTEMS]) {
    long long keys[CL_NUM_ECOSYSTEMS];
    int unique = 0;
    for (int i = 0; i < CL_NUM_ECOSYSTEMS; ++i) {
        long long k = llround(benches[i].control_score * 1000.0);
        int found = 0;
        for (int j = 0; j < unique; ++j) {
            if (keys[j] == k) {
                found = 1;
                break;
            }
        }
        if (!found) {
            keys[unique++] = k;
        }
    }
    return unique;
}

int cl_verify_fixtures(const cl_registry_t *reg) {
    cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS];
    cl_build_profiles(reg, profs);
    int passed = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        if (profs[e].waste_gen_rate > 0.0 && profs[e].water_demand_rate > 0.0 &&
            profs[e].pump_weibull_scale > 0.0 && profs[e].blockage_alpha > 0.0) {
            ++passed;
        }
    }
    return passed;
}

int cl_verify_sanitation_routes(const cl_registry_t *reg) {
    int counts[6] = {0};
    for (int u = 0; u < CL_NUM_ECOSYSTEMS; ++u) {
        for (int v = 0; v < CL_NUM_ECOSYSTEMS; ++v) {
            if (u == v) continue;
            counts[(int)reg->eco_graph[u * CL_NUM_ECOSYSTEMS + v]]++;
        }
    }
    for (int k = 0; k < 6; ++k) {
        if (counts[k] == 0) return 0;
    }
    return 1;
}

double cl_compute_cluster_flood_risk(const cl_registry_t *reg, int cluster_id) {
    if (cluster_id < 0 || cluster_id >= CL_NUM_CLUSTERS) return 0.0;
    double sum_drain = 0.0;
    int cnt = 0;
    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].cluster_id == cluster_id) {
            sum_drain += (double)reg->ecosystems[e].base_drain_cap;
            ++cnt;
        }
    }
    if (cnt == 0 || sum_drain <= 0.0) return 0.0;
    double base_risk = (cluster_id == 2 || cluster_id == 3) ? 0.72 : 0.34;
    return round((base_risk * (80.0 / (sum_drain + 40.0))) * 10000.0) / 10000.0;
}

double cl_compute_alley_access_factor(const cl_eco_profile_t *prof, int season_tick) {
    int st = season_tick % CL_SEASON_LENGTH;
    double wet = (st < 105) ? 0.78 : 1.00;
    if (prof->cluster_id == 0 || prof->cluster_id == 1) {
        return round((wet * 0.85) * 10000.0) / 10000.0;
    }
    return round(wet * 10000.0) / 10000.0;
}
