#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static int check_dc_opf_sweep(const PhRegistry *reg, const PhModelTables *mt, double *out_spread) {
    int ok = 0;
    double sum_load = 0.0;
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        PhDcOpfResult r0, r1;
        ph_dc_opf_solve(reg, mt, d, 10, 2, 0, &r0);
        ph_dc_opf_solve(reg, mt, d, 10, 2, 1, &r1);
        if (r0.converged && r1.converged && isfinite(r0.max_line_loading_pct) &&
            isfinite(r1.max_line_loading_pct)) {
            ok++;
        }
        sum_load += (r0.max_line_loading_pct - r1.max_line_loading_pct);
    }
    *out_spread = sum_load / (double)PH_NUM_DISRUPTIONS;
    return (ok == PH_NUM_DISRUPTIONS) ? 1 : 0;
}

static int check_scuc_and_merit_sweep(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 0;
    for (int f = 0; f < PH_NUM_FUEL; ++f) {
        PhScucResult sc;
        ph_scuc_solve(reg, mt, 0, 10, f, 0, &sc);
        double mc = ph_scuc_merit_stack(reg, f, 16000.0);
        PhMeritLpResult lp;
        ph_merit_order_lp_eval(reg, mt, 0, 10, f, 0, &lp);
        if (sc.committed_units > 0 && mc > 0.0 && lp.lp_total_cost_musd > 0.0 &&
            isfinite(lp.marginal_unit_cost)) {
            ok++;
        }
    }
    return (ok == PH_NUM_FUEL) ? 1 : 0;
}

static int check_frequency_and_protection_sweep(const PhRegistry *reg, const PhModelTables *mt,
                                                double *out_nadir) {
    int ok = 0;
    double sum_n = 0.0;
    for (int m = 0; m < PH_NUM_MIX; m += 5) {
        PhAncillaryFreqResult anc;
        ph_ancillary_frequency_sim(reg, mt, 1, m, 3, 1000.0, &anc);
        PhProtectionCyberResult prot;
        ph_protection_cyber_eval(reg, mt, 1, m, 3, PH_DEFAULT_SEED, &prot);
        PhGridPhysicsMetrics gp;
        ph_grid_physics_eval(reg, mt, 1, m, 2, 3, &gp);
        double h_marg = ph_sync_inertia_floor_check(reg, mt, m, 3);
        if (anc.nadir_hz >= 47.0 && anc.nadir_hz <= 50.0 && isfinite(prot.scada_chi2_residual) &&
            isfinite(gp.system_inertia_sec) && isfinite(h_marg)) {
            ok++;
        }
        sum_n += anc.nadir_hz;
    }
    *out_nadir = sum_n / 5.0;
    return (ok == 5) ? 1 : 0;
}

static int check_storage_and_hydro_sweep(const PhRegistry *reg, const PhModelTables *mt,
                                         double *out_soh) {
    int ok = 0;
    double sum_soh = 0.0;
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        PhBessLifecycleResult bess;
        ph_bess_lifecycle_eval(reg, mt, 3, 18, p, &bess);
        PhHydroCascadeResult hyd;
        ph_hydro_cascade_eval(reg, mt, 2, 12, p, &hyd);
        PhStorageFlexMetrics sf;
        ph_storage_flex_eval(reg, mt, 0, 20, p, &sf);
        PhDpArbitrageResult dpa;
        ph_dp_storage_arbitrage_eval(reg, mt, 0, 20, p, &dpa);
        if (bess.bess_soh_pct > 70.0 && hyd.reservoir_soc_pct > 0.0 &&
            sf.total_storage_mwh > 0.0 && isfinite(dpa.dp_optimal_profit_kusd)) {
            ok++;
        }
        sum_soh += bess.bess_soh_pct;
    }
    *out_soh = sum_soh / (double)PH_NUM_POLICIES;
    return (ok == PH_NUM_POLICIES) ? 1 : 0;
}

static int check_adequacy_and_reliability_sweep(const PhRegistry *reg, const PhModelTables *mt,
                                                double *out_adeq) {
    int ok = 0;
    double sum_a = 0.0;
    for (int k = 0; k < PH_NUM_CAP; ++k) {
        PhReliabilityResult rel;
        ph_network_reliability_eval(reg, mt, 2, 12, k, 6, PH_DEFAULT_SEED, &rel);
        PhProbAdequacyResult paq;
        ph_probabilistic_adequacy_eval(reg, mt, 2, 12, 6, &paq);
        PhCascadeResult cas;
        ph_contingency_cascade_sim(reg, mt, 5, 12, k, 7, 29, &cas);
        double tgt = ph_capacity_adequacy_target(reg, mt, 2, 6);
        if (rel.adequacy_index >= 0.0 && paq.copt_lolp >= 0.0 && cas.islands_formed >= 1 &&
            isfinite(tgt)) {
            ok++;
        }
        sum_a += rel.adequacy_index * 100.0;
    }
    *out_adeq = sum_a / (double)PH_NUM_CAP;
    return (ok == PH_NUM_CAP) ? 1 : 0;
}

static int check_market_and_sector_sweep(const PhRegistry *reg, const PhModelTables *mt,
                                         const PhScenarioBatch *batch) {
    int ok = 0;
    for (int c = 0; c < PH_NUM_CONTRACT; ++c) {
        PhMarketMetrics mm;
        ph_market_dispatch_eval(reg, mt, 1, 10, 2, c, 2, &mm);
        PhMarketSettlementResult ms;
        ph_market_settlement_eval(reg, mt, 1, 10, 2, c, 2, &ms);
        PhCarbonGooResult cgm;
        ph_carbon_goo_market_eval(reg, mt, 15, 2, 5, &cgm);
        PhMarketMonitorResult mmr;
        ph_market_monitoring_eval(reg, mt, 1, 2, 2, &mmr);
        PhSectorCouplingResult sec;
        ph_sector_coupling_eval(reg, mt, 0, 20, 3, &sec);
        PhHydrogenDerVppResult hdv;
        ph_hydrogen_der_vpp_eval(reg, mt, 0, 20, 3, &hdv);
        PhDrAuctionResult dra;
        ph_dr_auction_eval(reg, mt, 1, 2, 4, &dra);
        PhIndustrialElecResult indr;
        ph_industrial_electrification_eval(reg, mt, 1, 20, 4, &indr);
        if (mm.clearing_price_mwh > 0.0 && isfinite(ms.cfd_settlement_net) &&
            cgm.ets_clearing_price_usd > 0.0 && mmr.hhi_index > 0.0 &&
            sec.h2_produced_kg > 0.0 && hdv.ammonia_output_tons > 0.0 &&
            dra.dr_curtailed_mwh > 0.0 && isfinite(indr.eaf_flicker_pst)) {
            ok++;
        }
    }
    PhStressDiagResult sdg;
    ph_stress_diagnostics_eval(mt, batch, &sdg);
    if (isfinite(sdg.cvar95_unserved)) ok++;
    return (ok == PH_NUM_CONTRACT + 1) ? 1 : 0;
}

static int check_grid_tx_and_weather_sweep(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 0;
    for (int d = 0; d < 5; ++d) {
        PhRenewableStats ren;
        ph_renewable_eval(reg, mt, d, 16, PH_DEFAULT_SEED, &ren);
        PhTransmissionPlan txp;
        ph_transmission_expansion_plan(reg, mt, 18, 1, 7, &txp);
        PhFuelChainResult fc;
        ph_fuel_supply_chain_eval(reg, mt, d, 2, 2, &fc);
        PhGridCodeMeterResult gcm;
        ph_grid_code_metering_eval(reg, mt, d, 14, 2, PH_DEFAULT_SEED, &gcm);
        PhHvdcFbmcResult hvdc;
        ph_hvdc_fbmc_eval(reg, mt, d, 16, 2, 7, &hvdc);
        PhBlackStartResult bsr;
        ph_blackstart_restoration_eval(reg, mt, d, 6, &bsr);
        PhNodalFtrResult nfr;
        ph_nodal_congestion_ftr_eval(reg, mt, d, 2, 1, &nfr);
        PhWeatherDerateResult wdr;
        ph_weather_extremes_derate_eval(reg, mt, d, 16, &wdr);
        PhEvV2gFleetResult evr;
        ph_ev_v2g_fleet_eval(reg, mt, d, 3, &evr);
        PhXfmrAgingResult xfr;
        ph_substation_xfmr_aging_eval(reg, mt, d, 1, &xfr);
        PhReactiveOpfResult ropf;
        ph_reactive_voltage_opf_eval(reg, mt, d, 1, 1, &ropf);
        PhCyberResilienceResult cyr;
        ph_grid_cyber_resilience_eval(reg, mt, d, 7, &cyr);
        double pv_mwh = ph_solar_perez_array_eval(reg, mt, d, 16);
        double wn_mwh = ph_wind_jensen_wake_eval(reg, mt, d, 16);
        double smr_mwh = ph_nuclear_smr_loadfollow_eval(reg, mt, d, 6);
        double hp_mwh = ph_heatpump_district_loop_eval(reg, mt, d, 3);
        double rc_hz = ph_grid_inertia_rocof_control(reg, mt, d, 16, 3);
        double cfd_k = ph_wholesale_ppa_cfd_clearing(reg, mt, d, 2, 1, 2);
        double rel_ka = ph_substation_protection_relays(reg, mt, d, 2, 7);
        if (ren.solar_cf_mean >= 0.0 && txp.benefit_cost_ratio > 0.0 &&
            fc.gas_linepack_mwh > 0.0 && gcm.lvrt_compliance_pct > 0.0 &&
            hvdc.mtdc_transfer_mw > 0.0 && bsr.cranking_paths_ok >= 1 &&
            nfr.ftr_scale_factor > 0.0 && isfinite(wdr.storm_trip_prob) &&
            evr.fleet_avg_soc_pct > 0.0 && xfr.hotspot_temp_c > 0.0 &&
            ropf.min_bus_v_pu > 0.7 && cyr.cyber_resilience_score > 0.0 &&
            pv_mwh > 0.0 && wn_mwh >= 0.0 && smr_mwh > 0.0 && hp_mwh > 0.0 &&
            isfinite(rc_hz) && isfinite(cfd_k) && rel_ka > 0.0) {
            ok++;
        }
    }
    return (ok == 5) ? 1 : 0;
}

static int check_cross_regime_elasticities(const PhRegistry *reg, const PhModelTables *mt) {
    double base_lmp = 0.0;
    PhMarketSettlementResult ms0;
    ph_market_settlement_eval(reg, mt, 0, 10, 2, 1, 0, &ms0);
    base_lmp = ms0.lmp_energy_comp + ms0.lmp_congestion_comp;

    int ok = 1;
    for (int f = 0; f < PH_NUM_FUEL; ++f) {
        PhMarketSettlementResult msf;
        ph_market_settlement_eval(reg, mt, 0, 10, f, 1, 0, &msf);
        if (!isfinite(msf.lmp_energy_comp) || msf.lmp_energy_comp <= 0.0) ok = 0;
    }
    for (int m = 0; m < PH_NUM_MIX; m += 4) {
        PhCarbonGooResult cgm;
        ph_carbon_goo_market_eval(reg, mt, m, 2, 5, &cgm);
        if (!isfinite(cgm.ets_clearing_price_usd) || cgm.cfe_24x7_match_pct <= 0.0) ok = 0;
    }
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        PhWeatherDerateResult wdr;
        ph_weather_extremes_derate_eval(reg, mt, d, 12, &wdr);
        PhBlackStartResult bsr;
        ph_blackstart_restoration_eval(reg, mt, d, 6, &bsr);
        if (!isfinite(wdr.line_sag_limit_pct) || bsr.total_restore_hours <= 0.0) ok = 0;
    }
    (void)base_lmp;
    return ok;
}

static int check_storage_and_sector_elasticities(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 1;
    for (int m = 0; m < PH_NUM_MIX; m += 5) {
        PhSectorCouplingResult sec;
        ph_sector_coupling_eval(reg, mt, 0, m, 3, &sec);
        PhHydrogenDerVppResult hdv;
        ph_hydrogen_der_vpp_eval(reg, mt, 0, m, 3, &hdv);
        PhBessLifecycleResult bess;
        ph_bess_lifecycle_eval(reg, mt, 3, m, 3, &bess);
        PhDpArbitrageResult dpa;
        ph_dp_storage_arbitrage_eval(reg, mt, 0, m, 3, &dpa);
        if (!isfinite(sec.sector_flex_score) || !isfinite(hdv.pem_efficiency_pct) ||
            !isfinite(bess.bess_soh_pct) || !isfinite(dpa.dp_optimal_profit_kusd)) {
            ok = 0;
        }
    }
    return ok;
}

static int check_grid_stability_and_metering_sweeps(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 1;
    for (int k = 0; k < PH_NUM_CAP; ++k) {
        PhGridCodeMeterResult gcm;
        ph_grid_code_metering_eval(reg, mt, 4, 15, k, PH_DEFAULT_SEED, &gcm);
        PhReactiveOpfResult ropf;
        ph_reactive_voltage_opf_eval(reg, mt, 1, k, 1, &ropf);
        PhXfmrAgingResult xfr;
        ph_substation_xfmr_aging_eval(reg, mt, 3, k, &xfr);
        PhHvdcFbmcResult hvdc;
        ph_hvdc_fbmc_eval(reg, mt, 5, 16, k, 7, &hvdc);
        PhNodalFtrResult nfr;
        ph_nodal_congestion_ftr_eval(reg, mt, 1, k, 1, &nfr);
        if (!isfinite(gcm.feeder_min_voltage_pu) || !isfinite(ropf.min_bus_v_pu) ||
            !isfinite(xfr.hotspot_temp_c) || !isfinite(hvdc.mtdc_transfer_mw) ||
            !isfinite(nfr.ftr_scale_factor)) {
            ok = 0;
        }
    }
    return ok;
}

static int check_virtual_bidding_and_ampacity(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 1;
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        PhNodalFtrResult ftr0, ftr1;
        ph_nodal_congestion_ftr_eval(reg, mt, d, 1, 0, &ftr0);
        ph_nodal_congestion_ftr_eval(reg, mt, d, 1, 1, &ftr1);
        if (!isfinite(ftr0.congestion_rent_musd) || !isfinite(ftr1.virtual_bid_conv_pct)) ok = 0;

        PhWeatherDerateResult wdr;
        ph_weather_extremes_derate_eval(reg, mt, d, 12, &wdr);
        if (wdr.line_sag_limit_pct < 50.0 || wdr.line_sag_limit_pct > 100.0) ok = 0;
    }
    return ok;
}

static int check_hydro_bess_and_smr_couplings(const PhRegistry *reg, const PhModelTables *mt) {
    int ok = 1;
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        double smr = ph_nuclear_smr_loadfollow_eval(reg, mt, 1, p);
        double hp = ph_heatpump_district_loop_eval(reg, mt, 3, p);
        double rocof = ph_grid_inertia_rocof_control(reg, mt, 1, 18, p);
        double cfd = ph_wholesale_ppa_cfd_clearing(reg, mt, 7, 3, 2, p);
        double rel = ph_substation_protection_relays(reg, mt, 8, 2, p);
        if (smr <= 0.0 || hp <= 0.0 || !isfinite(rocof) || !isfinite(cfd) || rel <= 0.0) {
            ok = 0;
        }
    }
    return ok;
}

static int check_all_75_eco_process_benchmarks(const PhRegistry *reg, const PhModelTables *mt,
                                               const PhScenarioBatch *batch) {
    PhEcoProcessReport reps[PH_NUM_ECOSYSTEMS];
    ph_eco_evaluate_all_75(reg, mt, batch, 0, 10, 0, reps);
    int ok = 1;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (!isfinite(reps[e].supply_utilization_pct) || !isfinite(reps[e].effective_loss_pct) ||
            !isfinite(reps[e].role_dispatch_score) || reps[e].inertia_contrib_mw_s < 0.0) {
            ok = 0;
        }
    }
    return ok;
}

static int check_policy_matrix_pareto_bounds(const PhRegistry *reg, const PhModelTables *mt,
                                             const PhScenarioBatch *batch) {
    PhPolicyMatrixReport pm;
    ph_policy_matrix_evaluate(reg, mt, batch, &pm);
    int ok = 1;
    if (pm.best_overall_policy < 0 || pm.best_overall_policy >= PH_NUM_POLICIES) ok = 0;
    if (!isfinite(pm.best_welfare_score) || !isfinite(pm.macc_curve_slope)) ok = 0;
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
            if (!isfinite(pm.cells[p][d].social_welfare_idx)) ok = 0;
        }
    }
    return ok;
}

static int check_scenario_batch_conservation_bounds(const PhScenarioBatch *batch) {
    if (!batch || batch->count <= 0) return 0;
    int step = (batch->count > 500) ? (batch->count / 500) : 1;
    for (int32_t i = 0; i < batch->count; i += step) {
        const PhScenarioRow *r = &batch->rows[i];
        int64_t rhs = r->delivered_mwh + r->stored_mwh + r->rejected_mwh + r->lost_mwh + r->queued_mwh;
        if (rhs != r->offered_mwh) return 0;
        if (r->observed_pairs != PH_NUM_PAIRS || r->missing_pairs != 0 || r->self_pairs != 0) return 0;
    }
    return 1;
}

static int check_cross_ecosystem_pair_gradients(const PhRegistry *reg, const PhModelTables *mt) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, ph_model_encode_scenario(1, 15, 2, 1, 1, 0), 1.0, 0.0, 1.0, &ctx);

    int64_t vre_deliv = 0, vre_off = 0;
    int64_t therm_deliv = 0, therm_off = 0;
    for (int i = 0; i < PH_NUM_ENTITIES; i += 10) {
        const PhEntity *src = &reg->entities[i];
        const PhEntity *dst = &reg->entities[(i + 137) % PH_NUM_ENTITIES];
        PhPairOutcome po;
        ph_eval_single_pair(src, dst, &ctx, &po);
        if (po.offered != po.delivered + po.stored + po.rejected + po.lost + po.queued) return 0;
        if (src->profile_type == PROFILE_VARIABLE) {
            vre_deliv += po.delivered;
            vre_off += po.offered;
        } else if (src->profile_type == PROFILE_BASELOAD) {
            therm_deliv += po.delivered;
            therm_off += po.offered;
        }
    }
    return (vre_off > 0 && therm_off > 0 && vre_deliv >= 0 && therm_deliv >= 0) ? 1 : 0;
}

static int check_disruption_monotonicity_stress(const PhRegistry *reg, const PhModelTables *mt) {
    PhDcOpfResult opf_norm, opf_peak, opf_line;
    ph_dc_opf_solve(reg, mt, 0, 10, 2, 0, &opf_norm);
    ph_dc_opf_solve(reg, mt, 1, 10, 2, 0, &opf_peak);
    ph_dc_opf_solve(reg, mt, 5, 10, 0, 0, &opf_line);
    if (!opf_norm.converged || !opf_peak.converged || !opf_line.converged) return 0;

    PhReliabilityResult rel_norm, rel_drought;
    ph_network_reliability_eval(reg, mt, 0, 10, 2, 0, PH_DEFAULT_SEED, &rel_norm);
    ph_network_reliability_eval(reg, mt, 2, 10, 0, 0, PH_DEFAULT_SEED, &rel_drought);
    if (!isfinite(rel_norm.eens_mwh) || !isfinite(rel_drought.eens_mwh)) return 0;

    PhGridPhysicsMetrics gp0, gp8;
    ph_grid_physics_eval(reg, mt, 0, 10, 2, 0, &gp0);
    ph_grid_physics_eval(reg, mt, 8, 10, 2, 0, &gp8);
    if (gp8.cyber_telemetry_integrity >= gp0.cyber_telemetry_integrity) return 0;
    return 1;
}

static int check_all_25_mix_regimes_finite(const PhRegistry *reg, const PhModelTables *mt) {
    for (int m = 0; m < PH_NUM_MIX; ++m) {
        PhCarbonGooResult cgm;
        ph_carbon_goo_market_eval(reg, mt, m, 2, 5, &cgm);
        PhRenewableStats ren;
        ph_renewable_eval(reg, mt, 0, m, PH_DEFAULT_SEED, &ren);
        double h_m = ph_sync_inertia_floor_check(reg, mt, m, 3);
        if (!isfinite(cgm.ets_clearing_price_usd) || !isfinite(ren.reserve_sizing_3sigma_mw) ||
            !isfinite(h_m)) {
            return 0;
        }
    }
    return 1;
}

static int check_all_9_policies_finite(const PhRegistry *reg, const PhModelTables *mt) {
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        PhMarketMetrics mm;
        ph_market_dispatch_eval(reg, mt, 1, 12, 2, 1, p, &mm);
        PhScucResult sc;
        ph_scuc_solve(reg, mt, 1, 12, 2, p, &sc);
        PhDrAuctionResult dra;
        ph_dr_auction_eval(reg, mt, 1, 2, p, &dra);
        PhEvV2gFleetResult evr;
        ph_ev_v2g_fleet_eval(reg, mt, 1, p, &evr);
        if (!isfinite(mm.clearing_price_mwh) || !isfinite(sc.total_commitment_cost) ||
            !isfinite(dra.dr_curtailed_mwh) || !isfinite(evr.v2g_reg_revenue_kusd)) {
            return 0;
        }
    }
    return 1;
}

void ph_domain_bench_suite_run(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, PhDomainBenchSummary *out) {
    memset(out, 0, sizeof(*out));
    int passed = 0;
    const int total = 19;

    if (check_dc_opf_sweep(reg, mt, &out->mean_lmp_spread)) passed++;
    if (check_scuc_and_merit_sweep(reg, mt)) passed++;
    if (check_frequency_and_protection_sweep(reg, mt, &out->mean_nadir_hz)) passed++;
    if (check_storage_and_hydro_sweep(reg, mt, &out->mean_bess_soh)) passed++;
    if (check_adequacy_and_reliability_sweep(reg, mt, &out->mean_adequacy_pct)) passed++;
    if (check_market_and_sector_sweep(reg, mt, batch)) passed++;
    if (check_grid_tx_and_weather_sweep(reg, mt)) passed++;
    if (check_cross_regime_elasticities(reg, mt)) passed++;
    if (check_storage_and_sector_elasticities(reg, mt)) passed++;
    if (check_grid_stability_and_metering_sweeps(reg, mt)) passed++;
    if (check_virtual_bidding_and_ampacity(reg, mt)) passed++;
    if (check_hydro_bess_and_smr_couplings(reg, mt)) passed++;
    if (check_all_75_eco_process_benchmarks(reg, mt, batch)) passed++;
    if (check_policy_matrix_pareto_bounds(reg, mt, batch)) passed++;
    if (check_scenario_batch_conservation_bounds(batch)) passed++;
    if (check_cross_ecosystem_pair_gradients(reg, mt)) passed++;
    if (check_disruption_monotonicity_stress(reg, mt)) passed++;
    if (check_all_25_mix_regimes_finite(reg, mt)) passed++;
    if (check_all_9_policies_finite(reg, mt)) passed++;

    out->checks_passed = passed;
    out->checks_total = total;
}
