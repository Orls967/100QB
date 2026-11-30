#ifndef DAY011E_ECO_FIXTURES_60_H
#define DAY011E_ECO_FIXTURES_60_H

#include "config.h"
#include <stdint.h>

typedef struct {
    int eco_id;
    const char *regime;
    int32_t offered;
    int32_t noise_ppm;
    int32_t avail_cap;
    int32_t direct_align_bp;
    int64_t expected_reused;
    int64_t expected_recovered;
    int64_t expected_rejected;
    int64_t expected_lost;
    int64_t expected_stored;
} EcoHandFixture;

extern const EcoHandFixture ECO_HAND_FIXTURES_60[NUM_ECOSYSTEMS * 3];

int verify_explicit_60_fixtures(void);

#endif
