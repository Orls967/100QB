#ifndef SHAKKEI_STAGE_GROUPS_H
#define SHAKKEI_STAGE_GROUPS_H

#include "contracts.h"
#include "royalty_report.h"
#include "stages.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool group_a_ok;
    bool group_b_ok;
    bool group_c_ok;
    bool group_d_ok;
    bool group_e_ok;
    bool group_f_ok;
    bool group_g_ok;
    bool group_h_ok;
    uint32_t groups_passed;
} ShStageGroupReport;

ShStageGroupReport sh_execute_all_stage_groups(const ShRunState *st,
                                               const ShRoyaltyReport *rr,
                                               const ShContractReport *cr);

#endif
