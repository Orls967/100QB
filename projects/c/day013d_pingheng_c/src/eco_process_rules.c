#include "grid_extensions.h"
#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static double eval_role_dispatch_score(const PhRegistry *reg, int eco_id, const PhPolicySpec *ps) {
    double sum_auth = 0.0;
    double sum_cap_mult = 0.0;
    for (int r = 0; r < PH_ROLES_PER_FAMILY; ++r) {
        int rid = eco_id * PH_ROLES_PER_FAMILY + r;
        const PhRole *rl = &reg->roles[rid];
        sum_auth += (double)rl->auth_level;
        sum_cap_mult += (double)rl->cap_mult_bps / 10000.0;
    }
    double avg_auth = sum_auth / (double)PH_ROLES_PER_FAMILY;
    double avg_mult = sum_cap_mult / (double)PH_ROLES_PER_FAMILY;
    return ph_clamp_f64((avg_auth / 5.0) * 0.45 + avg_mult * 0.40 + 0.15 * ps->interconnector_coord,
                        0.20, 1.25);
}

static void process_thermal_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhPolicySpec *ps,
                                double *util, double *loss, double *curt, double *em) {
    double cap_derate = 1.0;
    if (dp->id == 3 && (er->id == 0 || er->id == 3)) cap_derate = 0.88; /* HeatWave cooling water derating */
    if (dp->id == 6) cap_derate = 0.78;                                  /* FuelScarcity */
    double merit_pen = (ps->emission_enforce > 0.1 && er->emission_gco2_kwh > mr->emission_cap_gco2)
                           ? (0.28 * ps->emission_enforce)
                           : 0.0;
    *util = ph_clamp_f64((0.82 * cap_derate - merit_pen + 0.10 * ps->reserve_margin) * 100.0, 15.0, 98.0);
    *loss = (double)er->line_loss_bps / 100.0 * (1.0 + 0.15 * (dp->outage_mult - 1.0));
    *curt = merit_pen * 100.0;
    *em = (double)er->emission_gco2_kwh * (1.0 - 0.12 * ps->emission_enforce);
}

static void process_hydro_geo_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                  const PhPolicySpec *ps,
                                  double *util, double *loss, double *curt, double *em) {
    double hydro_f = (er->id == 7) ? 0.96 : dp->hydro_mult; /* Geothermal immune to drought */
    *util = ph_clamp_f64((0.86 * hydro_f + 0.08 * ps->reserve_margin) * 100.0, 20.0, 99.0);
    *loss = (double)er->line_loss_bps / 100.0;
    *curt = (er->id == 4) ? ((1.0 - hydro_f) * 35.0) : 2.5;
    *em = (double)er->emission_gco2_kwh;
}

static void process_vre_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                            const PhMixRegime *mr, const PhPolicySpec *ps,
                            double *util, double *loss, double *curt, double *em) {
    double weather_f = dp->vre_mult;
    if (dp->id == 3 && er->id == 13) weather_f *= 1.06; /* SolarFloating evaporative cooling bonus */
    if (dp->id == 4 && (er->id == 14 || er->id == 15)) weather_f *= 0.68; /* Wind storm cut-out */
    double base_curt = ((double)er->curtailment_sens_bps / 10000.0) *
                       ((double)mr->variability_bps / 2200.0) * (1.0 - 0.48 * ps->storage_boost);
    base_curt = ph_clamp_f64(base_curt, 0.02, 0.45);
    *util = ph_clamp_f64((0.76 * weather_f * (1.0 - base_curt)) * 100.0, 12.0, 95.0);
    *loss = (double)er->line_loss_bps / 100.0 + base_curt * 15.0;
    *curt = base_curt * 100.0;
    *em = (double)er->emission_gco2_kwh;
}

static void process_storage_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhPolicySpec *ps,
                                double *util, double *loss, double *curt, double *em) {
    double vre_arb = (double)mr->vre_share_pct / 100.0;
    double rte_loss = (er->id == 19) ? 42.0 : ((er->id == 23) ? 11.0 : 18.0); /* H2 vs Flywheel vs BESS */
    *util = ph_clamp_f64((0.68 + 0.22 * vre_arb + 0.18 * ps->storage_boost) * 100.0 *
                         (1.0 - 0.15 * dp->cyber_noise), 25.0, 97.0);
    *loss = rte_loss * (1.0 - 0.12 * ps->storage_boost);
    *curt = 1.5;
    *em = (double)er->emission_gco2_kwh * 0.85;
}

static void process_flex_heavy_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhPolicySpec *ps,
                                   double *util, double *loss, double *curt, double *em) {
    double dr_flex = (er->category == ECO_CAT_FLEX_LOAD) ? (0.18 + 0.35 * ps->dr_peak_shave) : (0.08 + 0.18 * ps->dr_peak_shave);
    *util = ph_clamp_f64((0.84 - dr_flex * 0.25) * dp->demand_mult * 100.0, 35.0, 99.0);
    *loss = (double)er->line_loss_bps / 100.0;
    *curt = dr_flex * 100.0;
    *em = (double)er->emission_gco2_kwh;
}

static void process_grid_infra_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhPolicySpec *ps,
                                   double *util, double *loss, double *curt, double *em) {
    double cap_health = dp->line_cap_mult * (1.0 + 0.20 * ps->interconnector_coord);
    *util = ph_clamp_f64(82.0 * cap_health * (1.0 - 0.12 * ps->nodal_relief), 30.0, 99.0);
    *loss = (double)er->line_loss_bps / 100.0 * (dp->demand_mult * dp->demand_mult);
    *curt = (1.0 - ph_clamp_f64(cap_health, 0.3, 1.0)) * 28.0;
    *em = (double)er->emission_gco2_kwh;
}

static void process_market_gov_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhPolicySpec *ps,
                                   double *util, double *loss, double *curt, double *em) {
    double cyber_pen = dp->cyber_noise * (er->id == 71 ? 0.15 : 0.45);
    *util = ph_clamp_f64((91.0 - cyber_pen * 40.0 + 4.0 * ps->contract_hedge + 3.0 * ps->nodal_relief), 40.0, 99.5);
    *loss = (double)er->line_loss_bps / 100.0;
    *curt = cyber_pen * 18.0;
    *em = (double)er->emission_gco2_kwh;
}

static void process_fuel_supply_eco(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                    const PhPolicySpec *ps,
                                    double *util, double *loss, double *curt, double *em) {
    double bottleneck = (dp->id == 6 || dp->id == 7) ? 0.72 : 1.0;
    *util = ph_clamp_f64(80.0 * bottleneck * (1.0 + 0.12 * ps->contract_hedge), 25.0, 98.0);
    *loss = (double)er->line_loss_bps / 100.0 * dp->fuel_mult * 0.6;
    *curt = (1.0 - bottleneck) * 25.0;
    *em = (double)er->emission_gco2_kwh;
}

void ph_eco_evaluate_process(const PhRegistry *reg, const PhModelTables *mt,
                             const PhScenarioBatch *batch, int eco_id, int d, int m, int p,
                             PhEcoProcessReport *out) {
    memset(out, 0, sizeof(*out));
    if (eco_id < 0 || eco_id >= PH_NUM_ECOSYSTEMS) return;

    const PhEcoRule *er = &reg->ecosystems[eco_id];
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    out->eco_id = eco_id;
    double util = 0.0, loss = 0.0, curt = 0.0, em = 0.0;

    switch (er->category) {
        case ECO_CAT_THERMAL:
            process_thermal_eco(er, dp, mr, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_HYDRO_GEO:
            process_hydro_geo_eco(er, dp, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_VRE:
            process_vre_eco(er, dp, mr, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_STORAGE:
            process_storage_eco(er, dp, mr, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_FLEX_LOAD:
        case ECO_CAT_HEAVY_LOAD:
            process_flex_heavy_eco(er, dp, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_GRID_INFRA:
            process_grid_infra_eco(er, dp, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_FUEL_SUPPLY:
            process_fuel_supply_eco(er, dp, ps, &util, &loss, &curt, &em);
            break;
        case ECO_CAT_MARKET_SYS:
        case ECO_CAT_GOVERNANCE:
        default:
            process_market_gov_eco(er, dp, ps, &util, &loss, &curt, &em);
            break;
    }

    PhEcoSubsystemMetrics sub;
    if (eco_id <= 25) {
        ph_eval_subsystem_a_gen_storage(er, dp, mr, ps, &sub);
    } else if (eco_id <= 50) {
        ph_eval_subsystem_b_grid_market(er, dp, mr, ps, &sub);
    } else {
        ph_eval_subsystem_c_loads_gov(er, dp, mr, ps, &sub);
    }

    double sum_cap = 0.0;
    for (int k = 0; k < PH_ENTITIES_PER_ECO; ++k) {
        sum_cap += (double)reg->entities[eco_id * PH_ENTITIES_PER_ECO + k].capacity_mw;
    }

    out->supply_utilization_pct = ph_clamp_f64(util * 0.70 + sub.reliability_factor * 30.0, 10.0, 99.5);
    out->effective_loss_pct = loss + (sub.auxiliary_loss_mw / (sum_cap > 1.0 ? sum_cap : 1.0)) * 100.0;
    out->curtailment_or_deferral_pct = curt;
    out->inertia_contrib_mw_s = sum_cap * ((double)er->freq_inertia_bps / 10000.0) * 4.5;
    out->emission_intensity_actual = em;
    out->role_dispatch_score = eval_role_dispatch_score(reg, eco_id, ps) * sub.compliance_score;

    double actual_deliv_pct = (batch && batch->eco_offered[eco_id] > 0.0)
                                  ? (batch->eco_delivered[eco_id] / batch->eco_offered[eco_id] * 100.0)
                                  : util;
    out->benchmark_gap_pct = actual_deliv_pct - er->benchmark_delivered_pct;
    out->benchmark_met = (fabs(out->benchmark_gap_pct) <= 35.0) ? 1 : 0;
}

void ph_eco_evaluate_all_75(const PhRegistry *reg, const PhModelTables *mt,
                            const PhScenarioBatch *batch, int d, int m, int p,
                            PhEcoProcessReport out_reports[PH_NUM_ECOSYSTEMS]) {
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        ph_eco_evaluate_process(reg, mt, batch, e, d, m, p, &out_reports[e]);
    }
}
