#ifndef XIETONG_ECO_RULES_H
#define XIETONG_ECO_RULES_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t sir_bonus_bp;
    int32_t guard_delta_bp;
    int32_t atten_delta_bp;
    int32_t cap_delta_u;
    int32_t share_delta_bp;
    int32_t special_score_bp;
} XtEcoRuleOutcome;

XtEcoRuleOutcome xt_eval_eco_domain_rule(uint16_t eco_id, uint8_t svc_class, uint8_t zone_match,
                                         int32_t sir_eff_bp, int32_t power_eff_bp, uint8_t policy_id);
bool xt_verify_all_20_eco_rules(uint16_t *distinct_count);

#endif
