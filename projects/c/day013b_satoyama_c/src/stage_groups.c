#include "stage_groups.h"
#include "eco_rules.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static SyGroupResult exec_group_A(const SyRegistry *reg, const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'A';
    g.group_name = "Foundation_Registry";
    g.start_stage = 1;
    g.end_stage = 34;
    SyRegistryAudit ra = sy_registry_audit(reg);
    g.passed = ra.all_ok && (SY_NUM_ENTITIES == 1700U) && (SY_NUM_ROLES == 550U);
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)ctx->logical_c_lines);
    snprintf(g.summary, sizeof(g.summary),
             "entities=1700 roles=550 unused=%u min_role=%u dup_jobdesk=%u",
             (unsigned)ra.unused_roles, (unsigned)ra.min_role_entities,
             (unsigned)ra.duplicate_jobdesks);
    return g;
}

static SyGroupResult exec_group_B(const SyAuditSummary *aud, const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'B';
    g.group_name = "Experience_NoShow_Ledger";
    g.start_stage = 35;
    g.end_stage = 69;
    g.passed = ctx->model_fixtures_ok && (aud->unbalanced_ledger == 0U);
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)aud->unbalanced_ledger);
    snprintf(g.summary, sizeof(g.summary),
             "model_fixtures=%s unbalanced_ledger=%u",
             ctx->model_fixtures_ok ? "ok" : "fail", (unsigned)aud->unbalanced_ledger);
    return g;
}

static SyGroupResult exec_group_C(const SyRegistry *reg, const SyAnalyticsSummary *ana,
                                  const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'C';
    g.group_name = "Fifty_Ecosystems";
    g.start_stage = 70;
    g.end_stage = 104;
    bool domain_ok = sy_verify_all_50_eco_domain_rules(reg);
    g.passed = domain_ok && ctx->eco_fixtures_ok && (ana->distinct_ecosystems >= 38U);
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)ana->distinct_ecosystems);
    snprintf(g.summary, sizeof(g.summary),
             "domain_50=%s distinct=%u/50 fix150=%s",
             domain_ok ? "ok" : "fail", (unsigned)ana->distinct_ecosystems,
             ctx->eco_fixtures_ok ? "ok" : "fail");
    return g;
}

static SyGroupResult exec_group_D(const SyPairTable *pt, const SyAuditSummary *aud,
                                  const SyOutputSummary *out_sum, const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'D';
    g.group_name = "AllPairs_Trace";
    g.start_stage = 105;
    g.end_stage = 139;
    g.passed = (pt->count == SY_NUM_PAIRS) && (aud->pair_mismatch == 0U) &&
               (aud->missing_pairs_total == 0U) && ctx->hole_neg_ctrl_ok;
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)out_sum->trace_rows);
    snprintf(g.summary, sizeof(g.summary),
             "pairs=%u mismatch=%u hole_ctrl=%s trace_rows=%u",
             (unsigned)pt->count, (unsigned)aud->pair_mismatch,
             ctx->hole_neg_ctrl_ok ? "ok" : "fail", (unsigned)out_sum->trace_rows);
    return g;
}

static SyGroupResult exec_group_E(const SyScenarioRow *rows, uint32_t n_rows,
                                  const SyAuditSummary *aud, const SyDeepAnalytics *deep,
                                  const SyOutputSummary *out_sum) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'E';
    g.group_name = "Policies_Grid_168k";
    g.start_stage = 140;
    g.end_stage = 174;
    g.passed = (n_rows > 0U) && (aud->constant_columns == 0U) &&
               (aud->non_finite == 0U) && out_sum->eco_ledger_sum_ok;
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)(rows[0].quota_offered));
    snprintf(g.summary, sizeof(g.summary),
             "rows=%u const_cols=%u eco_sum=%s top=%u bot=%u",
             (unsigned)n_rows, (unsigned)aud->constant_columns,
             out_sum->eco_ledger_sum_ok ? "ok" : "fail",
             (unsigned)deep->top_eco_id, (unsigned)deep->bottom_eco_id);
    return g;
}

static SyGroupResult exec_group_F(const SyCrnSummary *crn, const SyQualitySensitivity *qsens) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'F';
    g.group_name = "CRN_Sensitivity";
    g.start_stage = 175;
    g.end_stage = 208;
    g.passed = qsens->ge_3se && crn->seasonal_ge_3se;
    g.digest = sy_fnv1a_u64(sy_fnv1a_init(), (uint64_t)crn->n_sentinels);
    snprintf(g.summary, sizeof(g.summary),
             "sentinels=%u qsens_t=%.2f seas_t=%.2f cross_t=%.2f",
             (unsigned)crn->n_sentinels, qsens->t_stat,
             crn->seasonal_t_stat, crn->cross_t_stat);
    return g;
}

static SyGroupResult exec_group_G(const SyOutputSummary *out_sum, const SyValidationReport *val,
                                  const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'G';
    g.group_name = "SVG_WorkerParity";
    g.start_stage = 209;
    g.end_stage = 241;
    g.passed = (out_sum->invalid_xml_svgs == 0U) && val->html_gallery_ok && ctx->worker_parity_ok;
    g.digest = out_sum->det_svg_fnv1a ^ ctx->worker_parity_fnv1a;
    snprintf(g.summary, sizeof(g.summary),
             "svgs=%u max_b=%u gallery=%s w_parity=%s",
             (unsigned)out_sum->svg_count, (unsigned)out_sum->max_svg_bytes,
             val->html_gallery_ok ? "ok" : "fail", ctx->worker_parity_ok ? "ok" : "fail");
    return g;
}

static SyGroupResult exec_group_H(const SyValidationReport *val, const SyRunContext *ctx) {
    SyGroupResult g;
    memset(&g, 0, sizeof(g));
    g.group_id = 'H';
    g.group_name = "Bench_Memory_Report";
    g.start_stage = 242;
    g.end_stage = 274;
    g.passed = val->csv_schema_ok && (ctx->total_loop_allocs == 0ULL) && (ctx->peak_rss_mb <= 1024.0);
    g.digest = ctx->run1_hash;
    snprintf(g.summary, sizeof(g.summary),
             "csv_schema=%s upscale=%s rss_mb=%.2f loop_allocs=%llu",
             val->csv_schema_ok ? "ok" : "fail",
             val->upscale_ge_125_ok ? "ok" : "fail",
             ctx->peak_rss_mb,
             (unsigned long long)ctx->total_loop_allocs);
    return g;
}

bool sy_execute_all_stage_groups(const char *out_dir,
                                 const SyRegistry *reg,
                                 const SyPairTable *pt,
                                 const SyScenarioRow *rows,
                                 uint32_t n_rows,
                                 const SyAuditSummary *aud,
                                 const SyAnalyticsSummary *ana,
                                 const SyDeepAnalytics *deep,
                                 const SyValidationReport *val,
                                 const SyCrnSummary *crn,
                                 const SyQualitySensitivity *qsens,
                                 const SyOutputSummary *out_sum,
                                 const SyRunContext *ctx,
                                 SyGroupResult out_groups[8]) {
    out_groups[0] = exec_group_A(reg, ctx);
    out_groups[1] = exec_group_B(aud, ctx);
    out_groups[2] = exec_group_C(reg, ana, ctx);
    out_groups[3] = exec_group_D(pt, aud, out_sum, ctx);
    out_groups[4] = exec_group_E(rows, n_rows, aud, deep, out_sum);
    out_groups[5] = exec_group_F(crn, qsens);
    out_groups[6] = exec_group_G(out_sum, val, ctx);
    out_groups[7] = exec_group_H(val, ctx);

    char gpath[512];
    snprintf(gpath, sizeof(gpath), "%s/stages/groups_summary.json", out_dir);
    FILE *gf = fopen(gpath, "wb");
    if (!gf) return false;
    fprintf(gf, "[\n");
    for (int g = 0; g < 8; ++g) {
        fprintf(gf,
                "  {\"group\":\"%c\",\"name\":\"%s\",\"stages\":\"S%03u-S%03u\","
                "\"passed\":%s,\"digest\":\"%016llx\",\"summary\":\"%s\"}%s\n",
                out_groups[g].group_id, out_groups[g].group_name,
                (unsigned)out_groups[g].start_stage, (unsigned)out_groups[g].end_stage,
                out_groups[g].passed ? "true" : "false",
                (unsigned long long)out_groups[g].digest,
                out_groups[g].summary,
                (g < 7) ? "," : "");
    }
    fprintf(gf, "]\n");
    fclose(gf);
    return true;
}
