#ifndef IRIAI_SCENARIOS_H
#define IRIAI_SCENARIOS_H

#include <stdint.h>

#define IRIAI_NUM_DISRUPTIONS 10
#define IRIAI_NUM_FUEL_REGIMES 9
#define IRIAI_NUM_REGEN_REGIMES 5
#define IRIAI_NUM_CAPACITIES 4
#define IRIAI_NUM_RULES 6
#define IRIAI_NUM_POLICIES 9
#define IRIAI_TOTAL_SCENARIOS 97200
#define IRIAI_NUM_TICKS 630
#define IRIAI_CYCLE_TICKS 210
#define IRIAI_PEAK_TICKS 120

typedef struct {
    int id;
    uint8_t disruption;
    uint8_t fuel_regime;
    uint8_t regen_regime;
    uint8_t capacity;
    uint8_t rule;
    uint8_t policy;
    int is_placebo;
    uint8_t replicate;
    uint64_t base_seed;
} IriaiScenarioSpec;

IriaiScenarioSpec iriai_decode_scenario(int id);
int iriai_small_grid(IriaiScenarioSpec* out, int max_n);
int iriai_sentinel_cells(IriaiScenarioSpec* out, int max_n);
const char* iriai_policy_name(int pol);

#endif
