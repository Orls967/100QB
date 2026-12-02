#ifndef PH_MODEL_H
#define PH_MODEL_H

#include "pingheng.h"
#include "registry.h"

typedef struct {
    int id;
    char name[32];
    double demand_mult;
    double vre_mult;
    double hydro_mult;
    double line_cap_mult;
    double fuel_mult;
    double cyber_noise;
    double outage_mult;
} PhDisruptionProfile;

typedef struct {
    int id;
    char name[24];
    int32_t vre_share_pct;
    int32_t inertia_floor_bps;
    int32_t emission_cap_gco2;
    int32_t variability_bps;
} PhMixRegime;

typedef struct {
    int id;
    char name[24];
    int32_t fuel_cost_bps;
    double price_vol;
} PhFuelRegime;

typedef struct {
    int id;
    char name[24];
    double cap_mult;
    int32_t loss_relief_bps;
} PhGridCapRegime;

typedef struct {
    int id;
    char name[24];
    double price_dampener;
    int32_t firmness_bps;
    int32_t reject_strict_bps;
    int32_t queue_bonus_bps;
} PhContractRule;

typedef struct {
    int id;
    char name[32];
    double nodal_relief;
    double contract_hedge;
    double storage_boost;
    double dr_peak_shave;
    double emission_enforce;
    double reserve_margin;
    double interconnector_coord;
} PhPolicySpec;

typedef struct {
    PhDisruptionProfile disruptions[PH_NUM_DISRUPTIONS];
    PhMixRegime mixes[PH_NUM_MIX];
    PhFuelRegime fuels[PH_NUM_FUEL];
    PhGridCapRegime caps[PH_NUM_CAP];
    PhContractRule contracts[PH_NUM_CONTRACT];
    PhPolicySpec policies[PH_NUM_POLICIES];
} PhModelTables;

void ph_model_tables_init(PhModelTables *mt);
void ph_model_decode_scenario(int32_t scenario_id, int *d, int *m, int *f, int *k, int *c, int *p);
int32_t ph_model_encode_scenario(int d, int m, int f, int k, int c, int p);
double ph_model_simulate_1620_steps(const PhModelTables *mt, int d, int m, int f, int k, int c, int p,
                                    double *out_peak_congestion, double *out_freq_dev_hz,
                                    double *out_peak_load_ratio, double *out_price_var);

#endif /* PH_MODEL_H */
