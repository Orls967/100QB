#ifndef SY_MODEL_H
#define SY_MODEL_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int64_t offered_ph;
    int64_t served_ph;
    int64_t diverted_ph;
    int64_t rejected_ph;
    int64_t noshow_ph;
    int64_t waitlisted_ph;
} SyQuotaLedger;

typedef struct {
    int32_t offer_ph;
    int32_t demand_ph;
    int32_t eff_density_bp;
    int32_t tol_density_bp;
    int32_t noshow_ppm;
    int32_t carrying_cap_ph;
    int32_t waitlist_cap_ph;
    int32_t divert_bp;
    int32_t permit_margin;
    int32_t service_cost_bp;
    int32_t fragility_bp;
    int32_t conflict_bp;
    int32_t exp_quality_bp;
    bool strict_daily_quota;
} SyTransferInput;

typedef struct {
    SyQuotaLedger ledger;
    int64_t overcrowding_impact;
    int64_t eco_damage_impact;
    int64_t conflict_impact;
    int64_t cost_k;
    int64_t exp_quality_sum;
    bool density_rejected;
} SyTransferOutput;

typedef struct {
    uint16_t eco_id;
    const char *eco_name;
    const char *metric_name;
    double served_ratio;
    double divert_ratio;
    double density_reject_ratio;
    double specific_metric_bp;
    int32_t benchmark_target_bp;
    bool meets_benchmark;
    bool balanced;
} SyEcoMetricResult;

void sy_ledger_add(SyQuotaLedger *dst, const SyQuotaLedger *src);
bool sy_ledger_is_balanced(const SyQuotaLedger *l);

SyTransferOutput sy_evaluate_quota_transfer(const SyTransferInput *in);

SyEcoMetricResult sy_compute_ecosystem_metric(const SyEcosystemSpec *eco,
                                              const SyQuotaLedger *l,
                                              int64_t density_rej_ph,
                                              int64_t conflict_sum);

bool sy_verify_model_fixtures_and_negatives(void);
bool sy_verify_ecosystem_fixtures_150(const SyRegistry *reg);

#endif /* SY_MODEL_H */
