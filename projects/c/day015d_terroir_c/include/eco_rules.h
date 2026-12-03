#ifndef TR_ECO_RULES_H
#define TR_ECO_RULES_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t eff_integrity_bp;
    int32_t eco_reversal_bp;
    int32_t eco_price_bp;
    int32_t eco_buffer_bp;
    int32_t leakage_deduction_bp;
    uint16_t permanence_horizon_yr;
} TrEcoStepAdjust;

typedef struct {
    uint8_t eco_id;
    int32_t min_additionality_cls;
    int32_t min_permanence_cls;
    int32_t base_buffer_bp;
    int32_t max_reversal_cap_bp;
    int32_t drawdown_priority;
} TrEcoPolicyRule;

void tr_eco_eval_step(uint8_t eco_id, uint8_t dis, uint8_t rev,
                      uint8_t price_reg, uint8_t rule,
                      TrEcoStepAdjust *adj);
void tr_eco_get_policy_rule(uint8_t eco_id, uint8_t rule, TrEcoPolicyRule *out);
bool tr_eco_additionality_ok(const TrEntity *ent, uint8_t rule);
int32_t tr_eco_leakage_penalty_bp(uint8_t eco_id, uint8_t dis, uint8_t pol);
int32_t tr_eco_buffer_drawdown_u(int32_t reversed_u, int32_t pool_avail_u,
                                 uint8_t eco_id, uint8_t pol);
uint16_t tr_eco_permanence_horizon_years(uint8_t eco_id, uint8_t perm_cls);
const char *tr_disturbance_name(uint8_t dis);
const char *tr_reversal_regime_name(uint8_t rev);
const char *tr_price_regime_name(uint8_t prc);
const char *tr_rule_name(uint8_t rule);
bool tr_eco_benchmark_ok(const TrRegistry *reg, const double eco_issued_ratios[TR_NUM_ECOSYSTEMS]);
uint32_t tr_eco_distinct_count(const double eco_issued_ratios[TR_NUM_ECOSYSTEMS]);

#endif
