#include "pingheng_io.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"
#include "grid_extensions.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int64_t count;
    double sum_delivered_ratio;
    double sum_curtailment;
    double sum_unserved;
    double sum_congestion;
    double sum_emission;
    double sum_cost;
    double sum_stability;
    int64_t sum_offered_mwh;
    int64_t sum_delivered_mwh;
} BucketAgg;

typedef struct {
    int eco_count;
    double mean_util_pct;
    double mean_loss_pct;
    double total_inertia_mw_s;
    double mean_role_score;
} CategoryRollup;

static void bucket_add(BucketAgg *b, const PhScenarioRow *r) {
    b->count++;
    b->sum_delivered_ratio += r->delivered_ratio;
    b->sum_curtailment += r->curtailment_ratio;
    b->sum_unserved += r->unserved_ratio;
    b->sum_congestion += r->congestion_idx;
    b->sum_emission += r->emission_intensity;
    b->sum_cost += r->unit_dispatch_cost;
    b->sum_stability += r->stability_score;
    b->sum_offered_mwh += r->offered_mwh;
    b->sum_delivered_mwh += r->delivered_mwh;
}

static void write_bucket_array(FILE *fp, const char *key, const BucketAgg *arr, int n,
                               const char *prefix) {
    fprintf(fp, "  \"%s\": [\n", key);
    for (int i = 0; i < n; ++i) {
        double c = (arr[i].count > 0) ? (double)arr[i].count : 1.0;
        fprintf(fp,
                "    {\"id\": \"%s%02d\", \"count\": %lld, \"delivered_ratio\": %.5f, "
                "\"curtailment_ratio\": %.5f, \"unserved_ratio\": %.5f, \"congestion_idx\": %.4f, "
                "\"emission_intensity\": %.2f, \"unit_cost\": %.2f, \"stability\": %.5f}%s\n",
                prefix, i, (long long)arr[i].count,
                arr[i].sum_delivered_ratio / c, arr[i].sum_curtailment / c,
                arr[i].sum_unserved / c, arr[i].sum_congestion / c,
                arr[i].sum_emission / c, arr[i].sum_cost / c,
                arr[i].sum_stability / c, (i + 1 < n) ? "," : "");
    }
    fprintf(fp, "  ]");
}

static void compute_category_rollups(const PhRegistry *reg,
                                     const PhEcoProcessReport eco_rep[PH_NUM_ECOSYSTEMS],
                                     CategoryRollup rollups[10]) {
    memset(rollups, 0, sizeof(CategoryRollup) * 10);
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        int cat = (int)reg->ecosystems[e].category;
        if (cat < 0 || cat >= 10) continue;
        rollups[cat].eco_count++;
        rollups[cat].mean_util_pct += eco_rep[e].supply_utilization_pct;
        rollups[cat].mean_loss_pct += eco_rep[e].effective_loss_pct;
        rollups[cat].total_inertia_mw_s += eco_rep[e].inertia_contrib_mw_s;
        rollups[cat].mean_role_score += eco_rep[e].role_dispatch_score;
    }
    for (int c = 0; c < 10; ++c) {
        if (rollups[c].eco_count > 0) {
            double d = (double)rollups[c].eco_count;
            rollups[c].mean_util_pct /= d;
            rollups[c].mean_loss_pct /= d;
            rollups[c].mean_role_score /= d;
        }
    }
}

int ph_telemetry_write_reports(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, const PhAuditBundle *bundle,
                               const char *out_dir) {
    PhDcOpfResult opf;
    ph_dc_opf_solve(reg, mt, 1, 10, 2, 0, &opf);
    double n1_max = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        double v = ph_dc_opf_n1_screen(reg, &opf, e);
        if (v > n1_max) n1_max = v;
    }

    PhScucResult scuc;
    ph_scuc_solve(reg, mt, 1, 10, 2, 0, &scuc);
    double merit_cost = ph_scuc_merit_stack(reg, 2, 18000.0);

    PhRenewableStats ren;
    ph_renewable_eval(reg, mt, 1, 18, PH_DEFAULT_SEED, &ren);

    PhProtectionCyberResult prot;
    ph_protection_cyber_eval(reg, mt, 8, 12, 0, PH_DEFAULT_SEED, &prot);

    PhMarketSettlementResult mkt;
    ph_market_settlement_eval(reg, mt, 1, 10, 2, 1, 1, &mkt);

    PhSectorCouplingResult sec;
    ph_sector_coupling_eval(reg, mt, 0, 20, 3, &sec);

    PhReliabilityResult rel;
    ph_network_reliability_eval(reg, mt, 2, 12, 1, 6, PH_DEFAULT_SEED, &rel);

    PhCascadeResult cas;
    ph_contingency_cascade_sim(reg, mt, 5, 12, 1, 7, 29, &cas);

    PhAncillaryFreqResult anc;
    ph_ancillary_frequency_sim(reg, mt, 1, 18, 3, 1200.0, &anc);

    PhTransmissionPlan txp;
    ph_transmission_expansion_plan(reg, mt, 20, 1, 7, &txp);

    PhFuelChainResult fc;
    ph_fuel_supply_chain_eval(reg, mt, 6, 3, 2, &fc);

    PhHydrogenDerVppResult hdv;
    ph_hydrogen_der_vpp_eval(reg, mt, 0, 20, 3, &hdv);

    PhCarbonGooResult cgm;
    ph_carbon_goo_market_eval(reg, mt, 18, 2, 5, &cgm);

    PhGridCodeMeterResult gcm;
    ph_grid_code_metering_eval(reg, mt, 4, 15, 2, PH_DEFAULT_SEED, &gcm);

    PhStressDiagResult sdg;
    ph_stress_diagnostics_eval(mt, batch, &sdg);

    PhHydroCascadeResult hyd;
    ph_hydro_cascade_eval(reg, mt, 2, 12, 6, &hyd);

    PhBessLifecycleResult bess;
    ph_bess_lifecycle_eval(reg, mt, 3, 20, 3, &bess);

    PhHvdcFbmcResult hvdc;
    ph_hvdc_fbmc_eval(reg, mt, 5, 18, 2, 7, &hvdc);

    PhDrAuctionResult dra;
    ph_dr_auction_eval(reg, mt, 1, 2, 4, &dra);

    PhBlackStartResult bsr;
    ph_blackstart_restoration_eval(reg, mt, 5, 6, &bsr);

    PhNodalFtrResult nfr;
    ph_nodal_congestion_ftr_eval(reg, mt, 1, 2, 1, &nfr);

    PhWeatherDerateResult wdr;
    ph_weather_extremes_derate_eval(reg, mt, 3, 18, &wdr);

    PhEvV2gFleetResult evr;
    ph_ev_v2g_fleet_eval(reg, mt, 1, 3, &evr);

    PhIndustrialElecResult indr;
    ph_industrial_electrification_eval(reg, mt, 1, 20, 4, &indr);

    PhXfmrAgingResult xfr;
    ph_substation_xfmr_aging_eval(reg, mt, 3, 1, &xfr);

    PhMarketMonitorResult mmr;
    ph_market_monitoring_eval(reg, mt, 1, 2, 2, &mmr);

    PhMeritLpResult mlp;
    ph_merit_order_lp_eval(reg, mt, 1, 12, 2, 5, &mlp);

    PhProbAdequacyResult paq;
    ph_probabilistic_adequacy_eval(reg, mt, 2, 14, 6, &paq);

    PhReactiveOpfResult ropf;
    ph_reactive_voltage_opf_eval(reg, mt, 1, 1, 1, &ropf);

    PhCyberResilienceResult cyr;
    ph_grid_cyber_resilience_eval(reg, mt, 8, 7, &cyr);

    PhDpArbitrageResult dpa;
    ph_dp_storage_arbitrage_eval(reg, mt, 0, 20, 3, &dpa);

    double curt_redis = ph_curtailment_redispatch_cost(reg, mt, 0, 20, 3);
    double inertia_marg = ph_sync_inertia_floor_check(reg, mt, 20, 3);
    double host_cap = ph_dist_feeder_hosting_cap(reg, mt, 18, 2);
    double cb_net = ph_cross_border_balancing_net(reg, mt, 5, 7);
    double adeq_tgt = ph_capacity_adequacy_target(reg, mt, 2, 6);

    PhDomainBenchSummary dbs;
    ph_domain_bench_suite_run(reg, mt, batch, &dbs);

    PhFederationAuditSummary fas;
    ph_grid_federation_audit_run(reg, mt, batch, &fas);

    PhEcoProcessReport eco_rep[PH_NUM_ECOSYSTEMS];
    ph_eco_evaluate_all_75(reg, mt, batch, 0, 10, 0, eco_rep);
    CategoryRollup rollups[10];
    compute_category_rollups(reg, eco_rep, rollups);

    PhPolicyMatrixReport pol_mat;
    ph_policy_matrix_evaluate(reg, mt, batch, &pol_mat);

    char path[512];
    snprintf(path, sizeof(path), "%s/telemetry_summary.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"project\": \"%s\",\n", PH_PROJECT_ID);
    fprintf(fp, "  \"scenarios_evaluated\": %d,\n", batch->count);
    fprintf(fp, "  \"dc_opf\": {\"converged\": %s, \"iters\": %d, \"max_line_loading_pct\": %.2f, \"n1_max_flow_mw\": %.2f, \"ptdf_max\": %.4f, \"qv_idx\": %.4f},\n",
            opf.converged ? "true" : "false", opf.solver_iters, opf.max_line_loading_pct,
            n1_max, opf.ptdf_max_sensitivity, opf.reactive_voltage_idx);
    fprintf(fp, "  \"scuc\": {\"committed_units\": %d, \"commit_cost\": %.2f, \"startup_cost\": %.2f, \"merit_stack_cost\": %.2f, \"spin_res_mw\": %.2f, \"ramp_viol\": %.3f},\n",
            scuc.committed_units, scuc.total_commitment_cost, scuc.startup_cost_total,
            merit_cost, scuc.spinning_reserve_mw, scuc.ramp_violations);
    fprintf(fp, "  \"renewables\": {\"solar_cf\": %.4f, \"wind_cf\": %.4f, \"marine_cf\": %.4f, \"forecast_mape_pct\": %.2f, \"reserve_3sigma_mw\": %.2f},\n",
            ren.solar_cf_mean, ren.wind_cf_mean, ren.marine_cf_mean,
            ren.forecast_mape_pct, ren.reserve_sizing_3sigma_mw);
    fprintf(fp, "  \"protection_cyber\": {\"ufls_stages\": %d, \"shed_mw\": %.2f, \"rocof_margin\": %.4f, \"chi2\": %.2f, \"bad_data_flags\": %d},\n",
            prot.ufls_stages_triggered, prot.shed_load_mw, prot.rocof_trip_margin,
            prot.scada_chi2_residual, prot.bad_data_flags);
    fprintf(fp, "  \"market_settlement\": {\"lmp_energy\": %.2f, \"lmp_cong\": %.2f, \"lmp_loss\": %.2f, \"ftr_adequacy\": %.4f, \"cfd_net\": %.2f, \"goo_mwh\": %.2f},\n",
            mkt.lmp_energy_comp, mkt.lmp_congestion_comp, mkt.lmp_loss_comp,
            mkt.ftr_adequacy_ratio, mkt.cfd_settlement_net, mkt.goo_matched_mwh);
    fprintf(fp, "  \"sector_coupling\": {\"h2_kg\": %.2f, \"h2_soc_pct\": %.2f, \"v2g_mwh\": %.2f, \"hp_cop\": %.2f, \"flex_score\": %.4f},\n",
            sec.h2_produced_kg, sec.h2_cavern_soc_pct, sec.v2g_dispatched_mwh,
            sec.heat_pump_cop_avg, sec.sector_flex_score);
    fprintf(fp, "  \"reliability\": {\"lole_hr\": %.2f, \"eens_mwh\": %.2f, \"lolp\": %.4f, \"cascade_depth\": %.3f, \"xfmr_hotspot_c\": %.2f},\n",
            rel.lole_hours_per_yr, rel.eens_mwh, rel.lolp, rel.cascade_depth_avg, rel.xfmr_hotspot_temp_c);
    fprintf(fp, "  \"cascades\": {\"islands\": %d, \"tripped_lines\": %d, \"resilience\": %.4f},\n",
            cas.islands_formed, cas.tripped_lines, cas.resilience_index);
    fprintf(fp, "  \"ancillary\": {\"fcr_mw\": %.2f, \"nadir_hz\": %.3f, \"settling_s\": %.1f},\n",
            anc.fcr_activated_mw, anc.nadir_hz, anc.settling_time_sec);
    fprintf(fp, "  \"tx_expansion\": {\"capex_musd\": %.2f, \"bcr\": %.3f, \"corridors\": %d},\n",
            txp.capex_total_musd, txp.benefit_cost_ratio, txp.corridors_expanded);
    fprintf(fp, "  \"fuel_chain\": {\"linepack_mwh\": %.1f, \"coal_days\": %.1f, \"adequacy\": %.4f},\n",
            fc.gas_linepack_mwh, fc.coal_stockpile_days, fc.fuel_adequacy_score);
    fprintf(fp, "  \"h2_vpp\": {\"vpp_mw\": %.1f, \"pem_eff_pct\": %.2f, \"ammonia_t\": %.1f},\n",
            hdv.vpp_aggregated_mw, hdv.pem_efficiency_pct, hdv.ammonia_output_tons);
    fprintf(fp, "  \"carbon_goo\": {\"ets_usd\": %.2f, \"cfe_24x7_pct\": %.2f, \"clean_spark\": %.2f},\n",
            cgm.ets_clearing_price_usd, cgm.cfe_24x7_match_pct, cgm.clean_spark_spread);
    fprintf(fp, "  \"grid_code\": {\"lvrt_pct\": %.2f, \"thd_pct\": %.2f, \"vmin_pu\": %.3f},\n",
            gcm.lvrt_compliance_pct, gcm.thd_voltage_pct, gcm.feeder_min_voltage_pu);
    fprintf(fp, "  \"stress_tail\": {\"var95_unserved\": %.5f, \"cvar95_unserved\": %.5f, \"worst_d\": %d},\n",
            sdg.var95_unserved, sdg.cvar95_unserved, sdg.worst_disruption_id);
    fprintf(fp, "  \"hydro_cascade\": {\"soc_pct\": %.2f, \"pump_mwh\": %.1f, \"water_val\": %.2f},\n",
            hyd.reservoir_soc_pct, hyd.pumped_arbitrage_mwh, hyd.water_value_usd_mwh);
    fprintf(fp, "  \"bess_lifecycle\": {\"soh_pct\": %.3f, \"thermal_margin_c\": %.2f, \"caes_bar\": %.1f},\n",
            bess.bess_soh_pct, bess.thermal_margin_c, bess.caes_pressure_bar);
    fprintf(fp, "  \"hvdc_fbmc\": {\"mtdc_mw\": %.1f, \"ram_util_pct\": %.2f, \"welfare_musd\": %.2f},\n",
            hvdc.mtdc_transfer_mw, hvdc.fbmc_ram_utilization_pct, hvdc.cross_border_welfare_musd);
    fprintf(fp, "  \"dr_auction\": {\"curtailed_mwh\": %.1f, \"rebound_mwh\": %.1f, \"clear_usd\": %.2f},\n",
            dra.dr_curtailed_mwh, dra.rebound_energy_mwh, dra.dr_auction_clearing_usd);
    fprintf(fp, "  \"blackstart\": {\"paths_ok\": %d, \"restore_hr\": %.2f},\n", bsr.cranking_paths_ok, bsr.total_restore_hours);
    fprintf(fp, "  \"nodal_ftr\": {\"rent_musd\": %.3f, \"scale\": %.4f},\n", nfr.congestion_rent_musd, nfr.ftr_scale_factor);
    fprintf(fp, "  \"weather_derate\": {\"heat_pct\": %.2f, \"sag_pct\": %.2f},\n", wdr.heatwave_thermal_derate_pct, wdr.line_sag_limit_pct);
    fprintf(fp, "  \"ev_fleet\": {\"v2g_kusd\": %.2f, \"soc_pct\": %.2f},\n", evr.v2g_reg_revenue_kusd, evr.fleet_avg_soc_pct);
    fprintf(fp, "  \"industrial\": {\"eaf_pst\": %.3f, \"ammonia_mwh\": %.1f},\n", indr.eaf_flicker_pst, indr.ammonia_h2_mwh);
    fprintf(fp, "  \"xfmr_aging\": {\"hotspot_c\": %.2f, \"lol_pct\": %.4f},\n", xfr.hotspot_temp_c, xfr.insulation_lol_pct);
    fprintf(fp, "  \"market_monitor\": {\"hhi\": %.1f, \"rsi_min\": %.3f, \"lerner\": %.4f},\n", mmr.hhi_index, mmr.rsi_min, mmr.lerner_index);
    fprintf(fp, "  \"merit_lp\": {\"cost_musd\": %.3f, \"shadow_em\": %.2f, \"lambda\": %.2f},\n", mlp.lp_total_cost_musd, mlp.shadow_emission_usd_t, mlp.marginal_unit_cost);
    fprintf(fp, "  \"copt_adequacy\": {\"lolp\": %.4f, \"eens_mwh\": %.1f, \"elcc_mw\": %.1f},\n", paq.copt_lolp, paq.copt_eens_mwh, paq.effective_load_carrying_mw);
    fprintf(fp, "  \"reactive_opf\": {\"vmin\": %.3f, \"vmax\": %.3f, \"q_mvar\": %.1f},\n", ropf.min_bus_v_pu, ropf.max_bus_v_pu, ropf.total_q_shunt_mvar);
    fprintf(fp, "  \"cyber_resilience\": {\"pmu_obs_pct\": %.2f, \"score\": %.4f},\n", cyr.pmu_observability_pct, cyr.cyber_resilience_score);
    fprintf(fp, "  \"dp_arbitrage\": {\"profit_kusd\": %.2f, \"throughput_mwh\": %.1f},\n", dpa.dp_optimal_profit_kusd, dpa.total_throughput_mwh);
    fprintf(fp, "  \"grid_margins\": {\"curt_redis_kusd\": %.2f, \"inertia_margin_s\": %.3f, \"hosting_pct\": %.1f, \"cb_net_mwh\": %.1f, \"adeq_margin_pct\": %.2f},\n",
            curt_redis, inertia_marg, host_cap, cb_net, adeq_tgt);
    fprintf(fp, "  \"domain_bench\": {\"passed\": %d, \"total\": %d, \"mean_nadir_hz\": %.3f, \"mean_bess_soh\": %.2f},\n",
            dbs.checks_passed, dbs.checks_total, dbs.mean_nadir_hz, dbs.mean_bess_soh);
    fprintf(fp, "  \"federation_audit\": {\"role_matrix_ok\": %s, \"upscale_ok\": %s, \"min_ratio\": %.3f, \"density\": %.4f},\n",
            fas.role_matrix_ok ? "true" : "false", fas.upscale_ratios_ok ? "true" : "false",
            fas.min_upscale_ratio, fas.inter_eco_transfer_density);
    fprintf(fp, "  \"policy_matrix\": {\"best_policy\": %d, \"best_welfare\": %.3f, \"macc_slope\": %.3f},\n",
            pol_mat.best_overall_policy, pol_mat.best_welfare_score, pol_mat.macc_curve_slope);
    fprintf(fp, "  \"category_rollups\": [\n");
    for (int c = 0; c < 10; ++c) {
        fprintf(fp, "    {\"cat\": \"%s\", \"ecos\": %d, \"util_pct\": %.2f, \"loss_pct\": %.2f, \"inertia_mws\": %.1f, \"role_score\": %.3f}%s\n",
                ph_eco_category_name((PhEcoCategory)c), rollups[c].eco_count,
                rollups[c].mean_util_pct, rollups[c].mean_loss_pct,
                rollups[c].total_inertia_mw_s, rollups[c].mean_role_score,
                (c < 9) ? "," : "");
    }
    fprintf(fp, "  ],\n");
    fprintf(fp, "  \"emission_rank_corr\": %.4f\n", bundle->emission_rank_corr);
    fprintf(fp, "}\n");
    fclose(fp);

    BucketAgg by_d[PH_NUM_DISRUPTIONS] = {{0}};
    BucketAgg by_m[PH_NUM_MIX] = {{0}};
    BucketAgg by_f[PH_NUM_FUEL] = {{0}};
    BucketAgg by_k[PH_NUM_CAP] = {{0}};
    BucketAgg by_c[PH_NUM_CONTRACT] = {{0}};
    BucketAgg by_p[PH_NUM_POLICIES] = {{0}};

    for (int32_t i = 0; i < batch->count; ++i) {
        const PhScenarioRow *r = &batch->rows[i];
        bucket_add(&by_d[r->d], r);
        bucket_add(&by_m[r->m], r);
        bucket_add(&by_f[r->f], r);
        bucket_add(&by_k[r->k], r);
        bucket_add(&by_c[r->c], r);
        bucket_add(&by_p[r->p], r);
    }

    snprintf(path, sizeof(path), "%s/telemetry_breakdowns.json", out_dir);
    fp = fopen(path, "w");
    if (!fp) return 0;
    fprintf(fp, "{\n");
    write_bucket_array(fp, "by_disruption", by_d, PH_NUM_DISRUPTIONS, "D");
    fprintf(fp, ",\n");
    write_bucket_array(fp, "by_mix", by_m, PH_NUM_MIX, "M");
    fprintf(fp, ",\n");
    write_bucket_array(fp, "by_fuel", by_f, PH_NUM_FUEL, "F");
    fprintf(fp, ",\n");
    write_bucket_array(fp, "by_capacity", by_k, PH_NUM_CAP, "K");
    fprintf(fp, ",\n");
    write_bucket_array(fp, "by_contract", by_c, PH_NUM_CONTRACT, "C");
    fprintf(fp, ",\n");
    write_bucket_array(fp, "by_policy", by_p, PH_NUM_POLICIES, "P");
    fprintf(fp, "\n}\n");
    fclose(fp);
    return 1;
}
