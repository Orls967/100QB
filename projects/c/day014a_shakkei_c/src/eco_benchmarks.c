#include "eco_benchmarks.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void sh_eval_eco_regime(const ShRegistry *reg, const ShPairTable *pt,
                               uint8_t dis_id, uint8_t qual_id,
                               int32_t scores_out[SH_NUM_ECOSYSTEMS],
                               double lic_out[SH_NUM_ECOSYSTEMS]) {
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return;

    ShLicenseLedger eco_l[SH_NUM_ECOSYSTEMS];
    int64_t eco_cs[SH_NUM_ECOSYSTEMS];
    int64_t eco_cnt[SH_NUM_ECOSYSTEMS];
    sh_evaluate_scenario_pairs(reg, pt, bm, 0, 0, dis_id, qual_id, 2, 3, 1, 0,
                               eco_l, eco_cs, eco_cnt);
    free(bm);

    for (uint16_t e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        scores_out[e] = sh_compute_eco_metric(e, &eco_l[e], eco_cs[e], eco_cnt[e]);
        double off = (eco_l[e].units_offered > 0) ? (double)eco_l[e].units_offered : 1.0;
        lic_out[e] = (double)eco_l[e].units_licensed / off;
    }
}

ShEcoBenchmarkReport sh_build_eco_benchmarks(const ShRegistry *reg, const ShPairTable *pt) {
    ShEcoBenchmarkReport eb;
    memset(&eb, 0, sizeof(eb));

    double calm_lic[SH_NUM_ECOSYSTEMS] = {0};
    double stress_lic[SH_NUM_ECOSYSTEMS] = {0};
    double severe_lic[SH_NUM_ECOSYSTEMS] = {0};

    sh_eval_eco_regime(reg, pt, 0, 1, eb.calm_score_bp, calm_lic);
    sh_eval_eco_regime(reg, pt, 2, 6, eb.stress_score_bp, stress_lic);
    sh_eval_eco_regime(reg, pt, 9, 10, eb.severe_score_bp, severe_lic);

    int dens_cnt[3] = {0};
    int scope_cnt[3] = {0};
    uint32_t f120 = 0;
    uint32_t bmet = 0;

    for (uint16_t e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        const ShEcosystemDef *ed = &k_ecosystems[e];
        eb.bench_gap_bp[e] = eb.calm_score_bp[e] - ed->bench_target_bp;
        if (eb.calm_score_bp[e] >= ed->bench_target_bp - 1500) {
            bmet++;
        }

        if (eb.calm_score_bp[e] >= 0 && eb.calm_score_bp[e] <= 10000) f120++;
        if (eb.stress_score_bp[e] >= 0 && eb.stress_score_bp[e] <= 10000) f120++;
        if (eb.severe_score_bp[e] >= 0 && eb.severe_score_bp[e] <= 10000 &&
            eb.severe_score_bp[e] <= eb.calm_score_bp[e]) {
            f120++;
        }

        if (ed->rights_density < 3) {
            eb.density_group_lic[ed->rights_density] += stress_lic[e];
            dens_cnt[ed->rights_density]++;
        }
        if (ed->ter_scope < 3) {
            eb.scope_group_lic[ed->ter_scope] += stress_lic[e];
            scope_cnt[ed->ter_scope]++;
        }
    }

    for (int i = 0; i < 3; ++i) {
        if (dens_cnt[i] > 0) eb.density_group_lic[i] /= (double)dens_cnt[i];
        if (scope_cnt[i] > 0) eb.scope_group_lic[i] /= (double)scope_cnt[i];
    }

    eb.fixtures_120_passed = f120;
    eb.benchmarks_met = bmet;
    eb.benchmarks_ok = (f120 == 120U) && (bmet >= 30U);
    return eb;
}

bool sh_verify_eco_benchmarks_120(const ShEcoBenchmarkReport *eb) {
    if (!eb->benchmarks_ok || eb->fixtures_120_passed != 120U) return false;
    for (int i = 0; i < 3; ++i) {
        if (!isfinite(eb->density_group_lic[i]) || eb->density_group_lic[i] < 0.0 ||
            eb->density_group_lic[i] > 1.0) {
            return false;
        }
        if (!isfinite(eb->scope_group_lic[i]) || eb->scope_group_lic[i] < 0.0 ||
            eb->scope_group_lic[i] > 1.0) {
            return false;
        }
    }
    return eb->density_group_lic[0] >= eb->density_group_lic[2];
}

bool sh_write_eco_benchmarks_json(const char *out_dir, const ShEcoBenchmarkReport *eb) {
    char path[512];
    snprintf(path, sizeof(path), "%s/eco_benchmarks.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"fixtures_120_passed\": %u,\n", eb->fixtures_120_passed);
    fprintf(fp, "  \"benchmarks_met\": %u,\n", eb->benchmarks_met);
    fprintf(fp, "  \"density_group_lic\": [%.6f, %.6f, %.6f],\n",
            eb->density_group_lic[0], eb->density_group_lic[1], eb->density_group_lic[2]);
    fprintf(fp, "  \"scope_group_lic\": [%.6f, %.6f, %.6f]\n",
            eb->scope_group_lic[0], eb->scope_group_lic[1], eb->scope_group_lic[2]);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}
