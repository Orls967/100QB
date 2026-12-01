#ifndef NG_POLICY_MATRIX_H
#define NG_POLICY_MATRIX_H

#include "nagare.h"
#include "scenarios.h"

typedef struct {
    double payoff[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    double regret[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    double min_worst_case[NG_NUM_POLICIES];
    int minimax_policy;
} NgPolicyPayoffMatrix;

void ng_policy_matrix_build(const NgScenarioBatch *batch, NgPolicyPayoffMatrix *out);

#endif /* NG_POLICY_MATRIX_H */
