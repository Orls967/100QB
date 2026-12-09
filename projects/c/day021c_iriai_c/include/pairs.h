#ifndef IRIAI_PAIRS_H
#define IRIAI_PAIRS_H

#include "registry.h"
#include <stdint.h>

#define IRIAI_BITMAP_WORDS ((IRIAI_NUM_ENTITIES * IRIAI_NUM_ENTITIES + 63) / 64)

typedef struct {
    uint64_t bitmap[IRIAI_BITMAP_WORDS];
    int64_t route_counts[6];
} IriaiWorkerScratch;

typedef struct {
    int64_t expected_pairs;
    int64_t observed_pairs;
    int64_t missing_pairs;
    int64_t self_pairs;
    int64_t harvest_routes;
    int64_t patrol_routes;
    int64_t no_route_count;
    double coupling_score;
} IriaiPairAudit;

IriaiPairAudit iriai_evaluate_all_pairs(
    const IriaiRegistry* reg,
    IriaiWorkerScratch* ws,
    uint64_t scenario_id,
    double depletion_ratio,
    int hole_i,
    int hole_j
);

#endif
