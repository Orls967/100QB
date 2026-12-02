#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    PhEcoCategory cat;
    PhProfileType prof;
    int32_t cap_mw;
    int32_t cost;
    int32_t em_gco2;
    int32_t loss_bps;
    int32_t inertia_bps;
    int32_t stor_bps;
    int32_t curt_bps;
    int32_t qtol_bps;
    double sup_scale;
    double dem_scale;
    double bench_pct;
    const char *metric;
    const char *rule;
} EcoSeedSpec;

static const EcoSeedSpec ECO_SPECS[PH_NUM_ECOSYSTEMS] = {
    {"CoalFleet", ECO_CAT_THERMAL, PROFILE_BASELOAD, 950, 5200, 880, 210, 7800, 50, 120, 4200, 1.35, 0.45, 76.4, "thermal_cf_pct", "Baseload coal ramp and emission merit cap"},
    {"GasCcgt", ECO_CAT_THERMAL, PROFILE_BASELOAD, 780, 6100, 410, 180, 7100, 80, 160, 5600, 1.30, 0.50, 82.1, "ccgt_heat_rate", "Combined-cycle mid-merit dispatch with gas link"},
    {"GasPeaker", ECO_CAT_THERMAL, PROFILE_BASELOAD, 340, 11800, 540, 190, 5200, 40, 90, 5100, 0.95, 0.35, 68.5, "fast_ramp_mw", "Open-cycle peak-shaving fast start reserve"},
    {"NuclearSmr", ECO_CAT_THERMAL, PROFILE_BASELOAD, 620, 4600, 18, 140, 9200, 120, 60, 9100, 1.40, 0.40, 91.2, "smr_inertia_sec", "Zero-carbon high-inertia modular baseload"},
    {"HydroRunOfRiver", ECO_CAT_HYDRO_GEO, PROFILE_VARIABLE, 410, 2900, 12, 160, 6400, 150, 420, 8800, 1.05, 0.30, 74.8, "river_inflow_idx", "Unregulated river flow dispatch sensitive to drought"},
    {"HydroReservoir", ECO_CAT_HYDRO_GEO, PROFILE_BASELOAD, 840, 3400, 20, 150, 8300, 2400, 180, 8900, 1.25, 0.45, 86.3, "reservoir_head_m", "Dispatchable hydro reservoir with drought derating"},
    {"PumpedHydro", ECO_CAT_STORAGE, PROFILE_STORAGE, 720, 3900, 28, 220, 7900, 4800, 140, 8500, 1.10, 1.05, 84.0, "pump_roundtrip_pct", "Bulk closed-loop hydro arbitrage and inertia"},
    {"Geothermal", ECO_CAT_HYDRO_GEO, PROFILE_BASELOAD, 390, 4200, 35, 170, 8100, 90, 80, 8700, 1.15, 0.35, 88.7, "brine_temp_idx", "Continuous geothermal baseload with low curtailment"},
    {"BiomassPlants", ECO_CAT_THERMAL, PROFILE_BASELOAD, 280, 6800, 140, 200, 6700, 160, 150, 7400, 0.95, 0.45, 75.2, "pellet_stock_days", "Dispatchable biogenic thermal with feedstock limit"},
    {"BiogasDigesters", ECO_CAT_THERMAL, PROFILE_BASELOAD, 140, 7100, 110, 210, 4900, 320, 180, 7600, 0.80, 0.40, 71.9, "methane_yield_mwh", "Distributed anaerobic digestion CHP/power"},
    {"WasteToEnergy", ECO_CAT_THERMAL, PROFILE_BASELOAD, 230, 5900, 320, 230, 6100, 110, 110, 6200, 0.90, 0.55, 73.6, "rdf_throughput_t", "Municipal thermal recovery baseload"},
    {"SolarUtility", ECO_CAT_VRE, PROFILE_VARIABLE, 680, 2200, 24, 240, 1400, 220, 920, 8900, 1.20, 0.25, 64.2, "ghi_curtail_pct", "Utility PV inverter supply with high midday curtailment"},
    {"SolarRooftop", ECO_CAT_VRE, PROFILE_VARIABLE, 310, 2600, 26, 290, 1100, 380, 780, 8600, 0.85, 0.75, 66.8, "bems_net_export", "Distributed MV/LV prosumer solar export"},
    {"SolarFloating", ECO_CAT_VRE, PROFILE_VARIABLE, 290, 2450, 25, 250, 1300, 180, 860, 8750, 0.90, 0.30, 65.4, "reservoir_pv_eff", "Floating PV on hydro/water basins with evaporative cooling"},
    {"WindOnshore", ECO_CAT_VRE, PROFILE_VARIABLE, 640, 2500, 16, 260, 1900, 190, 890, 9000, 1.18, 0.28, 67.1, "wind_ramp_var", "Onshore wind corridor subject to storm cut-out"},
    {"WindOffshore", ECO_CAT_VRE, PROFILE_VARIABLE, 920, 3700, 18, 280, 2200, 210, 940, 9100, 1.32, 0.25, 69.8, "hvdc_wake_loss", "High-capacity offshore wind tied to HV interconnectors"},
    {"TidalStream", ECO_CAT_VRE, PROFILE_VARIABLE, 210, 5600, 14, 270, 3400, 160, 520, 8800, 0.82, 0.25, 72.4, "lunar_tide_sync", "Predictable semi-diurnal marine current generation"},
    {"WaveEnergy", ECO_CAT_VRE, PROFILE_VARIABLE, 175, 6400, 15, 290, 2800, 150, 680, 8650, 0.78, 0.25, 63.9, "swell_height_kw", "Oscillating wave converter with storm protection"},
    {"HydrogenElectrolysis", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 450, 4800, 30, 240, 3100, 3200, 250, 8400, 0.45, 1.30, 77.5, "electrolyzer_ramp", "Curtailment-absorbing green hydrogen load"},
    {"HydrogenStorage", ECO_CAT_STORAGE, PROFILE_STORAGE, 380, 5100, 32, 230, 4200, 5200, 120, 8500, 0.95, 0.90, 79.1, "cavern_h2_soc", "Seasonal salt-cavern H2 storage and fuel-cell re-dispatch"},
    {"GridBatteries", ECO_CAT_STORAGE, PROFILE_STORAGE, 560, 3600, 22, 160, 6800, 5600, 110, 9200, 1.05, 1.15, 87.6, "bess_freq_resp", "Utility-scale BESS for fast frequency & arbitrage"},
    {"HomeBatteries", ECO_CAT_STORAGE, PROFILE_STORAGE, 220, 4300, 24, 240, 3600, 4100, 150, 8600, 0.75, 0.95, 78.3, "vpp_agg_soc", "Aggregated residential behind-the-meter storage"},
    {"EvFleetV2g", ECO_CAT_STORAGE, PROFILE_STORAGE, 360, 4100, 28, 220, 3900, 3900, 190, 8300, 0.80, 1.20, 74.9, "v2g_plug_avail", "Bidirectional fleet vehicle-to-grid flexibility"},
    {"FlywheelStorage", ECO_CAT_STORAGE, PROFILE_STORAGE, 190, 4700, 18, 140, 8900, 2100, 70, 9300, 0.85, 0.85, 89.2, "kinetic_inertia_ms", "Sub-second synthetic inertia & RoCoF arrest"},
    {"ThermalStorage", ECO_CAT_STORAGE, PROFILE_STORAGE, 310, 3200, 45, 210, 4400, 4600, 140, 7800, 0.72, 1.08, 80.4, "molten_salt_mwh", "Sensible/phase-change thermal buffer for heat & power"},
    {"CompressedAir", ECO_CAT_STORAGE, PROFILE_STORAGE, 440, 3800, 95, 250, 6200, 4900, 130, 7500, 0.98, 1.02, 81.2, "caes_cavern_bar", "Long-duration compressed-air cavern storage"},
    {"IndustrialDemandResponse", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 580, 3100, 120, 160, 4800, 900, 90, 7200, 0.40, 1.38, 83.4, "shed_block_mw", "Interruptible industrial load blocks under peak price"},
    {"ResidentialDemandResponse", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 340, 3500, 90, 230, 3200, 650, 120, 7600, 0.35, 1.25, 76.7, "tou_shift_pct", "Smart thermostat & appliance time-of-use shifting"},
    {"Microgrids", ECO_CAT_GRID_INFRA, PROFILE_GRID_INFRA, 320, 4400, 130, 190, 5600, 2200, 140, 8100, 0.92, 0.98, 84.5, "islanding_ok_pct", "Islandable community/campus microgrid cells"},
    {"TransmissionHv", ECO_CAT_GRID_INFRA, PROFILE_GRID_INFRA, 1450, 1900, 40, 120, 7200, 120, 210, 8400, 1.22, 1.18, 88.1, "hv_corridor_load", "400kV/500kV backbone transmission corridors"},
    {"DistributionMv", ECO_CAT_GRID_INFRA, PROFILE_GRID_INFRA, 890, 2300, 55, 280, 5400, 180, 240, 7900, 1.05, 1.22, 81.9, "mv_feeder_loss", "Medium-voltage radial/ring distribution feeders"},
    {"Interconnectors", ECO_CAT_GRID_INFRA, PROFILE_GRID_INFRA, 1280, 2100, 35, 130, 6900, 140, 180, 8600, 1.28, 1.24, 85.7, "cross_border_ntc", "Cross-region HVDC/HVAC interconnector tie-lines"},
    {"Substations", ECO_CAT_GRID_INFRA, PROFILE_GRID_INFRA, 1120, 1800, 30, 110, 7400, 100, 130, 8700, 1.15, 1.15, 90.3, "xfmr_thermal_pct", "Step-up/step-down transformer & busbar nodes"},
    {"SmartMeters", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 240, 1600, 20, 90, 4200, 80, 60, 8800, 0.65, 0.80, 92.1, "ami_telemetry_hz", "Advanced metering interval settlement & tamper check"},
    {"Retailers", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 520, 4500, 180, 140, 4100, 220, 110, 7300, 0.70, 1.32, 79.8, "retail_hedge_pct", "Load-serving retail aggregators and tariff hedging"},
    {"TradingDesks", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 760, 4100, 160, 100, 4300, 260, 130, 7500, 1.08, 1.12, 82.6, "day_ahead_spread", "Wholesale bilateral & day-ahead power trading"},
    {"CapacityMarket", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 880, 3900, 150, 95, 6800, 400, 80, 8000, 1.12, 1.05, 86.9, "de_rated_ucap_mw", "Multi-year firm capacity auction & reliability"},
    {"FrequencyControl", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 490, 3400, 45, 90, 9100, 1800, 70, 9300, 1.02, 0.95, 91.5, "fcr_afrr_margin", "Primary/secondary AGC frequency containment"},
    {"BlackStartServices", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 330, 5400, 85, 110, 8600, 950, 50, 9000, 0.96, 0.75, 90.8, "restoration_time_m", "Self-energizing grid restoration cranking paths"},
    {"CurtailmentCoordination", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 410, 2700, 30, 105, 5100, 600, 420, 8500, 0.88, 0.92, 80.7, "redispatch_mwh", "Real-time VRE curtailment & congestion redispatch"},
    {"GridCodeCompliance", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 290, 2000, 25, 85, 6200, 100, 90, 9400, 0.75, 0.80, 93.4, "fault_ride_thru", "Voltage/frequency ride-through & harmonic compliance"},
    {"CarbonOffsets", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 350, 3800, 10, 80, 4000, 120, 70, 9200, 0.82, 0.88, 84.1, "abatement_tco2", "Synthetic emission allowance & offset registry"},
    {"GuaranteesOfOrigin", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 310, 2100, 5, 75, 4100, 90, 80, 9500, 0.84, 0.86, 89.6, "hourly_goo_match", "Hourly renewable attribute certificate tracking"},
    {"GasSupply", ECO_CAT_FUEL_SUPPLY, PROFILE_BASELOAD, 820, 5400, 380, 160, 5500, 1200, 90, 5900, 1.24, 0.65, 78.4, "gas_pressure_bar", "Upstream natural gas production & calorific supply"},
    {"CoalSupply", ECO_CAT_FUEL_SUPPLY, PROFILE_BASELOAD, 860, 4100, 840, 180, 5900, 1600, 80, 4100, 1.28, 0.60, 75.0, "coal_stockpile_t", "Bulk coal logistics and yard inventory buffer"},
    {"Biofuels", ECO_CAT_FUEL_SUPPLY, PROFILE_BASELOAD, 270, 6300, 130, 190, 5200, 850, 110, 7200, 0.88, 0.62, 74.2, "biodiesel_blend", "Liquid/solid biofuel supply chain for peaking"},
    {"LngTerminals", ECO_CAT_FUEL_SUPPLY, PROFILE_BASELOAD, 740, 6200, 400, 170, 5800, 2100, 100, 5700, 1.18, 0.70, 79.3, "regas_sendout_rate", "LNG regasification & cryogenic tank send-out"},
    {"GasPipelines", ECO_CAT_FUEL_SUPPLY, PROFILE_GRID_INFRA, 790, 2800, 190, 150, 6100, 1400, 95, 6400, 1.14, 0.90, 82.8, "linepack_flex_mwh", "High-pressure gas pipeline linepack flexibility"},
    {"DistrictHeating", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 420, 3400, 160, 220, 4900, 1800, 100, 7500, 0.68, 1.24, 81.5, "thermal_loop_c", "Municipal hot-water network coupled to power"},
    {"HeatPumps", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 380, 3300, 45, 210, 3800, 950, 110, 8300, 0.42, 1.28, 80.1, "cop_ambient_idx", "Electrified heat pumps sensitive to cold/heat waves"},
    {"CombinedHeatPower", ECO_CAT_THERMAL, PROFILE_BASELOAD, 510, 4900, 290, 170, 7000, 420, 115, 6800, 1.16, 0.72, 83.7, "chp_alpha_ratio", "Back-pressure & extraction CHP co-generation"},
    {"DistrictCooling", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 350, 3600, 65, 230, 3700, 1100, 120, 8100, 0.38, 1.32, 77.9, "chiller_ice_soc", "Chilled-water district cooling peaking in heatwaves"},
    {"CommunityEnergy", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 240, 3500, 50, 250, 4200, 1300, 160, 8400, 0.82, 0.96, 81.0, "local_self_cons", "Neighborhood peer-to-peer solar+storage sharing"},
    {"OffGridVillages", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 130, 5800, 140, 310, 3500, 1700, 180, 7700, 0.74, 0.92, 71.2, "autonomous_hours", "Remote DC/AC mini-grids with diesel/solar hybrid"},
    {"EnergyCooperatives", ECO_CAT_MARKET_SYS, PROFILE_MARKET_OP, 290, 3300, 48, 200, 4500, 900, 140, 8500, 0.86, 0.98, 82.3, "member_net_bal", "Member-owned renewable & demand aggregation"},
    {"DataCenterLoad", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 680, 4200, 110, 130, 4600, 1400, 70, 8600, 0.25, 1.48, 87.4, "pue_ups_runtime", "24/7 hyperscale compute load with UPS/BESS"},
    {"RailElectrification", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 430, 3700, 70, 180, 5100, 450, 85, 8200, 0.22, 1.26, 85.1, "traction_regen_mw", "25kV AC traction substations & regenerative braking"},
    {"PortShoreSupply", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 310, 4400, 95, 195, 4400, 380, 95, 7900, 0.20, 1.18, 79.6, "cold_ironing_mw", "Berth shore-power cold ironing for docked vessels"},
    {"EvChargingPublic", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 390, 4600, 60, 240, 3400, 820, 130, 8300, 0.30, 1.34, 76.2, "dc_fast_util_pct", "Highway DC fast-charging corridors"},
    {"EvChargingDepots", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 460, 3900, 55, 200, 4100, 1650, 110, 8400, 0.36, 1.30, 81.8, "overnight_depot_kw", "Managed bus/truck depot smart charging"},
    {"BuildingEms", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 330, 3100, 65, 210, 3900, 720, 100, 8200, 0.44, 1.18, 83.2, "hvac_pre_cool_mwh", "Commercial HVAC & lighting automated DR"},
    {"StreetLighting", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 150, 2900, 80, 260, 3300, 120, 60, 7400, 0.12, 1.05, 86.0, "nocturnal_dim_pct", "Predictable nocturnal municipal LED load"},
    {"WaterPumpingLoad", ECO_CAT_FLEX_LOAD, PROFILE_FLEX_LOAD, 360, 3000, 75, 205, 4700, 1100, 90, 7800, 0.28, 1.22, 84.6, "aqueduct_head_mwh", "Time-shiftable municipal water pumping"},
    {"DesalinationLoad", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 490, 3800, 85, 185, 4800, 980, 105, 7900, 0.24, 1.35, 82.5, "ro_membrane_mwh", "Reverse-osmosis desalination flexible block load"},
    {"SteelArcFurnace", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 810, 4700, 240, 155, 5300, 320, 110, 6500, 0.18, 1.52, 78.9, "eaf_tap_cycle", "High-power electric arc furnace with flicker & DR"},
    {"AluminiumSmelter", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 940, 3600, 210, 140, 6000, 410, 85, 6900, 0.15, 1.58, 84.3, "potline_curtail_mw", "Continuous electrolytic potline with thermal inertia"},
    {"CementKilns", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 520, 4500, 480, 175, 5100, 240, 95, 5400, 0.20, 1.36, 75.8, "clinker_elec_kwh", "Electrified/hybrid cement grinding & kiln load"},
    {"FertilizerElectrolysis", ECO_CAT_HEAVY_LOAD, PROFILE_FLEX_LOAD, 570, 4300, 95, 165, 4900, 1450, 135, 8100, 0.26, 1.40, 79.4, "ammonia_synth_load", "Green ammonia synthesis tracking surplus VRE"},
    {"MarketRegulator", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 260, 1700, 15, 70, 5000, 60, 40, 9300, 0.60, 0.70, 94.0, "market_mon_idx", "Tariff cap, anti-manipulation & adequacy oversight"},
    {"SystemOperator", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 1100, 1850, 25, 80, 8800, 500, 90, 9400, 1.05, 1.05, 93.8, "sced_solve_ms", "Security-constrained economic dispatch & balancing"},
    {"ForecastProviders", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 220, 1500, 10, 65, 4400, 80, 110, 9100, 0.65, 0.72, 91.7, "vre_mape_pct", "Probabilistic weather, solar/wind & load forecasting"},
    {"GridCybersecurity", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 250, 2400, 15, 75, 5200, 100, 70, 9350, 0.68, 0.78, 92.6, "scada_auth_score", "SCADA/EMS intrusion isolation & telemetry integrity"},
    {"MaintenanceContractors", ECO_CAT_GOVERNANCE, PROFILE_GRID_INFRA, 370, 3100, 60, 140, 5300, 150, 120, 8200, 0.80, 0.85, 85.4, "mttr_hours", "Scheduled outage & rapid line restoration crews"},
    {"FuelPriceIndices", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 230, 1650, 20, 70, 4100, 70, 50, 8700, 0.62, 0.74, 90.1, "spark_dark_spread", "Transparent gas/coal/carbon benchmark price indices"},
    {"MeteringAudit", ECO_CAT_GOVERNANCE, PROFILE_MARKET_OP, 240, 1600, 12, 65, 4300, 60, 45, 9450, 0.64, 0.76, 94.5, "ledger_residual_mwh", "Independent MWh settlement & conservation verification"},
};

static const char *LOCAL_ROLES[PH_ROLES_PER_FAMILY] = {
    "DispatchOperator", "CapacityPlanner", "PowerTrader", "SubstationEngineer",
    "MeterAuditor", "LoadBalancer", "FrequencyController", "ProtectionSpecialist",
    "StorageScheduler", "CongestionAnalyst", "GridCodeInspector", "OutageCoordinator"
};

const char *ph_eco_category_name(PhEcoCategory cat) {
    static const char *NAMES[] = {
        "Thermal", "HydroGeo", "VRE", "Storage", "FlexLoad",
        "GridInfra", "MarketSys", "FuelSupply", "HeavyLoad", "Governance"
    };
    if ((int)cat < 0 || (int)cat > 9) return "Unknown";
    return NAMES[(int)cat];
}

const char *ph_local_role_name(int local_idx) {
    if (local_idx < 0 || local_idx >= PH_ROLES_PER_FAMILY) return "UnknownRole";
    return LOCAL_ROLES[local_idx];
}

void ph_registry_init(PhRegistry *reg, uint64_t seed) {
    memset(reg, 0, sizeof(*reg));
    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ 0xA5A5F0F012345678ULL);

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        PhEcoRule *er = &reg->ecosystems[e];
        const EcoSeedSpec *sp = &ECO_SPECS[e];
        er->id = e;
        snprintf(er->code, sizeof(er->code), "E%02d", e);
        snprintf(er->name, sizeof(er->name), "%s", sp->name);
        er->category = sp->cat;
        er->profile_type = sp->prof;
        er->base_capacity_mw = sp->cap_mw;
        er->base_unit_cost = sp->cost;
        er->emission_gco2_kwh = sp->em_gco2;
        er->line_loss_bps = sp->loss_bps;
        er->freq_inertia_bps = sp->inertia_bps;
        er->storage_headroom_bps = sp->stor_bps;
        er->curtailment_sens_bps = sp->curt_bps;
        er->quality_tol_bps = sp->qtol_bps;
        er->supply_scale = sp->sup_scale;
        er->demand_scale = sp->dem_scale;
        er->benchmark_delivered_pct = sp->bench_pct;
        snprintf(er->primary_metric, sizeof(er->primary_metric), "%s", sp->metric);
        snprintf(er->process_rule, sizeof(er->process_rule), "%s", sp->rule);

        for (int r = 0; r < PH_ROLES_PER_FAMILY; ++r) {
            int rid = e * PH_ROLES_PER_FAMILY + r;
            PhRole *rl = &reg->roles[rid];
            rl->id = rid;
            rl->eco_id = e;
            rl->local_role_idx = r;
            snprintf(rl->role_code, sizeof(rl->role_code), "R%03d", rid);
            snprintf(rl->name, sizeof(rl->name), "%s_%s", sp->name, LOCAL_ROLES[r]);
            snprintf(rl->jobdesk, sizeof(rl->jobdesk),
                     "Execute %s controls for %s (%s) under %s [cap_mult=%d]",
                     LOCAL_ROLES[r], sp->name, ph_eco_category_name(sp->cat), sp->metric,
                     9000 + (r * 175) + (e * 11) % 400);
            rl->auth_level = 1 + ((r + e) % 5);
            rl->cap_mult_bps = 8800 + r * 220 + (e % 7) * 80;
            rl->allowed_actions = (1U << (r % 8)) | (1U << ((r + 3) % 8));
        }
    }

    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        int e = i / PH_ENTITIES_PER_ECO;
        int local_ent = i % PH_ENTITIES_PER_ECO;
        int local_r = local_ent % PH_ROLES_PER_FAMILY;
        int rid = e * PH_ROLES_PER_FAMILY + local_r;
        const PhEcoRule *er = &reg->ecosystems[e];
        const PhRole *rl = &reg->roles[rid];

        PhEntity *ent = &reg->entities[i];
        ent->id = i;
        ent->eco_id = e;
        ent->role_id = rid;
        ent->local_role_idx = local_r;
        snprintf(ent->entity_code, sizeof(ent->entity_code), "ENT_%04d", i);
        ent->profile_type = er->profile_type;

        if (er->category == ECO_CAT_GRID_INFRA || er->category == ECO_CAT_THERMAL || er->base_capacity_mw >= 700) {
            ent->grid_tier = 0;
        } else if (er->category == ECO_CAT_MARKET_SYS || er->category == ECO_CAT_GOVERNANCE) {
            ent->grid_tier = 3;
        } else if (er->base_capacity_mw >= 320) {
            ent->grid_tier = 1;
        } else {
            ent->grid_tier = 2;
        }

        double j1 = 0.80 + 0.40 * ph_rng_uniform01(&rng);
        double j2 = 0.85 + 0.30 * ph_rng_uniform01(&rng);
        double j3 = 0.85 + 0.30 * ph_rng_uniform01(&rng);

        ent->capacity_mw = (int32_t)((double)er->base_capacity_mw * ((double)rl->cap_mult_bps / 10000.0) * j1);
        if (ent->capacity_mw < 40) ent->capacity_mw = 40;
        ent->unit_cost = (int32_t)((double)er->base_unit_cost * j2);
        ent->quality_tol_bps = (int32_t)ph_clamp_i64((int64_t)(er->quality_tol_bps * (0.92 + 0.16 * j3)), 1500, 9900);
        ent->emission_gco2_kwh = (int32_t)((double)er->emission_gco2_kwh * (0.88 + 0.24 * ph_rng_uniform01(&rng)));
        ent->supply_bias_bps = (int32_t)(er->supply_scale * 512.0 * (0.85 + 0.30 * ph_rng_uniform01(&rng)));
        ent->demand_bias_bps = (int32_t)(er->demand_scale * 512.0 * (0.85 + 0.30 * ph_rng_uniform01(&rng)));
        ent->storage_cap_mwh = (int32_t)((double)ent->capacity_mw * (double)er->storage_headroom_bps / 10000.0);
        ent->queue_cap_mwh = 12 + (ent->capacity_mw / 45) + (local_r * 2);
    }
}

int ph_registry_verify(const PhRegistry *reg, int *out_unused_roles, int *out_min_role_use,
                       int *out_dup_jobdesks, int *out_bad_entities) {
    int role_counts[PH_NUM_ROLES] = {0};
    int eco_counts[PH_NUM_ECOSYSTEMS] = {0};
    int bad_ent = 0;

    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *ent = &reg->entities[i];
        if (ent->eco_id < 0 || ent->eco_id >= PH_NUM_ECOSYSTEMS ||
            ent->role_id < 0 || ent->role_id >= PH_NUM_ROLES ||
            reg->roles[ent->role_id].eco_id != ent->eco_id) {
            bad_ent++;
            continue;
        }
        role_counts[ent->role_id]++;
        eco_counts[ent->eco_id]++;
    }

    int unused = 0;
    int min_use = PH_NUM_ENTITIES;
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        if (role_counts[r] == 0) unused++;
        if (role_counts[r] < min_use) min_use = role_counts[r];
    }
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (eco_counts[e] != PH_ENTITIES_PER_ECO) bad_ent++;
    }

    int dup_jobs = 0;
    uint64_t hashes[PH_NUM_ROLES];
    for (int r = 0; r < PH_NUM_ROLES; ++r) {
        hashes[r] = ph_fnv1a64_str(reg->roles[r].jobdesk, 0ULL);
    }
    for (int i = 0; i < PH_NUM_ROLES; ++i) {
        for (int j = i + 1; j < PH_NUM_ROLES; ++j) {
            if (hashes[i] == hashes[j] && strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) {
                dup_jobs++;
            }
        }
    }

    if (out_unused_roles) *out_unused_roles = unused;
    if (out_min_role_use) *out_min_role_use = min_use;
    if (out_dup_jobdesks) *out_dup_jobdesks = dup_jobs;
    if (out_bad_entities) *out_bad_entities = bad_ent;
    return (unused == 0 && min_use >= 3 && dup_jobs == 0 && bad_ent == 0) ? 1 : 0;
}
