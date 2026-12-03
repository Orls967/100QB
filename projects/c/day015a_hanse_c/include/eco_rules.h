#ifndef HS_ECO_RULES_H
#define HS_ECO_RULES_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t slot_bonus_u;
    int32_t draft_pen_bp;
    int32_t divert_shift_bp;
    int32_t wait_factor_bp;
    uint32_t signature;
} HsEcoRuleEffect;

HsEcoRuleEffect hs_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t tide_id,
                                  uint8_t pol_id, int32_t raw_offer_u);
bool hs_verify_all_20_eco_rules(uint16_t *distinct_count);

#endif
