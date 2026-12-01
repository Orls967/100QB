#ifndef DJ_MODEL_H
#define DJ_MODEL_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int64_t offered_kl;
    int64_t utilized_kl;
    int64_t recycled_kl;
    int64_t rejected_kl;
    int64_t lost_kl;
    int64_t stored_kl;
} DjWaterLedger;

typedef struct {
    int32_t offer_kl;
    int32_t demand_kl;
    int32_t eff_sal_ppm;
    int32_t tol_sal_ppm;
    int32_t eff_turb_ntu;
    int32_t tol_turb_ntu;
    int32_t loss_ppm;
    int32_t canal_cap_kl;
    int32_t store_cap_kl;
    int32_t reuse_bp;
    int32_t rights_margin;
    int32_t tariff_cost_bp;
    int32_t conflict_bp;
    bool strict_sal_quota;
} DjTransferInput;

typedef struct {
    DjWaterLedger ledger;
    int64_t salt_impact;
    int64_t crop_fail_impact;
    int64_t conflict_impact;
    int64_t cost_k;
    int64_t quality_ok_kl;
    bool quality_rejected;
} DjTransferOutput;

typedef struct {
    uint16_t eco_id;
    const char *eco_name;
    const char *metric_name;
    double utilization_ratio;
    double quality_reject_ratio;
    double specific_metric_bp;
    int32_t benchmark_target_bp;
    bool meets_benchmark;
    bool balanced;
} DjEcoMetricResult;

void dj_ledger_add(DjWaterLedger *dst, const DjWaterLedger *src);
bool dj_ledger_is_balanced(const DjWaterLedger *l);

DjTransferOutput dj_evaluate_water_transfer(const DjTransferInput *in);

DjEcoMetricResult dj_compute_ecosystem_metric(const DjEcosystemSpec *eco,
                                              const DjWaterLedger *l,
                                              int64_t quality_rej_kl,
                                              int64_t conflict_sum);

bool dj_verify_model_fixtures_and_negatives(void);
bool dj_verify_ecosystem_fixtures_120(const DjRegistry *reg);

#endif /* DJ_MODEL_H */
