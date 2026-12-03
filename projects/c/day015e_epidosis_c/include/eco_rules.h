#ifndef EP_ECO_RULES_H
#define EP_ECO_RULES_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t eff_viability_bp;
    int32_t eco_decay_bp;
    int32_t eco_transit_bp;
    int32_t eco_regen_boost_bp;
    uint16_t regen_interval_steps;
} EpEcoStepAdjust;

typedef struct {
    uint8_t eco_id;
    int32_t min_viability_bp;
    int32_t dup_backup_bp;
    int32_t max_transit_loss_bp;
    uint16_t test_cadence_steps;
} EpEcoStorageRule;

void ep_eco_eval_step(uint8_t eco_id, uint8_t dis, uint8_t dec,
                      uint8_t dem, uint8_t rule,
                      EpEcoStepAdjust *adj);
void ep_eco_get_storage_rule(uint8_t eco_id, uint8_t rule, EpEcoStorageRule *out);
bool ep_eco_viability_pass(const EpEntity *ent, uint8_t rule);
int32_t ep_eco_transit_loss_bp(uint8_t eco_id, uint8_t dis, uint8_t pol);
int32_t ep_eco_regen_recovery_bp(int32_t cur_viab_bp, uint8_t eco_id, uint8_t pol);
bool ep_eco_benchmark_ok(const EpRegistry *reg, const double eco_fulfill_ratios[EP_NUM_ECOSYSTEMS]);
uint32_t ep_eco_distinct_count(const double eco_fulfill_ratios[EP_NUM_ECOSYSTEMS]);
const char *ep_disturbance_name(uint8_t dis);
const char *ep_decay_regime_name(uint8_t dec);
const char *ep_demand_regime_name(uint8_t dem);
const char *ep_rule_name(uint8_t rule);

#endif
