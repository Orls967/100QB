#ifndef PH_GRID_EXTENSIONS_H
#define PH_GRID_EXTENSIONS_H

#include "model.h"
#include "pingheng.h"
#include "registry.h"
#include "scenarios.h"

typedef struct {
    int islands_formed;
    int tripped_lines;
    int cascade_rounds;
    double unserved_mw;
    double max_island_imbalance_mw;
    double restoration_hours;
    double resilience_index;
} PhCascadeResult;

typedef struct {
    double fcr_activated_mw;
    double afrr_energy_mwh;
    double mfrr_reserve_mw;
    double nadir_hz;
    double zenith_hz;
    double steady_state_dev_hz;
    double settling_time_sec;
    double agc_compliance_pct;
} PhAncillaryFreqResult;

typedef struct {
    double capex_total_musd;
    double annual_congestion_savings_musd;
    double annual_loss_savings_musd;
    double benefit_cost_ratio;
    double hvdc_breakeven_km;
    double recommended_ntc_add_mw;
    int corridors_expanded;
} PhTransmissionPlan;

typedef struct {
    double gas_linepack_mwh;
    double lng_sendout_mwh_hr;
    double lng_boiloff_loss_pct;
    double coal_stockpile_days;
    double biofuel_blend_pct;
    double fuel_adequacy_score;
    int bottleneck_flag;
} PhFuelChainResult;

typedef struct {
    double vpp_aggregated_mw;
    double vpp_peak_shave_mwh;
    double pem_efficiency_pct;
    double pem_stack_degrad_bps;
    double ammonia_output_tons;
    double prosumer_self_cons_pct;
} PhHydrogenDerVppResult;

typedef struct {
    double ets_clearing_price_usd;
    double banked_allowances_kt;
    double msr_intake_kt;
    double cfe_24x7_match_pct;
    double scope2_residual_gco2;
    double clean_spark_spread;
    double clean_dark_spread;
} PhCarbonGooResult;

typedef struct {
    double lvrt_compliance_pct;
    double thd_voltage_pct;
    double feeder_min_voltage_pu;
    double feeder_max_voltage_pu;
    double ami_interval_completeness;
    int metering_discrepancies;
    int grid_code_passed;
} PhGridCodeMeterResult;

typedef struct {
    double var95_unserved;
    double cvar95_unserved;
    double var99_congestion;
    double cvar99_congestion;
    double worst_disruption_score;
    int worst_disruption_id;
    double mix_tail_sensitivity;
} PhStressDiagResult;

void ph_contingency_cascade_sim(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int k, int p, int init_outage_bus,
                                PhCascadeResult *out);
void ph_ancillary_frequency_sim(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int p, double step_disturbance_mw,
                                PhAncillaryFreqResult *out);
void ph_transmission_expansion_plan(const PhRegistry *reg, const PhModelTables *mt,
                                    int m, int k, int p, PhTransmissionPlan *out);
void ph_fuel_supply_chain_eval(const PhRegistry *reg, const PhModelTables *mt,
                               int d, int f, int p, PhFuelChainResult *out);
void ph_hydrogen_der_vpp_eval(const PhRegistry *reg, const PhModelTables *mt,
                              int d, int m, int p, PhHydrogenDerVppResult *out);
void ph_carbon_goo_market_eval(const PhRegistry *reg, const PhModelTables *mt,
                               int m, int f, int p, PhCarbonGooResult *out);
void ph_grid_code_metering_eval(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int k, uint64_t seed,
                                PhGridCodeMeterResult *out);
void ph_stress_diagnostics_eval(const PhModelTables *mt, const PhScenarioBatch *batch,
                                PhStressDiagResult *out);

typedef struct {
    double reservoir_soc_pct;
    double spillway_mwh;
    double pumped_arbitrage_mwh;
    double eco_flow_compliance_pct;
    double water_value_usd_mwh;
} PhHydroCascadeResult;

typedef struct {
    double bess_soh_pct;
    double cycle_degrad_bps;
    double thermal_margin_c;
    double flywheel_eff_pct;
    double caes_pressure_bar;
} PhBessLifecycleResult;

typedef struct {
    double mtdc_transfer_mw;
    double fbmc_ram_utilization_pct;
    double converter_loss_mw;
    double loop_flow_mitigated_mw;
    double cross_border_welfare_musd;
} PhHvdcFbmcResult;

typedef struct {
    double cbl_baseline_mwh;
    double dr_curtailed_mwh;
    double rebound_energy_mwh;
    double hvac_thermal_drift_c;
    double dr_auction_clearing_usd;
} PhDrAuctionResult;

void ph_hydro_cascade_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                           PhHydroCascadeResult *out);
void ph_bess_lifecycle_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                            PhBessLifecycleResult *out);
void ph_hvdc_fbmc_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                       PhHvdcFbmcResult *out);
void ph_dr_auction_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int p,
                        PhDrAuctionResult *out);

typedef struct {
    int cranking_paths_ok;
    double sync_angle_deg;
    double cold_load_inrush_mw;
    double total_restore_hours;
} PhBlackStartResult;

typedef struct {
    double congestion_rent_musd;
    double ftr_payout_musd;
    double ftr_scale_factor;
    double virtual_bid_conv_pct;
} PhNodalFtrResult;

typedef struct {
    double heatwave_thermal_derate_pct;
    double line_sag_limit_pct;
    double storm_trip_prob;
    double drought_head_loss_pct;
} PhWeatherDerateResult;

typedef struct {
    double public_dc_util_pct;
    double depot_smart_mwh;
    double v2g_reg_revenue_kusd;
    double fleet_avg_soc_pct;
} PhEvV2gFleetResult;

typedef struct {
    double eaf_flicker_pst;
    double smelter_curtail_mw;
    double cement_fuel_switch_pct;
    double ammonia_h2_mwh;
} PhIndustrialElecResult;

typedef struct {
    double top_oil_temp_c;
    double hotspot_temp_c;
    double insulation_lol_pct;
    double breaker_margin_ka;
} PhXfmrAgingResult;

typedef struct {
    double hhi_index;
    double rsi_min;
    double lerner_index;
    int pivotal_supplier_flag;
} PhMarketMonitorResult;

void ph_blackstart_restoration_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                                    PhBlackStartResult *out);
void ph_nodal_congestion_ftr_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p,
                                  PhNodalFtrResult *out);
void ph_weather_extremes_derate_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m,
                                     PhWeatherDerateResult *out);
void ph_ev_v2g_fleet_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                          PhEvV2gFleetResult *out);
void ph_industrial_electrification_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m,
                                        int p, PhIndustrialElecResult *out);
void ph_substation_xfmr_aging_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k,
                                   PhXfmrAgingResult *out);
void ph_market_monitoring_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int p,
                               PhMarketMonitorResult *out);

typedef struct {
    double lp_total_cost_musd;
    double shadow_emission_usd_t;
    double marginal_unit_cost;
    int binding_corridors;
} PhMeritLpResult;

typedef struct {
    double copt_lolp;
    double copt_eens_mwh;
    double effective_load_carrying_mw;
    double reserve_margin_pct;
} PhProbAdequacyResult;

typedef struct {
    double min_bus_v_pu;
    double max_bus_v_pu;
    double total_q_shunt_mvar;
    double active_loss_reduction_pct;
} PhReactiveOpfResult;

typedef struct {
    double pmu_observability_pct;
    double scada_attack_surface;
    double encrypted_latency_ms;
    double cyber_resilience_score;
} PhCyberResilienceResult;

typedef struct {
    double dp_optimal_profit_kusd;
    double terminal_soc_pct;
    double total_throughput_mwh;
    double arbitrage_efficiency;
} PhDpArbitrageResult;

typedef struct {
    double system_inertia_sec;
    double nadir_freq_hz;
    double rocof_hz_per_sec;
    double total_line_loss_pct;
    double hv_congestion_pct;
    double black_start_readiness;
    double cyber_telemetry_integrity;
} PhGridPhysicsMetrics;

typedef struct {
    double clearing_price_mwh;
    double ppa_hedge_coverage;
    double capacity_reserve_margin;
    double carbon_price_effect;
    double goo_green_share;
    double fuel_index_level;
    double merit_order_spread;
} PhMarketMetrics;

typedef struct {
    double total_storage_mwh;
    double roundtrip_eff_avg;
    double v2g_available_mw;
    double h2_electrolyzer_load_mw;
    double dr_shave_potential_mw;
    double thermal_shift_mwh;
} PhStorageFlexMetrics;

typedef struct {
    double h2_produced_kg;
    double h2_cavern_soc_pct;
    double v2g_dispatched_mwh;
    double district_heat_served_mwh;
    double heat_pump_cop_avg;
    double industrial_dr_curtailed_mwh;
    double desalination_shifted_mwh;
    double sector_flex_score;
} PhSectorCouplingResult;

typedef struct {
    double lole_hours_per_yr;
    double eens_mwh;
    double lolp;
    double cascade_depth_avg;
    double xfmr_hotspot_temp_c;
    double maintenance_backlog_pct;
    double adequacy_index;
} PhReliabilityResult;

typedef struct {
    double lmp_energy_comp;
    double lmp_congestion_comp;
    double lmp_loss_comp;
    double ftr_adequacy_ratio;
    double cfd_settlement_net;
    double capacity_clearing_kw_yr;
    double carbon_auction_revenue;
    double goo_matched_mwh;
} PhMarketSettlementResult;

void ph_grid_physics_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                          PhGridPhysicsMetrics *out);
double ph_compute_nodal_lmp(double base_cost, double congestion_shadow, double loss_factor,
                            double nodal_relief);
void ph_market_dispatch_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int c,
                             int p, PhMarketMetrics *out);
void ph_storage_flex_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                          PhStorageFlexMetrics *out);
void ph_sector_coupling_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                             PhSectorCouplingResult *out);
void ph_network_reliability_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k,
                                 int p, uint64_t seed, PhReliabilityResult *out);
void ph_market_settlement_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f,
                               int c, int p, PhMarketSettlementResult *out);

double ph_curtailment_redispatch_cost(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p);
double ph_sync_inertia_floor_check(const PhRegistry *reg, const PhModelTables *mt, int m, int p);
double ph_dist_feeder_hosting_cap(const PhRegistry *reg, const PhModelTables *mt, int m, int k);
double ph_cross_border_balancing_net(const PhRegistry *reg, const PhModelTables *mt, int d, int p);
double ph_capacity_adequacy_target(const PhRegistry *reg, const PhModelTables *mt, int d, int p);

typedef struct {
    int checks_passed;
    int checks_total;
    double mean_lmp_spread;
    double mean_nadir_hz;
    double mean_bess_soh;
    double mean_adequacy_pct;
} PhDomainBenchSummary;

typedef struct {
    int role_matrix_ok;
    int upscale_ratios_ok;
    double min_upscale_ratio;
    double inter_eco_transfer_density;
} PhFederationAuditSummary;

void ph_domain_bench_suite_run(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, PhDomainBenchSummary *out);
void ph_grid_federation_audit_run(const PhRegistry *reg, const PhModelTables *mt,
                                  const PhScenarioBatch *batch, PhFederationAuditSummary *out);

double ph_solar_perez_array_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m);
double ph_wind_jensen_wake_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m);
double ph_nuclear_smr_loadfollow_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p);
double ph_heatpump_district_loop_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p);

double ph_grid_inertia_rocof_control(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p);
double ph_wholesale_ppa_cfd_clearing(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int c, int p);
double ph_substation_protection_relays(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p);

void ph_merit_order_lp_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int p,
                            PhMeritLpResult *out);
void ph_probabilistic_adequacy_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                                    PhProbAdequacyResult *out);
void ph_reactive_voltage_opf_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p,
                                  PhReactiveOpfResult *out);
void ph_grid_cyber_resilience_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                                   PhCyberResilienceResult *out);
void ph_dp_storage_arbitrage_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                                  PhDpArbitrageResult *out);



typedef struct {
    int eco_id;
    double supply_utilization_pct;
    double effective_loss_pct;
    double curtailment_or_deferral_pct;
    double inertia_contrib_mw_s;
    double emission_intensity_actual;
    double benchmark_gap_pct;
    double role_dispatch_score;
    int benchmark_met;
} PhEcoProcessReport;

void ph_eco_evaluate_process(const PhRegistry *reg, const PhModelTables *mt,
                             const PhScenarioBatch *batch, int eco_id, int d, int m, int p,
                             PhEcoProcessReport *out);

void ph_eco_evaluate_all_75(const PhRegistry *reg, const PhModelTables *mt,
                            const PhScenarioBatch *batch, int d, int m, int p,
                            PhEcoProcessReport out_reports[PH_NUM_ECOSYSTEMS]);



typedef struct {
    double net_output_mw;
    double auxiliary_loss_mw;
    double thermal_or_rte_eff;
    double ramp_headroom_mw;
    double reliability_factor;
    double compliance_score;
} PhEcoSubsystemMetrics;

void ph_eval_subsystem_a_gen_storage(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                     const PhMixRegime *mr, const PhPolicySpec *ps,
                                     PhEcoSubsystemMetrics *out);

void ph_eval_subsystem_b_grid_market(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                     const PhMixRegime *mr, const PhPolicySpec *ps,
                                     PhEcoSubsystemMetrics *out);

void ph_eval_subsystem_c_loads_gov(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhMixRegime *mr, const PhPolicySpec *ps,
                                   PhEcoSubsystemMetrics *out);



typedef struct {
    int policy_id;
    int disruption_id;
    double delivered_gain_vs_p0;
    double congestion_reduction;
    double emission_abatement_tco2;
    double macc_usd_per_tco2;
    double consumer_surplus_idx;
    double producer_surplus_idx;
    double social_welfare_idx;
    int pareto_efficient;
} PhPolicyMatrixCell;

typedef struct {
    PhPolicyMatrixCell cells[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS];
    int best_overall_policy;
    double best_welfare_score;
    double macc_curve_slope;
} PhPolicyMatrixReport;

void ph_policy_matrix_evaluate(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, PhPolicyMatrixReport *out);



typedef struct {
    double bus_angles_rad[PH_NUM_ECOSYSTEMS];
    double bus_injections_mw[PH_NUM_ECOSYSTEMS];
    double max_line_loading_pct;
    double n1_contingency_margin_pct;
    double ptdf_max_sensitivity;
    double hvdc_transfer_mw;
    double reactive_voltage_idx;
    int solver_iters;
    int converged;
} PhDcOpfResult;

void ph_dc_opf_solve(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                     PhDcOpfResult *out);
double ph_dc_opf_n1_screen(const PhRegistry *reg, const PhDcOpfResult *base, int outaged_eco);



typedef struct {
    double solar_cf_mean;
    double wind_cf_mean;
    double marine_cf_mean;
    double hydro_inflow_index;
    double forecast_mape_pct;
    double net_load_ramp_max_mw;
    double reserve_sizing_3sigma_mw;
} PhRenewableStats;

void ph_renewable_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, uint64_t seed,
                       PhRenewableStats *out);
double ph_renewable_weibull_power(double wind_ms, double cut_in, double rated, double cut_out);



typedef struct {
    double total_commitment_cost;
    double startup_cost_total;
    double spinning_reserve_mw;
    double non_spinning_reserve_mw;
    double ramp_violations;
    double min_up_down_binding_pct;
    double hydro_thermal_coord_idx;
    int committed_units;
} PhScucResult;

void ph_scuc_solve(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int p,
                   PhScucResult *out);
double ph_scuc_merit_stack(const PhRegistry *reg, int f, double target_mw);



typedef struct {
    int ufls_stages_triggered;
    double shed_load_mw;
    double rocof_trip_margin;
    double black_start_path_hours;
    double scada_chi2_residual;
    double pmu_state_est_rmse;
    int bad_data_flags;
} PhProtectionCyberResult;

void ph_protection_cyber_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                              uint64_t seed, PhProtectionCyberResult *out);


#endif /* PH_GRID_EXTENSIONS_H */
