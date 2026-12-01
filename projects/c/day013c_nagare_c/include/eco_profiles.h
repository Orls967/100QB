#ifndef NG_ECO_PROFILES_H
#define NG_ECO_PROFILES_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    NgEcoCategory category;
    int eco_count;
    double mean_haircut_bps;
    double mean_netting_affinity;
    double mean_benchmark_settled;
    double category_resilience;
} NgCategoryProfile;

void ng_eco_profiles_compute(const NgRegistry *reg, const NgModelTables *mt, int d, int p,
                             NgCategoryProfile out[7]);

#endif /* NG_ECO_PROFILES_H */
