#ifndef KL_STAGES_H
#define KL_STAGES_H

#include <stdint.h>

#define KL_NUM_STAGES 165

typedef struct {
    int stage_id;
    char code[8];
    char group;
    const char *description;
    int manifest_entries;
    uint64_t checksum;
} kl_stage_info_t;

void kl_run_stages(kl_stage_info_t *stages, int *total_manifest_entries);

#endif
