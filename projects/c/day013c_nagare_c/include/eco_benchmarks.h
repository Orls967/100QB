#ifndef NG_ECO_BENCHMARKS_H
#define NG_ECO_BENCHMARKS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    int eco_id;
    double expected_settled_low;
    double expected_settled_high;
    double max_haircut_bps;
    double min_netting_affinity;
    double stress_resilience_score;
    int benchmark_passed;
} NgEcoBenchmarkCheck;

int ng_eco_benchmarks_verify_all(const NgRegistry *reg, const NgModelTables *mt,
                                 NgEcoBenchmarkCheck out[NG_NUM_ECOSYSTEMS]);

#endif /* NG_ECO_BENCHMARKS_H */
