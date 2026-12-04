#include "eco_rules.h"
#include "rng.h"
#include <math.h>

typedef struct {
    cr_dist_kind_t kind;
    double param_a;
    double param_b;
    double base_travel_hr;
    double handoff_cap_factor;
    double locker_pickup_hr;
    double relay_penalty_mult;
} eco_spec_row_t;

static const eco_spec_row_t ECO_TABLE[CR_NUM_ECOSYSTEMS] = {
    {CR_DIST_POISSON,       6.50, 0.00, 1.60, 1.15, 1.20, 0.90}, /* E00_UrbanHubs */
    {CR_DIST_LOGNORMAL,     1.45, 0.38, 4.40, 0.78, 2.50, 1.28}, /* E01_RuralRoutes */
    {CR_DIST_DISCRETE,      2.00, 9.00, 5.10, 0.72, 3.20, 1.42}, /* E02_IslandLinks */
    {CR_DIST_BETA_DISCRETE, 3.40, 1.90, 1.95, 0.92, 2.10, 1.05}, /* E03_ParcelLockers */
    {CR_DIST_POISSON,       7.80, 0.00, 1.45, 1.22, 1.10, 0.88}, /* E04_MetroSortCenters */
    {CR_DIST_LOGNORMAL,     1.10, 0.30, 2.65, 0.96, 1.65, 1.02}, /* E05_SuburbanSpokes */
    {CR_DIST_DISCRETE,      1.80, 7.50, 3.10, 1.04, 1.80, 1.08}, /* E06_RegionalDepots */
    {CR_DIST_BETA_DISCRETE, 2.90, 2.20, 2.80, 0.88, 1.95, 1.15}, /* E07_RelayStations */
    {CR_DIST_POISSON,       5.10, 0.00, 3.85, 0.94, 2.20, 1.18}, /* E08_NightLinehaul */
    {CR_DIST_LOGNORMAL,     1.60, 0.42, 4.95, 0.74, 3.00, 1.38}, /* E09_CoastalFerries */
    {CR_DIST_DISCRETE,      2.40, 10.5, 5.40, 0.68, 3.40, 1.45}, /* E10_HighlandCouriers */
    {CR_DIST_BETA_DISCRETE, 3.80, 1.60, 1.75, 1.12, 1.40, 0.92}, /* E11_CrossDockBays */
    {CR_DIST_POISSON,       4.60, 0.00, 2.15, 0.98, 1.55, 1.00}, /* E12_DropOffCounters */
    {CR_DIST_BETA_DISCRETE, 4.10, 1.50, 1.65, 1.08, 1.35, 0.95}, /* E13_SmartLockers */
    {CR_DIST_POISSON,       8.40, 0.00, 2.30, 1.18, 1.70, 0.96}, /* E14_BulkConsolidators */
    {CR_DIST_DISCRETE,      1.50, 5.50, 2.05, 1.06, 1.45, 0.98}, /* E15_ExpressRelays */
    {CR_DIST_BETA_DISCRETE, 2.40, 2.80, 2.95, 0.84, 2.30, 1.20}, /* E16_OverflowBuffers */
    {CR_DIST_LOGNORMAL,     1.25, 0.34, 3.20, 0.90, 2.05, 1.12}, /* E17_LastMileVans */
    {CR_DIST_POISSON,       5.90, 0.00, 1.50, 1.02, 1.25, 0.94}, /* E18_BikeMessengers */
    {CR_DIST_BETA_DISCRETE, 3.10, 2.10, 2.45, 0.86, 2.15, 1.10}, /* E19_PostalBoxes */
    {CR_DIST_LOGNORMAL,     1.35, 0.36, 3.55, 0.82, 2.40, 1.22}, /* E20_TransitCorridors */
    {CR_DIST_DISCRETE,      2.10, 8.00, 2.75, 0.95, 1.90, 1.06}, /* E21_ScheduleBoards */
    {CR_DIST_LOGNORMAL,     1.50, 0.40, 4.10, 0.76, 2.75, 1.32}, /* E22_BackupSpokes */
    {CR_DIST_POISSON,       6.10, 0.00, 1.85, 1.10, 1.30, 0.91}, /* E23_HandoffScanners */
    {CR_DIST_BETA_DISCRETE, 4.30, 1.40, 1.55, 1.16, 1.15, 0.87}, /* E24_PriorityChutes */
    {CR_DIST_POISSON,       9.10, 0.00, 2.55, 0.80, 2.60, 1.26}, /* E25_SurgeSortLines */
    {CR_DIST_LOGNORMAL,     1.72, 0.46, 5.80, 0.66, 3.60, 1.52}, /* E26_RemoteAirstrips */
    {CR_DIST_DISCRETE,      2.60, 11.0, 5.25, 0.70, 3.30, 1.40}, /* E27_VillageAgents */
    {CR_DIST_BETA_DISCRETE, 2.70, 2.50, 2.60, 0.89, 2.25, 1.14}, /* E28_ReturnLockers */
    {CR_DIST_POISSON,       5.40, 0.00, 2.00, 1.05, 1.50, 0.97}  /* E29_LedgerCheckpoints */
};

void cr_eco_rules_init(cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS]) {
    for (int32_t e = 0; e < CR_NUM_ECOSYSTEMS; ++e) {
        rules[e].eco_idx = e;
        rules[e].dist_kind = ECO_TABLE[e].kind;
        rules[e].param_a = ECO_TABLE[e].param_a;
        rules[e].param_b = ECO_TABLE[e].param_b;
        rules[e].base_travel_hr = ECO_TABLE[e].base_travel_hr;
        rules[e].handoff_cap_factor = ECO_TABLE[e].handoff_cap_factor;
        rules[e].locker_pickup_hr = ECO_TABLE[e].locker_pickup_hr;
        rules[e].relay_penalty_mult = ECO_TABLE[e].relay_penalty_mult;
    }
}

double cr_eco_sample_metric(const cr_eco_rule_t *rule, uint64_t seed) {
    cr_rng_t rng;
    cr_rng_seed(&rng, seed ^ (uint64_t)(rule->eco_idx + 1) * 0x9e3779b97f4a7c15ULL);
    if (rule->dist_kind == CR_DIST_POISSON) {
        return (double)cr_rng_poisson(&rng, rule->param_a);
    } else if (rule->dist_kind == CR_DIST_LOGNORMAL) {
        return cr_rng_lognormal(&rng, rule->param_a, rule->param_b);
    } else if (rule->dist_kind == CR_DIST_DISCRETE) {
        static const double p[4] = {0.25, 0.35, 0.25, 0.15};
        static const double vals[4] = {2.0, 4.0, 6.0, 9.0};
        int32_t idx = cr_rng_discrete(&rng, p, 4);
        return vals[idx] * (rule->param_b / 9.0);
    } else {
        double occ = cr_rng_beta(&rng, rule->param_a, rule->param_b);
        static const double p[4] = {0.35, 0.35, 0.20, 0.10};
        static const double t_pick[4] = {1.0, 3.0, 6.0, 12.0};
        int32_t idx = cr_rng_discrete(&rng, p, 4);
        return occ * 10.0 + t_pick[idx];
    }
}

int cr_eco_benchmark_control(const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                             double out_ontime_pct[CR_NUM_ECOSYSTEMS],
                             int *out_distinct_count) {
    for (int32_t e = 0; e < CR_NUM_ECOSYSTEMS; ++e) {
        const cr_eco_rule_t *r = &rules[e];
        int32_t ontime = 0;
        int32_t total = 240;
        for (int32_t k = 0; k < total; ++k) {
            uint64_t s = 0x10000000ULL + (uint64_t)e * 1000ULL + (uint64_t)k;
            double m = cr_eco_sample_metric(r, s);
            double transit = r->base_travel_hr + 0.35 * m;
            double relay_wait = (transit > 4.5 * r->handoff_cap_factor) ? 2.5 * r->relay_penalty_mult : 0.6;
            double total_hr = transit + relay_wait + 0.25 * r->locker_pickup_hr;
            if (total_hr <= 5.8 * r->handoff_cap_factor + 0.6) ontime++;
        }
        out_ontime_pct[e] = 100.0 * (double)ontime / (double)total;
    }
    int distinct = 0;
    for (int32_t i = 0; i < CR_NUM_ECOSYSTEMS; ++i) {
        int uniq = 1;
        for (int32_t j = 0; j < i; ++j) {
            if (fabs(out_ontime_pct[i] - out_ontime_pct[j]) < 0.05) {
                uniq = 0;
                break;
            }
        }
        if (uniq) distinct++;
    }
    if (out_distinct_count) *out_distinct_count = distinct;
    return distinct >= 20;
}
