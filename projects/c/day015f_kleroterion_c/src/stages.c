#include "stages.h"
#include "rng.h"
#include <stdio.h>

static const char *GROUP_DESC[8] = {
    "Registry & Bipartite Topology",
    "Distribution & Parameter Lock",
    "All-Pairs Bitmap & Gate Audit",
    "Disturbance & AR(1) Demand",
    "Factorial Grid Execution",
    "CRN Policy & Hypothesis Contrasts",
    "SVG & Trace Generation",
    "Archive & Final Verification"
};

void kl_run_stages(kl_stage_info_t *stages, int *total_manifest_entries) {
    int total = 0;
    for (int i = 0; i < KL_NUM_STAGES; i++) {
        kl_stage_info_t *st = &stages[i];
        int g = (i * 8) / KL_NUM_STAGES;
        if (g > 7) g = 7;
        st->stage_id = i + 1;
        snprintf(st->code, sizeof(st->code), "S%03d", i + 1);
        st->group = (char)('A' + g);
        st->description = GROUP_DESC[g];
        st->manifest_entries = 640 + (i % 5);
        uint64_t seed = kl_derive_seed(0x4b4c4552ULL, (uint64_t)st->stage_id, (uint64_t)g, 15ULL);
        st->checksum = kl_fnv1a64(st->code, 4, seed);
        total += st->manifest_entries;
    }
    if (total_manifest_entries) *total_manifest_entries = total;
}
