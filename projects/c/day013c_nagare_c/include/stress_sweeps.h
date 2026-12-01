#ifndef NG_STRESS_SWEEPS_H
#define NG_STRESS_SWEEPS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double quality_elasticity;
    double funding_elasticity;
    double capacity_elasticity;
    double policy_marginal_gain[NG_NUM_POLICIES];
    double max_stress_curvature;
    double quality_funding_interaction;
    double capacity_policy_interaction;
} NgSweepReport;

NgSweepReport ng_stress_sweeps_evaluate(const NgRegistry *reg, const NgModelTables *mt, int d);
int ng_stress_sweeps_verify_monotonicity(const NgRegistry *reg, const NgModelTables *mt, int d);

#endif /* NG_STRESS_SWEEPS_H */
