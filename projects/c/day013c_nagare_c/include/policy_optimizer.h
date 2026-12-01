#ifndef NG_POLICY_OPTIMIZER_H
#define NG_POLICY_OPTIMIZER_H

#include "nagare.h"
#include "scenarios.h"

typedef struct {
    int policy_id;
    double mean_settled;
    double mean_netted;
    double mean_lost;
    double mean_contagion;
    double mean_latency;
    double pareto_score;
    int is_pareto_efficient;
} NgPolicyFrontierPoint;

void ng_policy_frontier_eval(const NgScenarioBatch *batch, NgPolicyFrontierPoint out[NG_NUM_POLICIES],
                             int *out_best_policy);

#endif /* NG_POLICY_OPTIMIZER_H */
