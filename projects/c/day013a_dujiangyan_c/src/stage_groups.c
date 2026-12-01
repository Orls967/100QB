#include "stage_groups.h"
#include "eco_rules.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static DjGroupResult exec_group_A(const DjRegistry *reg, const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'A';
    g.group_name = "Foundation_Registry";
    g.start_stage = 1;
    g.end_stage = 27;
    DjRegistryAudit ra = dj_registry_audit(reg);
    g.passed = ra.all_ok && (DJ_NUM_ENTITIES == 1360U) && (DJ_NUM_ROLES == 440U);
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)ctx->logical_c_lines);
    snprintf(g.summary, sizeof(g.summary),
             "entities=1360 roles=440 unused=%u min_role=%u dup_jobdesk=%u",
             (unsigned)ra.unused_roles, (unsigned)ra.min_role_entities,
             (unsigned)ra.duplicate_jobdesks);
    return g;
}

static DjGroupResult exec_group_B(const DjAuditSummary *aud, const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'B';
    g.group_name = "Quality_Loss_Ledger";
    g.start_stage = 28;
    g.end_stage = 55;
    g.passed = ctx->model_fixtures_ok && (aud->unbalanced_ledger == 0U);
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)aud->unbalanced_ledger);
    snprintf(g.summary, sizeof(g.summary),
             "model_fixtures=%s unbalanced_ledger=%u",
             ctx->model_fixtures_ok ? "ok" : "fail", (unsigned)aud->unbalanced_ledger);
    return g;
}

static DjGroupResult exec_group_C(const DjRegistry *reg, const DjAnalyticsSummary *ana,
                                  const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'C';
    g.group_name = "Forty_Ecosystems";
    g.start_stage = 56;
    g.end_stage = 83;
    bool domain_ok = dj_verify_all_40_eco_domain_rules(reg);
    g.passed = domain_ok && ctx->eco_fixtures_ok && (ana->distinct_ecosystems >= 30U);
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)ana->distinct_ecosystems);
    snprintf(g.summary, sizeof(g.summary),
             "domain_40=%s distinct=%u/40 fix120=%s",
             domain_ok ? "ok" : "fail", (unsigned)ana->distinct_ecosystems,
             ctx->eco_fixtures_ok ? "ok" : "fail");
    return g;
}

static DjGroupResult exec_group_D(const DjPairTable *pt, const DjAuditSummary *aud,
                                  const DjOutputSummary *out_sum, const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'D';
    g.group_name = "AllPairs_Trace";
    g.start_stage = 84;
    g.end_stage = 111;
    g.passed = (pt->count == DJ_NUM_PAIRS) && (aud->pair_mismatch == 0U) &&
               (aud->missing_pairs_total == 0U) && ctx->hole_neg_ctrl_ok;
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)out_sum->trace_rows);
    snprintf(g.summary, sizeof(g.summary),
             "pairs=%u mismatch=%u hole_ctrl=%s trace_rows=%u",
             (unsigned)pt->count, (unsigned)aud->pair_mismatch,
             ctx->hole_neg_ctrl_ok ? "ok" : "fail", (unsigned)out_sum->trace_rows);
    return g;
}

static DjGroupResult exec_group_E(const DjScenarioRow *rows, uint32_t n_rows,
                                  const DjAuditSummary *aud, const DjDeepAnalytics *deep) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'E';
    g.group_name = "Policies_Grid_135k";
    g.start_stage = 112;
    g.end_stage = 139;
    g.passed = (n_rows > 0U) && (aud->constant_columns == 0U) && (aud->non_finite == 0U);
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)(rows[0].vol_offered_kl));
    snprintf(g.summary, sizeof(g.summary),
             "rows=%u const_cols=%u top_eco=%u bot_eco=%u",
             (unsigned)n_rows, (unsigned)aud->constant_columns,
             (unsigned)deep->top_eco_id, (unsigned)deep->bottom_eco_id);
    return g;
}

static DjGroupResult exec_group_F(const DjCrnSummary *crn, const DjQualitySensitivity *qsens) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'F';
    g.group_name = "CRN_Sensitivity";
    g.start_stage = 140;
    g.end_stage = 166;
    g.passed = qsens->ge_3se && crn->grad_ge_3se;
    g.digest = dj_fnv1a_u64(dj_fnv1a_init(), (uint64_t)crn->n_sentinels);
    snprintf(g.summary, sizeof(g.summary),
             "sentinels=%u qsens_t=%.2f pol7_salt_t=%.2f grad_t=%.2f",
             (unsigned)crn->n_sentinels, qsens->t_stat,
             crn->policies[7].salt_t_stat, crn->grad_t_stat);
    return g;
}

static DjGroupResult exec_group_G(const DjOutputSummary *out_sum, const DjValidationReport *val,
                                  const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'G';
    g.group_name = "SVG_WorkerParity";
    g.start_stage = 167;
    g.end_stage = 193;
    g.passed = (out_sum->invalid_xml_svgs == 0U) && val->html_gallery_ok && ctx->worker_parity_ok;
    g.digest = out_sum->det_svg_fnv1a ^ ctx->worker_parity_fnv1a;
    snprintf(g.summary, sizeof(g.summary),
             "svgs=%u max_b=%u gallery=%s w_parity=%s",
             (unsigned)out_sum->svg_count, (unsigned)out_sum->max_svg_bytes,
             val->html_gallery_ok ? "ok" : "fail", ctx->worker_parity_ok ? "ok" : "fail");
    return g;
}

static DjGroupResult exec_group_H(const DjValidationReport *val, const DjRunContext *ctx) {
    DjGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'H';
    g.group_name = "Bench_Audit_Report";
    g.start_stage = 194;
    g.end_stage = 219;
    g.passed = val->csv_schema_ok && (ctx->total_loop_allocs == 0ULL);
    g.digest = ctx->run1_hash;
    snprintf(g.summary, sizeof(g.summary),
             "csv_schema=%s upscale=%s loop_allocs=%llu",
             val->csv_schema_ok ? "ok" : "fail",
             val->upscale_ge_125_ok ? "ok" : "fail",
             (unsigned long long)ctx->total_loop_allocs);
    return g;
}

bool dj_execute_all_stage_groups(const char *out_dir,
                                 const DjRegistry *reg,
                                 const DjPairTable *pt,
                                 const DjScenarioRow *rows,
                                 uint32_t n_rows,
                                 const DjAuditSummary *aud,
                                 const DjAnalyticsSummary *ana,
                                 const DjDeepAnalytics *deep,
                                 const DjValidationReport *val,
                                 const DjCrnSummary *crn,
                                 const DjQualitySensitivity *qsens,
                                 const DjOutputSummary *out_sum,
                                 const DjRunContext *ctx,
                                 DjGroupResult out_groups[8]) {
    out_groups[0] = exec_group_A(reg, ctx);
    out_groups[1] = exec_group_B(aud, ctx);
    out_groups[2] = exec_group_C(reg, ana, ctx);
    out_groups[3] = exec_group_D(pt, aud, out_sum, ctx);
    out_groups[4] = exec_group_E(rows, n_rows, aud, deep);
    out_groups[5] = exec_group_F(crn, qsens);
    out_groups[6] = exec_group_G(out_sum, val, ctx);
    out_groups[7] = exec_group_H(val, ctx);

    for (int g = 0; g < 8; ++g) {
        char gpath[512];
        snprintf(gpath, sizeof(gpath), "%s/stages/group_%c.json", out_dir, out_groups[g].group_id);
        FILE *gf = fopen(gpath, "wb");
        if (!gf) return false;
        fprintf(gf,
                "{\"group\":\"%c\",\"name\":\"%s\",\"stages\":\"S%03u-S%03u\","
                "\"passed\":%s,\"digest\":\"%016llx\",\"summary\":\"%s\"}\n",
                out_groups[g].group_id, out_groups[g].group_name,
                (unsigned)out_groups[g].start_stage, (unsigned)out_groups[g].end_stage,
                out_groups[g].passed ? "true" : "false",
                (unsigned long long)out_groups[g].digest,
                out_groups[g].summary);
        fclose(gf);
    }
    return true;
}
