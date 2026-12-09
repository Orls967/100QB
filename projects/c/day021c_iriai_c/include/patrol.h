#ifndef IRIAI_PATROL_H
#define IRIAI_PATROL_H

#include "forest.h"
#include <stdint.h>

typedef struct {
    int tick;
    uint8_t disruption;
    uint8_t capacity;
    uint8_t policy;
    int placebo_zero;
    int is_peak_season;
    int64_t free_slots_before;
    int64_t poached_wood;
} IriaiPatrolIn;

typedef struct {
    int64_t opened_slots;
    int64_t patrol_used;
    int64_t no_show_idle_lost;
    int64_t offseason_idle_lost;
    int64_t patrol_wait_inc;
    int64_t recovery_score;
} IriaiPatrolOut;

IriaiPatrolOut iriai_patrol_and_replant_plots(const IriaiPatrolIn* in, const IriaiForestState* st);

#endif
