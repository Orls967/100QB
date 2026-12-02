#ifndef PINGHENG_H
#define PINGHENG_H

#include <stddef.h>
#include <stdint.h>

#define PH_PROJECT_ID "day013d_pingheng_c"
#define PH_PROJECT_TITLE "Pingheng: Federasi Pertukaran Energi dan Kapasitas Jaringan Listrik Sintetis"
#define PH_SYNTHETIC_DISCLAIMER \
    "100% synthetic Pingheng power grid & energy exchange model. Not real-world grid data or operational planning."

#define PH_SPEC_LOCK_HASH "2d1c3abd3775bc11"

#define PH_NUM_ENTITIES 2700
#define PH_NUM_ECOSYSTEMS 75
#define PH_ENTITIES_PER_ECO 36
#define PH_ROLES_PER_FAMILY 12
#define PH_NUM_ROLES (PH_NUM_ECOSYSTEMS * PH_ROLES_PER_FAMILY) /* 900 */

#define PH_NUM_PAIRS ((uint64_t)PH_NUM_ENTITIES * (uint64_t)(PH_NUM_ENTITIES - 1)) /* 7,287,300 */
#define PH_BITMAP_BITS ((uint64_t)PH_NUM_ENTITIES * (uint64_t)PH_NUM_ENTITIES)     /* 7,290,000 */
#define PH_BITMAP_WORDS ((PH_BITMAP_BITS + 63ULL) / 64ULL)                         /* 113,907 */

#define PH_NUM_STEPS 1620
#define PH_NUM_DISRUPTIONS 10
#define PH_NUM_MIX 25
#define PH_NUM_FUEL 5
#define PH_NUM_CAP 5
#define PH_NUM_CONTRACT 5
#define PH_NUM_POLICIES 9
#define PH_NUM_SCENARIOS \
    (PH_NUM_DISRUPTIONS * PH_NUM_MIX * PH_NUM_FUEL * PH_NUM_CAP * PH_NUM_CONTRACT * PH_NUM_POLICIES) /* 281,250 */

#define PH_NUM_STAGES 429
#define PH_NUM_CRITERIA 60
#define PH_NUM_SVGS 24600
#define PH_NUM_SAMPLES 30
#define PH_SMALL_LIMIT 225

#define PH_SE_FLOOR_REL 1e-9
#define PH_NONDEG_FLOOR_REL 0.005
#define PH_DEFAULT_SEED 0x50494E4748454E47ULL

static inline uint64_t ph_popcount64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return (uint64_t)__builtin_popcountll(x);
#else
    uint64_t c = 0;
    while (x) {
        x &= (x - 1ULL);
        c++;
    }
    return c;
#endif
}

static inline int64_t ph_clamp_i64(int64_t v, int64_t lo, int64_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline double ph_clamp_f64(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

#endif /* PINGHENG_H */
