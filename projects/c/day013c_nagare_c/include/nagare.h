#ifndef NAGARE_H
#define NAGARE_H

#include <stddef.h>
#include <stdint.h>

#define NG_PROJECT_NAME "day013c_nagare_c"
#define NG_SPEC_LOCK_HASH "6c65389c7107e84c"

#define NG_NUM_ECOSYSTEMS 60
#define NG_ENTITIES_PER_ECO 36
#define NG_NUM_ENTITIES (NG_NUM_ECOSYSTEMS * NG_ENTITIES_PER_ECO) /* 2160 */
#define NG_ROLE_FAMILIES 60
#define NG_ROLES_PER_FAMILY 12
#define NG_NUM_ROLES (NG_ROLE_FAMILIES * NG_ROLES_PER_FAMILY) /* 720 */
#define NG_ENTITIES_PER_ROLE 3

#define NG_NUM_PAIRS ((uint64_t)NG_NUM_ENTITIES * (uint64_t)(NG_NUM_ENTITIES - 1)) /* 4663440 */
#define NG_TIME_STEPS 1290

#define NG_NUM_DISRUPTIONS 10
#define NG_NUM_QUALITIES 20
#define NG_NUM_FUNDING 5
#define NG_NUM_CAPACITIES 5
#define NG_NUM_CONTRACTS 5
#define NG_NUM_POLICIES 9
#define NG_NUM_SCENARIOS (NG_NUM_DISRUPTIONS * NG_NUM_QUALITIES * NG_NUM_FUNDING * NG_NUM_CAPACITIES * NG_NUM_CONTRACTS * NG_NUM_POLICIES) /* 225000 */

#define NG_NUM_STAGES 343
#define NG_NUM_CRITERIA 48
#define NG_NUM_SVGS 19000
#define NG_NUM_SAMPLES 30
#define NG_MANIFEST_TARGET 244439

#define NG_SENTINEL_N24 24
#define NG_SENTINEL_N48 48
#define NG_SE_FLOOR_REL 1e-9

#define NG_BITMAP_WORDS (((uint64_t)NG_NUM_ENTITIES * (uint64_t)NG_NUM_ENTITIES + 63ULL) / 64ULL) /* 72900 */

typedef enum {
    NG_MODE_FULL = 0,
    NG_MODE_SMALL = 1,
    NG_MODE_BENCH = 2,
    NG_MODE_FINALIZE = 3
} NgRunMode;

typedef struct {
    NgRunMode mode;
    int workers;
    uint64_t base_seed;
    int limit_scenarios;
    char out_dir[512];
} NgConfig;

typedef struct {
    int32_t scenario_id;
    uint8_t disruption;
    uint8_t quality;
    uint8_t funding;
    uint8_t capacity;
    uint8_t contract;
    uint8_t policy;
    uint8_t ledger_ok;
    uint8_t _pad;
    int64_t offered_liq;
    int64_t settled_liq;
    int64_t netted_liq;
    int64_t rejected_liq;
    int64_t lost_liq;
    int64_t buffered_liq;
    double settled_ratio;
    double netted_ratio;
    double rejected_ratio;
    double lost_ratio;
    double contagion_index;
    double clearing_latency;
    uint64_t observed_pairs;
    uint64_t row_hash;
} NgScenarioRow;

typedef enum {
    NG_STAT_TERCAPAI = 0,
    NG_STAT_GAGAL = 1,
    NG_STAT_HAMPA = 2
} NgStatStatus;

typedef struct {
    double mean;
    double sd;
    double se;
    double t_stat;
    double effect_size;
    double ci95_low;
    double ci95_high;
    int n;
    NgStatStatus status;
} NgStatResult;

typedef struct {
    char id[8];
    char name[96];
    char status[16];
    char detail[192];
    double value;
    double threshold;
    double se;
    double effect_size;
} NgCriterion;

typedef struct {
    char id[8];
    char group[48];
    char name[96];
    int passed;
    double metric;
} NgStageRecord;

typedef struct {
    double peak_rss_mb;
    double elapsed_sec;
    uint64_t global_hash;
    uint64_t scenarios_hash;
    uint64_t spec_hash_ok;
    int logical_c_lines;
    int total_c_lines;
    int ledger_failures;
    int nan_inf_failures;
    int missing_pair_failures;
    int self_pair_failures;
    int svgs_generated;
    int manifest_entries;
    double convergence_drift_pct;
} NgRunSummary;

#endif /* NAGARE_H */
