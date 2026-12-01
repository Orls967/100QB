#ifndef SY_POLICY_MATRIX_H
#define SY_POLICY_MATRIX_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double pol_x_prc[SY_NUM_POLICIES][SY_NUM_PRICES];
    double pol_x_cap[SY_NUM_POLICIES][SY_NUM_CAPACITIES];
    double pol_x_con[SY_NUM_POLICIES][SY_NUM_CONTRACTS];
    uint32_t cnt_prc[SY_NUM_POLICIES][SY_NUM_PRICES];
    uint32_t cnt_cap[SY_NUM_POLICIES][SY_NUM_CAPACITIES];
    uint32_t cnt_con[SY_NUM_POLICIES][SY_NUM_CONTRACTS];
    double price_elasticity_slope;
    double capacity_elasticity_slope;
} SyPolicyMatrix;

void sy_build_policy_matrix(const SyScenarioRow *rows,
                            uint32_t n_rows,
                            SyPolicyMatrix *out);

bool sy_verify_policy_matrix_invariants(const SyPolicyMatrix *pm, uint32_t n_rows);

#endif /* SY_POLICY_MATRIX_H */
