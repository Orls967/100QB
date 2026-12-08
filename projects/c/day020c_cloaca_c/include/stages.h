#ifndef CLOACA_STAGES_H
#define CLOACA_STAGES_H

#include "registry.h"

typedef struct {
    char stage_id[8];
    char group[40];
    char title[72];
    char artifact[48];
    char status[16];
} cl_stage_entry_t;

void cl_build_all_stages(cl_stage_entry_t out[CL_NUM_STAGES]);

#endif
