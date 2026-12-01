#ifndef SY_HERITAGE_BUFFERS_H
#define SY_HERITAGE_BUFFERS_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_HERITAGE_ECOS 10U

typedef struct {
    uint16_t eco_id;
    const char *name;
    double reverence_score;
    double queue_absorb_ratio;
    bool buffer_strained;
} SyHeritageSiteStat;

typedef struct {
    SyHeritageSiteStat sites[SY_HERITAGE_ECOS];
    double mean_reverence_score;
    double mean_queue_absorb;
    uint32_t strained_count;
} SyHeritageBufferReport;

void sy_analyze_heritage_buffers(const SyRegistry *reg,
                                 const SyEcoAgg *eco_agg,
                                 const SyAnalyticsSummary *ana,
                                 SyHeritageBufferReport *out);

bool sy_verify_heritage_buffer_invariants(const SyHeritageBufferReport *rep);

#endif /* SY_HERITAGE_BUFFERS_H */
