#ifndef NG_MODEL_H
#define NG_MODEL_H

#include "nagare.h"
#include "registry.h"

typedef struct {
    int id;
    char name[40];
    double liquidity_shock;
    double haircut_shock_bps;
    double default_mult;
    double rtgs_congestion;
    double contagion_amp;
} NgDisruptionProfile;

typedef struct {
    int id;
    char name[24];
    double grade_floor;
    double base_haircut_bps;
    double volatility_bps;
    double tier1_share;
} NgQualityRegime;

typedef struct {
    int id;
    char name[32];
    double spread_bps;
    double funding_cost_factor;
} NgFundingRegime;

typedef struct {
    int id;
    char name[32];
    double capacity_mult;
    double queue_absorb_factor;
} NgCapacityRegime;

typedef struct {
    int id;
    char name[32];
    double netting_boost;
    double loss_dampener;
    double rejection_strictness;
    double margin_buffer_req;
} NgContractRule;

typedef struct {
    int id;
    char name[32];
    double repo_backstop;
    double netting_boost;
    double haircut_cap_dampener;
    double exposure_strictness;
    double buffer_pool_boost;
    double collateral_upgrade;
    double fx_swap_bridge;
    double latency_relief;
} NgPolicySpec;

typedef struct {
    NgDisruptionProfile disruptions[NG_NUM_DISRUPTIONS];
    NgQualityRegime qualities[NG_NUM_QUALITIES];
    NgFundingRegime fundings[NG_NUM_FUNDING];
    NgCapacityRegime capacities[NG_NUM_CAPACITIES];
    NgContractRule contracts[NG_NUM_CONTRACTS];
    NgPolicySpec policies[NG_NUM_POLICIES];
} NgModelTables;

void ng_model_tables_init(NgModelTables *mt);
void ng_model_decode_scenario(int32_t scenario_id, int *d, int *q, int *f, int *k, int *m, int *p);
double ng_model_simulate_1290_steps(const NgModelTables *mt, int d, int q, int f, int k, int m, int p,
                                    double *out_peak_stress, double *out_avg_latency);

typedef struct {
    double pre_shock_stress;
    double peak_shock_stress;
    double recovery_stress;
    double pre_shock_latency;
    double peak_shock_latency;
    double recovery_latency;
    int half_life_steps;
} NgIntradayPhases;

void ng_model_simulate_phases(const NgModelTables *mt, int d, int q, int f, int k, int m, int p,
                              NgIntradayPhases *out);
int ng_model_verify_tables(const NgModelTables *mt);

#endif /* NG_MODEL_H */
