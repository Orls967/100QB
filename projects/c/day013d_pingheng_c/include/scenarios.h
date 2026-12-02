#ifndef PH_SCENARIOS_H
#define PH_SCENARIOS_H

#include "ledger.h"
#include "model.h"
#include "pairs.h"
#include "pingheng.h"
#include "registry.h"

typedef struct {
    int32_t scenario_id;
    int32_t d, m, f, k, c, p;
    int64_t offered_mwh;
    int64_t delivered_mwh;
    int64_t stored_mwh;
    int64_t rejected_mwh;
    int64_t lost_mwh;
    int64_t queued_mwh;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    double delivered_ratio;
    double curtailment_ratio;
    double unserved_ratio;
    double congestion_idx;
    double freq_dev_hz;
    double peak_load_ratio;
    double price_variance;
    double emission_intensity;
    double unit_dispatch_cost;
    double stability_score;
    double cross_eco_reject_rate;
    double within_eco_reject_rate;
} PhScenarioRow;

typedef struct {
    PhScenarioRow *rows;
    int32_t count;
    int64_t ledger_failures;
    int64_t pair_failures;
    int64_t nan_inf_failures;
    uint64_t loop_allocs;
    double eco_delivered[PH_NUM_ECOSYSTEMS];
    double eco_offered[PH_NUM_ECOSYSTEMS];
    PhEnergyLedger ref_eco_ledgers[PH_NUM_ECOSYSTEMS];
    PhEnergyLedger ref_total_ledger;
    double nondeg_rel_diff;
} PhScenarioBatch;

int ph_run_scenarios_parallel(const PhRegistry *reg, const PhModelTables *mt, int32_t limit,
                              int num_workers, uint64_t master_seed, PhScenarioBatch *out_batch);

PhScenarioRow ph_eval_single_scenario_perturbed(const PhRegistry *reg, const PhModelTables *mt,
                                                int32_t scenario_id, uint64_t master_seed,
                                                double offer_scale, double cost_shift_bps,
                                                double cap_scale);

double ph_eval_eco_aggregated_proxy(const PhRegistry *reg, const PhModelTables *mt,
                                    int32_t scenario_id, int64_t *out_delivered);

void ph_scenario_batch_free(PhScenarioBatch *b);

#endif /* PH_SCENARIOS_H */
