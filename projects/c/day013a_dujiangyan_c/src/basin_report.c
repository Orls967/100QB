#include "basin_report.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void compute_inequality_indices(const DjAnalyticsSummary *ana,
                                       double *atkinson_out,
                                       double *theil_out) {
    double vals[DJ_NUM_ECOSYSTEMS];
    double sum = 0.0;
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        double v = ana->eco_metrics[e].utilization_ratio;
        if (v < 1e-9) v = 1e-9;
        vals[e] = v;
        sum += v;
    }
    double mean = sum / (double)DJ_NUM_ECOSYSTEMS;
    if (mean <= 1e-12) {
        *atkinson_out = 0.0;
        *theil_out = 0.0;
        return;
    }

    /* Atkinson index with epsilon = 0.5 */
    double sqrt_sum = 0.0;
    double theil_sum = 0.0;
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        sqrt_sum += sqrt(vals[e]);
        double ratio = vals[e] / mean;
        theil_sum += ratio * log(ratio);
    }
    double avg_sqrt = sqrt_sum / (double)DJ_NUM_ECOSYSTEMS;
    double atk = 1.0 - (avg_sqrt * avg_sqrt) / mean;
    if (atk < 0.0) atk = 0.0;
    if (atk > 1.0) atk = 1.0;

    double theil = theil_sum / (double)DJ_NUM_ECOSYSTEMS;
    if (theil < 0.0) theil = 0.0;

    *atkinson_out = atk;
    *theil_out = theil;
}

void dj_build_basin_report(const DjRegistry *reg,
                           const DjScenarioRow *rows,
                           uint32_t n_rows,
                           const DjAnalyticsSummary *ana,
                           const DjDeepAnalytics *deep,
                           DjBasinReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];
        if (r->pol_id < DJ_NUM_POLICIES && r->dis_id < DJ_NUM_DISRUPTIONS) {
            DjCrossCell *c = &out->pol_x_dis[r->pol_id][r->dis_id];
            c->mean_resilience += r->basin_resilience_score;
            c->mean_salt_idx += r->salt_intrusion_idx;
            c->mean_conflict += r->upstream_downstream_conflict_idx;
            c->count++;
        }
        if (r->pol_id < DJ_NUM_POLICIES && r->qual_id < DJ_NUM_QUALITIES) {
            DjCrossCell *c = &out->pol_x_qual[r->pol_id][r->qual_id];
            c->mean_resilience += r->basin_resilience_score;
            c->mean_salt_idx += r->salt_intrusion_idx;
            c->mean_conflict += r->upstream_downstream_conflict_idx;
            c->count++;
        }
    }

    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
            DjCrossCell *c = &out->pol_x_dis[p][d];
            if (c->count > 0U) {
                double dn = (double)c->count;
                c->mean_resilience /= dn;
                c->mean_salt_idx /= dn;
                c->mean_conflict /= dn;
            }
        }
        for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
            DjCrossCell *c = &out->pol_x_qual[p][q];
            if (c->count > 0U) {
                double dn = (double)c->count;
                c->mean_resilience /= dn;
                c->mean_salt_idx /= dn;
                c->mean_conflict /= dn;
            }
        }
    }

    for (uint16_t f = 0; f < DJ_NUM_FAMILIES; ++f) {
        out->families[f].family_id = f;
        for (uint16_t t = 0; t < DJ_ROLES_PER_FAMILY; ++t) {
            uint16_t rid = (uint16_t)(f * DJ_ROLES_PER_FAMILY + t);
            out->families[f].role_count++;
            out->families[f].mean_auth_kl += (double)reg->roles[rid].auth_kl;
            out->families[f].mean_strict_bp += (double)reg->roles[rid].quality_strict_bp;
        }
        out->families[f].mean_auth_kl /= (double)DJ_ROLES_PER_FAMILY;
        out->families[f].mean_strict_bp /= (double)DJ_ROLES_PER_FAMILY;
    }

    for (uint32_t e = 0; e < DJ_NUM_ENTITIES; ++e) {
        uint16_t rid = reg->entities[e].role_id;
        uint16_t fid = reg->roles[rid].family_id;
        if (fid < DJ_NUM_FAMILIES) {
            out->families[fid].entity_count++;
        }
    }

    compute_inequality_indices(ana, &out->atkinson_eps05, &out->theil_t_idx);

    double best_res = -1.0;
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        if (ana->policy_pareto[p]) out->pareto_count++;
        if (ana->policy_mean_resilience[p] > best_res) {
            best_res = ana->policy_mean_resilience[p];
            out->best_policy_id = (uint16_t)p;
        }
    }

    double worst_dis = 1e300;
    for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
        if (deep->disruptions[d].count > 0U &&
            deep->disruptions[d].mean_resilience < worst_dis) {
            worst_dis = deep->disruptions[d].mean_resilience;
            out->worst_disruption_id = (uint16_t)d;
        }
    }

    double worst_qual = 1e300;
    for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
        if (deep->qualities[q].count > 0U &&
            deep->qualities[q].mean_resilience < worst_qual) {
            worst_qual = deep->qualities[q].mean_resilience;
            out->worst_quality_id = (uint16_t)q;
        }
    }
}

bool dj_write_basin_report_files(const char *out_dir,
                                 const DjRegistry *reg,
                                 const DjBasinReport *rep) {
    char path[512];

    snprintf(path, sizeof(path), "%s/audits/policy_x_disruption.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "policy_id,policy_code,disruption_id,disruption_code,count,mean_resilience,mean_salt_idx,mean_conflict\n");
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
            const DjCrossCell *c = &rep->pol_x_dis[p][d];
            fprintf(fp, "%u,%s,%u,%s,%u,%.6f,%.6f,%.6f\n",
                    (unsigned)p, reg->policies[p].code,
                    (unsigned)d, reg->disruptions[d].code,
                    (unsigned)c->count, c->mean_resilience,
                    c->mean_salt_idx, c->mean_conflict);
        }
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/policy_x_quality.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "policy_id,policy_code,quality_id,quality_code,count,mean_resilience,mean_salt_idx,mean_conflict\n");
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
            const DjCrossCell *c = &rep->pol_x_qual[p][q];
            fprintf(fp, "%u,%s,%u,%s,%u,%.6f,%.6f,%.6f\n",
                    (unsigned)p, reg->policies[p].code,
                    (unsigned)q, reg->qualities[q].code,
                    (unsigned)c->count, c->mean_resilience,
                    c->mean_salt_idx, c->mean_conflict);
        }
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/role_families_40.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "family_id,role_count,entity_count,mean_auth_kl,mean_strict_bp\n");
    for (uint32_t f = 0; f < DJ_NUM_FAMILIES; ++f) {
        const DjRoleFamilySummary *rf = &rep->families[f];
        fprintf(fp, "F%02u,%u,%u,%.2f,%.2f\n",
                (unsigned)rf->family_id, (unsigned)rf->role_count,
                (unsigned)rf->entity_count, rf->mean_auth_kl,
                rf->mean_strict_bp);
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/basin_summary.txt", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "Dujiangyan Synthetic Basin Summary (day013a)\n");
    fprintf(fp, "===========================================\n");
    fprintf(fp, "Atkinson (eps=0.5): %.6f\n", rep->atkinson_eps05);
    fprintf(fp, "Theil T index     : %.6f\n", rep->theil_t_idx);
    fprintf(fp, "Pareto policies   : %u\n", (unsigned)rep->pareto_count);
    fprintf(fp, "Best policy       : %s (%s)\n",
            reg->policies[rep->best_policy_id].code,
            reg->policies[rep->best_policy_id].name);
    fprintf(fp, "Worst disruption  : %s (%s)\n",
            reg->disruptions[rep->worst_disruption_id].code,
            reg->disruptions[rep->worst_disruption_id].name);
    fprintf(fp, "Worst quality     : %s (%s)\n",
            reg->qualities[rep->worst_quality_id].code,
            reg->qualities[rep->worst_quality_id].name);
    fclose(fp);
    return true;
}

bool dj_verify_basin_report_invariants(const DjBasinReport *rep,
                                       uint32_t n_rows) {
    uint32_t sum_pd = 0;
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        for (uint32_t d = 0; d < DJ_NUM_DISRUPTIONS; ++d) {
            sum_pd += rep->pol_x_dis[p][d].count;
            if (!isfinite(rep->pol_x_dis[p][d].mean_resilience)) return false;
        }
    }
    if (sum_pd != n_rows) return false;

    uint32_t sum_pq = 0;
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
            sum_pq += rep->pol_x_qual[p][q].count;
            if (!isfinite(rep->pol_x_qual[p][q].mean_resilience)) return false;
        }
    }
    if (sum_pq != n_rows) return false;

    uint32_t sum_ent = 0;
    for (uint32_t f = 0; f < DJ_NUM_FAMILIES; ++f) {
        if (rep->families[f].role_count != DJ_ROLES_PER_FAMILY) return false;
        sum_ent += rep->families[f].entity_count;
    }
    if (sum_ent != DJ_NUM_ENTITIES) return false;
    if (rep->pareto_count == 0U) return false;
    if (!isfinite(rep->atkinson_eps05) || !isfinite(rep->theil_t_idx)) return false;
    return true;
}
