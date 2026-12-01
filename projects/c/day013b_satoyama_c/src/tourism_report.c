#include "tourism_report.h"

#include <math.h>
#include <string.h>

static void compute_inequality_indices(const SyAnalyticsSummary *ana,
                                       double *atkinson_out,
                                       double *theil_out) {
    double vals[SY_NUM_ECOSYSTEMS];
    double sum = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        double v = ana->eco_metrics[e].served_ratio;
        if (v < 1e-9) v = 1e-9;
        vals[e] = v;
        sum += v;
    }
    double mean = sum / (double)SY_NUM_ECOSYSTEMS;
    if (mean <= 1e-12) {
        *atkinson_out = 0.0;
        *theil_out = 0.0;
        return;
    }

    double sqrt_sum = 0.0;
    double theil_sum = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        sqrt_sum += sqrt(vals[e]);
        double ratio = vals[e] / mean;
        theil_sum += ratio * log(ratio);
    }
    double avg_sqrt = sqrt_sum / (double)SY_NUM_ECOSYSTEMS;
    double atk = 1.0 - (avg_sqrt * avg_sqrt) / mean;
    if (atk < 0.0) atk = 0.0;
    if (atk > 1.0) atk = 1.0;

    double theil = theil_sum / (double)SY_NUM_ECOSYSTEMS;
    if (theil < 0.0) theil = 0.0;

    *atkinson_out = atk;
    *theil_out = theil;
}

void sy_build_tourism_report(const SyRegistry *reg,
                             const SyScenarioRow *rows,
                             uint32_t n_rows,
                             const SyAnalyticsSummary *ana,
                             const SyDeepAnalytics *deep,
                             SyTourismReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        if (r->pol_id < SY_NUM_POLICIES && r->dis_id < SY_NUM_DISRUPTIONS) {
            SyCrossCell *c = &out->pol_x_dis[r->pol_id][r->dis_id];
            c->mean_resilience += r->satoyama_resilience;
            c->mean_overcrowd += r->overcrowding_idx;
            c->mean_conflict += r->resident_conflict_idx;
            c->count++;
        }
        if (r->pol_id < SY_NUM_POLICIES && r->qual_id < SY_NUM_QUALITIES) {
            SyCrossCell *c = &out->pol_x_qual[r->pol_id][r->qual_id];
            c->mean_resilience += r->satoyama_resilience;
            c->mean_overcrowd += r->overcrowding_idx;
            c->mean_conflict += r->resident_conflict_idx;
            c->count++;
        }
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
            SyCrossCell *c = &out->pol_x_dis[p][d];
            if (c->count > 0U) {
                double dn = (double)c->count;
                c->mean_resilience /= dn;
                c->mean_overcrowd /= dn;
                c->mean_conflict /= dn;
            }
        }
        for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
            SyCrossCell *c = &out->pol_x_qual[p][q];
            if (c->count > 0U) {
                double dn = (double)c->count;
                c->mean_resilience /= dn;
                c->mean_overcrowd /= dn;
                c->mean_conflict /= dn;
            }
        }
    }

    for (uint16_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        out->families[f].family_id = f;
        for (uint16_t t = 0; t < SY_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * SY_ROLES_PER_FAMILY + t);
            out->families[f].role_count++;
            out->families[f].mean_auth_ph += (double)reg->roles[rid].auth_ph;
            out->families[f].mean_strict_bp += (double)reg->roles[rid].quality_strict_bp;
        }
        out->families[f].mean_auth_ph /= (double)SY_ROLES_PER_FAMILY;
        out->families[f].mean_strict_bp /= (double)SY_ROLES_PER_FAMILY;
    }

    for (uint32_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        uint16_t rid = reg->entities[e].role_id;
        uint16_t fid = reg->roles[rid].family_id;
        if (fid < SY_NUM_FAMILIES) out->families[fid].entity_count++;
    }

    compute_inequality_indices(ana, &out->atkinson_eps05, &out->theil_t_idx);

    double best_res = -1.0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (ana->policy_pareto[p]) out->pareto_count++;
        if (ana->policy_mean_resilience[p] > best_res) {
            best_res = ana->policy_mean_resilience[p];
            out->best_policy_id = (uint16_t)p;
        }
    }

    double worst_dis = 1e300;
    for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
        if (deep->disruptions[d].count > 0U &&
            deep->disruptions[d].mean_resilience < worst_dis) {
            worst_dis = deep->disruptions[d].mean_resilience;
            out->worst_disruption_id = (uint16_t)d;
        }
    }

    double worst_qual = 1e300;
    for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
        if (deep->qualities[q].count > 0U &&
            deep->qualities[q].mean_resilience < worst_qual) {
            worst_qual = deep->qualities[q].mean_resilience;
            out->worst_quality_id = (uint16_t)q;
        }
    }
}

bool sy_verify_tourism_report_invariants(const SyTourismReport *rep,
                                         uint32_t n_rows) {
    uint32_t sum_pd = 0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
            sum_pd += rep->pol_x_dis[p][d].count;
            if (!isfinite(rep->pol_x_dis[p][d].mean_resilience)) return false;
        }
    }
    if (sum_pd != n_rows) return false;

    uint32_t sum_pq = 0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
            sum_pq += rep->pol_x_qual[p][q].count;
            if (!isfinite(rep->pol_x_qual[p][q].mean_resilience)) return false;
        }
    }
    if (sum_pq != n_rows) return false;

    uint32_t sum_ent = 0;
    for (uint32_t f = 0; f < SY_NUM_FAMILIES; ++f) {
        if (rep->families[f].role_count != SY_ROLES_PER_FAMILY) return false;
        sum_ent += rep->families[f].entity_count;
    }
    if (sum_ent != SY_NUM_ENTITIES) return false;
    if (rep->pareto_count == 0U) return false;
    if (!isfinite(rep->atkinson_eps05) || !isfinite(rep->theil_t_idx)) return false;
    return true;
}
