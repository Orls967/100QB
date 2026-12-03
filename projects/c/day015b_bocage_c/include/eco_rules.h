#ifndef BC_ECO_RULES_H
#define BC_ECO_RULES_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t service_bonus_u;
    int32_t bloom_pen_bp;
    int32_t reloc_shift_bp;
    int32_t gap_factor_bp;
    uint32_t signature;
} BcEcoRuleEffect;

BcEcoRuleEffect bc_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t phen_id,
                                  uint8_t pol_id, int32_t raw_offer_u);
bool bc_verify_all_20_eco_rules(uint16_t *distinct_count);

#endif
