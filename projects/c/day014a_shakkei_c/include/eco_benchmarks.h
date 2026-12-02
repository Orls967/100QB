#ifndef SHAKKEI_ECO_BENCHMARKS_H
#define SHAKKEI_ECO_BENCHMARKS_H

#include "model.h"
#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t calm_score_bp[SH_NUM_ECOSYSTEMS];
    int32_t stress_score_bp[SH_NUM_ECOSYSTEMS];
    int32_t severe_score_bp[SH_NUM_ECOSYSTEMS];
    int32_t bench_gap_bp[SH_NUM_ECOSYSTEMS];
    double density_group_lic[3]; /* 0=Simple, 1=Medium, 2=Dense */
    double scope_group_lic[3];   /* 0=National, 1=Regional, 2=Global */
    uint32_t fixtures_120_passed;
    uint32_t benchmarks_met;
    bool benchmarks_ok;
} ShEcoBenchmarkReport;

ShEcoBenchmarkReport sh_build_eco_benchmarks(const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_eco_benchmarks_120(const ShEcoBenchmarkReport *eb);
bool sh_write_eco_benchmarks_json(const char *out_dir, const ShEcoBenchmarkReport *eb);

#endif
