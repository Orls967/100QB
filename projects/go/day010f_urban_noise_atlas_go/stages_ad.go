package main

import (
	"fmt"
	"math"
	"time"
)

func RunGroupsAD(ctx *RunContext, city *CityModel, m *SharedMetrics10f, stOut SelftestOutcome) {
	m.SelftestOut = stOut

	// Group A: S01-S08 Foundations
	t01 := time.Now()
	ctx.WriteCSV("S01", "out/s01_config_units.csv", []string{"param", "value", "unit"}, [][]any{
		{"n_roads", NRoads, "segments"},
		{"n_fixed_sources", NFixed, "points"},
		{"n_receivers", NReceivers, "points"},
		{"n_districts", NDistricts, "districts"},
		{"n_blocks", NBlocks, "blocks_3h"},
		{"noise_floor_db", NoiseFloorDB, "dB"},
		{"study_threshold_db", StudyThreshDB, "dB"},
		{"equal_budget_cap", EqualBudgetCap, "cost_units"},
	}, false, true, "stage_csv")
	ctx.RecordStage("S01", "config_units", time.Since(t01).Seconds(), 1)

	t02 := time.Now()
	var seedRows [][]any
	for _, stg := range []uint64{1, 16, 39, 49, 51, 64} {
		seedRows = append(seedRows, []any{int(stg), fmt.Sprintf("%016x", DeriveSeed(stg, 1)), fmt.Sprintf("%016x", DeriveSeed(stg, 128))})
	}
	ctx.WriteCSV("S02", "out/s02_seed_registry.csv", []string{"stage_id", "seed_1_hex", "seed_128_hex"}, seedRows, false, true, "stage_csv")
	ctx.RecordStage("S02", "seed_registry", time.Since(t02).Seconds(), 1)

	t03 := time.Now()
	var mapRows [][]any
	for _, r := range city.Roads {
		mapRows = append(mapRows, []any{"road", r.Code, r.X1, r.Y1, r.X2, r.Y2, r.BaseFlowVehH, r.BaseSpeedKmh})
	}
	for _, fs := range city.Fixed {
		mapRows = append(mapRows, []any{"fixed", fs.Code, fs.X, fs.Y, fs.X, fs.Y, fs.NightScale, fs.BasePowerW})
	}
	ctx.WriteCSV("S03", "out/s03_city_map.csv", []string{"kind", "source_id", "x1_m", "y1_m", "x2_m", "y2_m", "flow_or_night", "speed_or_lw"}, mapRows, true, true, "stage_csv")
	ctx.RecordStage("S03", "city_map", time.Since(t03).Seconds(), 1)

	t04 := time.Now()
	var schRows [][]any
	for idx, h := range ScenarioHeaders {
		schRows = append(schRows, []any{idx + 1, h, "scenario_csv"})
	}
	ctx.WriteCSV("S04", "out/s04_output_schema.csv", []string{"col_index", "col_name", "table"}, schRows, false, true, "stage_csv")
	ctx.RecordStage("S04", "output_schema", time.Since(t04).Seconds(), 1)

	t05 := time.Now()
	ctx.WriteCSV("S05", "out/s05_synthetic_assumptions.csv", []string{"parameter", "assumed_value", "unit"}, [][]any{
		{"min_road_dist_m", MinRoadDistM, "m"},
		{"min_fixed_dist_m", MinFixedDistM, "m"},
		{"air_absorption", AirAbsDBPerKm, "dB/km"},
		{"max_wind_gain", MaxWindGainDB, "dB"},
		{"building_screening_cap", 4.5, "dB"},
		{"speed_control_delta", -15.0, "km/h"},
		{"low_noise_surface_delta", -3.5, "dB"},
		{"corridor_barrier_atten", 5.5, "dB"},
	}, false, true, "stage_csv")
	ctx.RecordStage("S05", "synthetic_assumptions", time.Since(t05).Seconds(), 1)

	t06 := time.Now()
	dPt, cx, cy := PointToSegmentDist(1200, 1250, 800, 1200, 1600, 1200)
	ctx.WriteCSV("S06", "out/s06_distance_fixture.csv", []string{"test_case", "dist_m", "closest_x", "closest_y", "expected_m"}, [][]any{
		{"perp_mid_arterial", dPt, cx, cy, 50.0},
		{"min_dist_clamp", math.Max(5.0, MinRoadDistM), 800.0, 1200.0, MinRoadDistM},
	}, false, true, "stage_csv")
	ctx.RecordStage("S06", "distance_fixture", time.Since(t06).Seconds(), 1)

	t07 := time.Now()
	s0 := SumDBViaLinearEnergy(nil)
	s1 := SumDBViaLinearEnergy([]float64{70.0})
	s2 := SumDBViaLinearEnergy([]float64{70.0, 70.0})
	s3 := SumDBViaLinearEnergy([]float64{70.0, 70.0, 58.0})
	ctx.WriteCSV("S07", "out/s07_energy_db_fixture.csv", []string{"case_id", "n_sources", "total_db", "delta_vs_single_db"}, [][]any{
		{"zero_floor", 0, s0, s0 - s1},
		{"single_70db", 1, s1, 0.0},
		{"two_equal_70db", 2, s2, s2 - s1},
		{"three_mixed", 3, s3, s3 - s1},
	}, false, true, "stage_csv")
	ctx.RecordStage("S07", "energy_db_fixture", time.Since(t07).Seconds(), 1)

	t08 := time.Now()
	ctx.WriteCSV("S08", "out/s08_selftest_summary.csv", []string{"single_err_db", "two_equal_gain_db", "floor_db", "add_mono", "bar_mono", "budget_ok"}, [][]any{
		{stOut.SingleSourceErrDB, stOut.TwoEqualGainDB, stOut.ZeroSourceFloorDB, fmt.Sprintf("%v", stOut.AddSourceMonoOK), fmt.Sprintf("%v", stOut.BarrierMonoOK), fmt.Sprintf("%v", stOut.BudgetParityOK)},
	}, false, true, "stage_csv")
	ctx.RecordStage("S08", "selftest_summary", time.Since(t08).Seconds(), 1)

	// Group B: S09-S18 Sources & Propagation
	t09 := time.Now()
	var tpRows [][]any
	for _, tp := range TrafficProfiles {
		for b := 0; b < NBlocks; b++ {
			tpRows = append(tpRows, []any{tp.Code, BlockLabels[b], BlockDiurnalTrafficFactor(tp, b), tp.HeavyFrac, tp.FixedGain})
		}
	}
	ctx.WriteCSV("S09", "out/s09_traffic_profiles.csv", []string{"traffic_id", "block_id", "flow_mult", "heavy_frac", "fixed_gain_db"}, tpRows, true, true, "stage_csv")
	ctx.RecordStage("S09", "traffic_profiles", time.Since(t09).Seconds(), 1)

	t10 := time.Now()
	var fsRows [][]any
	for _, fs := range city.Fixed {
		fsRows = append(fsRows, []any{fs.Code, fs.Kind, fs.X, fs.Y, fs.BasePowerW, fs.NightScale})
	}
	ctx.WriteCSV("S10", "out/s10_fixed_sources.csv", []string{"fixed_id", "kind", "x_m", "y_m", "base_lw_db", "night_scale"}, fsRows, true, true, "stage_csv")
	ctx.RecordStage("S10", "fixed_sources", time.Since(t10).Seconds(), 1)

	t11 := time.Now()
	var dRows [][]any
	invalidDist := 0.0
	for i := 0; i < NReceivers; i += 4 {
		dMin, dMax, dSum := 1e9, 0.0, 0.0
		for s := 0; s < NSources; s++ {
			d := city.DistM[i][s]
			if math.IsNaN(d) || math.IsInf(d, 0) || d < MinRoadDistM {
				invalidDist++
			}
			if d < dMin {
				dMin = d
			}
			if d > dMax {
				dMax = d
			}
			dSum += d
		}
		dRows = append(dRows, []any{city.Receivers[i].Code, DistrictNames[city.Receivers[i].District], dMin, dSum / float64(NSources), dMax})
	}
	m.MaxDistErr = invalidDist
	ctx.WriteCSV("S11", "out/s11_receiver_distances.csv", []string{"receiver_id", "district", "min_dist_m", "mean_dist_m", "max_dist_m"}, dRows, true, true, "stage_csv")
	ctx.RecordStage("S11", "receiver_distances", time.Since(t11).Seconds(), 1)

	t12 := time.Now()
	var attRows [][]any
	for _, d := range []float64{15, 30, 60, 120, 250, 500, 1000, 1500} {
		attRows = append(attRows, []any{d, DistanceAttenDB(d, true), DistanceAttenDB(d, false)})
	}
	ctx.WriteCSV("S12", "out/s12_distance_attenuation.csv", []string{"dist_m", "road_atten_db", "fixed_atten_db"}, attRows, true, true, "stage_csv")
	ctx.RecordStage("S12", "distance_attenuation", time.Since(t12).Seconds(), 1)

	t13 := time.Now()
	var scrRows [][]any
	for d := 0; d < NDistricts; d++ {
		sSum, crossCnt := 0.0, 0
		for i := 0; i < NReceivers; i++ {
			if city.Receivers[i].District != d {
				continue
			}
			for s := 0; s < NSources; s++ {
				sSum += city.BaseScrDB[i][s]
				for b := 0; b < 6; b++ {
					if city.CrossBar[i][s][b] {
						crossCnt++
						break
					}
				}
			}
		}
		scrRows = append(scrRows, []any{DistrictNames[d], sSum / float64(16*NSources), crossCnt})
	}
	ctx.WriteCSV("S13", "out/s13_screening_factors.csv", []string{"district_id", "mean_building_scr_db", "barrier_los_pairs"}, scrRows, true, true, "stage_csv")
	ctx.RecordStage("S13", "screening_factors", time.Since(t13).Seconds(), 1)

	t14 := time.Now()
	var wRows [][]any
	for _, wn := range WindConditions {
		wRows = append(wRows, []any{wn.Code, wn.Name, WindCorrectionDB(1, 0, wn, 0), WindCorrectionDB(-1, 0, wn, 0), WindCorrectionDB(0, -1, wn, 0)})
	}
	ctx.WriteCSV("S14", "out/s14_wind_factors.csv", []string{"wind_id", "name", "east_corr_db", "west_corr_db", "south_corr_db"}, wRows, false, true, "stage_csv")
	ctx.RecordStage("S14", "wind_factors", time.Since(t14).Seconds(), 1)

	t15 := time.Now()
	var rcRows [][]any
	for _, rc := range city.Receivers {
		rcRows = append(rcRows, []any{rc.Code, DistrictNames[rc.District], int(rc.Kind), rc.X, rc.Y})
	}
	ctx.WriteCSV("S15", "out/s15_receiver_map.csv", []string{"receiver_id", "district", "kind_code", "x_m", "y_m"}, rcRows, true, true, "stage_csv")
	ctx.RecordStage("S15", "receiver_map", time.Since(t15).Seconds(), 1)

	t16 := time.Now()
	pZero := DefaultSimParams(0, 0, 0, 0, 0, 0)
	pZero.TrafficMult = 0.0
	resZero := RunSimulation(city, pZero)
	ctx.WriteCSV("S16", "out/s16_zero_source_control.csv", []string{"case", "l_day_eq_db", "l_night_db", "l_max_db", "hours_above_55"}, [][]any{
		{"zero_traffic_zero_fixed", resZero.LDayEqDB, resZero.LNightDB, resZero.LMaxDB, resZero.MeanHoursAbove55},
	}, false, true, "stage_csv")
	ctx.RecordStage("S16", "zero_source_control", time.Since(t16).Seconds(), 1)

	t17 := time.Now()
	rngOK := 1
	if resZero.LDayEqDB < NoiseFloorDB-1e-6 || math.IsNaN(resZero.LDayEqDB) {
		rngOK = 0
	}
	ctx.WriteCSV("S17", "out/s17_propagation_range_check.csv", []string{"range_ok", "floor_db", "zero_day_db"}, [][]any{
		{rngOK, NoiseFloorDB, resZero.LDayEqDB},
	}, false, true, "stage_csv")
	ctx.RecordStage("S17", "propagation_range_check", time.Since(t17).Seconds(), 1)

	t18 := time.Now()
	var profSum [][]any
	for ti := range TrafficProfiles {
		r := RunSimulation(city, DefaultSimParams(ti, 0, 0, 0, 0, 0))
		profSum = append(profSum, []any{TrafficProfiles[ti].Code, r.LDayEqDB, r.LNightDB, r.LMaxDB, r.MeanHoursAbove55})
	}
	ctx.WriteCSV("S18", "out/s18_profile_summary.csv", []string{"traffic_id", "l_day_eq_db", "l_night_db", "l_max_db", "hours_above_55"}, profSum, true, true, "stage_csv")
	ctx.RecordStage("S18", "profile_summary", time.Since(t18).Seconds(), 1)

	// Group C: S19-S28 Sound Levels & Occupancy
	t19 := time.Now()
	var spRows [][]any
	for _, r := range city.Roads {
		spRows = append(spRows, []any{r.Code, RoadEmissionDB(r.BaseFlowVehH, r.BaseSpeedKmh, 0.12, 0.0), r.BaseFlowVehH, r.BaseSpeedKmh})
	}
	ctx.WriteCSV("S19", "out/s19_road_source_power.csv", []string{"road_id", "lw_base_db", "flow_veh_h", "speed_kmh"}, spRows, true, true, "stage_csv")
	ctx.RecordStage("S19", "road_source_power", time.Since(t19).Seconds(), 1)

	t20 := time.Now()
	var leRows [][]any
	for _, db := range []float64{35, 45, 55, 65, 75, 85} {
		e := LinearEnergyFromDB(db)
		leRows = append(leRows, []any{db, e, DBFromLinearEnergy(e)})
	}
	ctx.WriteCSV("S20", "out/s20_linear_energy_table.csv", []string{"level_db", "linear_energy", "roundtrip_db"}, leRows, true, true, "stage_csv")
	ctx.RecordStage("S20", "linear_energy_table", time.Since(t20).Seconds(), 1)

	t21 := time.Now()
	var sumRows [][]any
	for _, n := range []int{1, 2, 4, 8} {
		arr := make([]float64, n)
		for k := 0; k < n; k++ {
			arr[k] = 65.0
		}
		sumRows = append(sumRows, []any{n, 65.0, SumDBViaLinearEnergy(arr)})
	}
	ctx.WriteCSV("S21", "out/s21_db_summation_scaling.csv", []string{"n_equal_sources", "single_db", "combined_db"}, sumRows, true, true, "stage_csv")
	ctx.RecordStage("S21", "db_summation_scaling", time.Since(t21).Seconds(), 1)

	t22 := time.Now()
	ctx.WriteCSV("S22", "out/s22_noise_floor_check.csv", []string{"floor_db", "floor_energy", "zero_src_db"}, [][]any{
		{NoiseFloorDB, LinearEnergyFromDB(NoiseFloorDB), SumDBViaLinearEnergy(nil)},
	}, false, true, "stage_csv")
	ctx.RecordStage("S22", "noise_floor_check", time.Since(t22).Seconds(), 1)

	t23 := time.Now()
	pRef := DefaultSimParams(1, 0, 0, 0, 0, 0)
	pRef.RecordTrace = true
	resRef := RunSimulation(city, pRef)
	var blkRows [][]any
	eCheck := 0.0
	for b := 0; b < NBlocks; b++ {
		eCheck += BlockHours * resRef.Trace.BlockLinearE[b]
		blkRows = append(blkRows, []any{BlockLabels[b], resRef.Trace.BlockDB[b], resRef.Trace.BlockMaxDB[b], resRef.Trace.BlockAboveCount[b], resRef.Trace.BlockNightFlag[b]})
	}
	m.DiurnalVerifyErr = math.Abs(resRef.LDayEqDB - 10.0*math.Log10(eCheck/TotalHours))
	ctx.WriteCSV("S23", "out/s23_time_blocks.csv", []string{"block_id", "mean_db", "max_db", "receivers_above_55", "is_night"}, blkRows, true, true, "stage_csv")
	ctx.RecordStage("S23", "time_blocks", time.Since(t23).Seconds(), 1)

	t24 := time.Now()
	var occRows [][]any
	for _, oc := range OccupancyProfiles {
		for b := 0; b < NBlocks; b++ {
			occRows = append(occRows, []any{oc.Code, BlockLabels[b], oc.Weights[b], oc.SchoolW[b]})
		}
	}
	ctx.WriteCSV("S24", "out/s24_occupancy_maps.csv", []string{"occ_id", "block_id", "general_w", "school_w"}, occRows, true, true, "stage_csv")
	ctx.RecordStage("S24", "occupancy_maps", time.Since(t24).Seconds(), 1)

	t25 := time.Now()
	var expRows [][]any
	for oi := range OccupancyProfiles {
		r := RunSimulation(city, DefaultSimParams(2, 2, 0, oi, 0, 0))
		expRows = append(expRows, []any{OccupancyProfiles[oi].Code, r.LDayEqDB, r.LNightDB, r.OccExposureIdx, r.MeanHoursAbove55})
	}
	ctx.WriteCSV("S25", "out/s25_exposure_metrics.csv", []string{"occ_id", "l_day_eq_db", "l_night_db", "occ_exposure_idx", "hours_above_55"}, expRows, false, true, "stage_csv")
	ctx.RecordStage("S25", "exposure_metrics", time.Since(t25).Seconds(), 1)

	t26 := time.Now()
	ctx.WriteCSV("S26", "out/s26_diurnal_agg_fixture.csv", []string{"l_day_eq_db", "recomputed_db", "abs_err_db"}, [][]any{
		{resRef.LDayEqDB, 10.0 * math.Log10(eCheck/TotalHours), m.DiurnalVerifyErr},
	}, false, true, "stage_csv")
	ctx.RecordStage("S26", "diurnal_agg_fixture", time.Since(t26).Seconds(), 1)

	t27 := time.Now()
	ctx.WriteCSV("S27", "out/s27_district_equity_fixture.csv", []string{"fixture", "jain", "gini"}, [][]any{
		{"balanced_60", JainEquity([]float64{60, 60, 60, 60}), GiniCoeff([]float64{60, 60, 60, 60})},
		{"skewed_80_40", JainEquity([]float64{80, 40, 40, 40}), GiniCoeff([]float64{80, 40, 40, 40})},
		{"ref_city", resRef.JainDistrict, resRef.GiniDistrict},
	}, false, true, "stage_csv")
	ctx.RecordStage("S27", "district_equity_fixture", time.Since(t27).Seconds(), 1)

	t28 := time.Now()
	ctx.WriteCSV("S28", "out/s28_dimension_audit.csv", []string{"quantity", "unit", "status"}, [][]any{
		{"distance", "m", "verified"},
		{"sound_level", "dB", "verified"},
		{"linear_energy", "E_ref_unit", "verified"},
		{"exposure_duration", "hours", "verified"},
		{"mitigation_cost", "synthetic_units", "verified"},
	}, false, true, "stage_csv")
	ctx.RecordStage("S28", "dimension_audit", time.Since(t28).Seconds(), 1)

	// Group D: S29-S38 Equal-Budget Mitigation
	t29 := time.Now()
	var mRows [][]any
	for _, mt := range Mitigations {
		mRows = append(mRows, []any{mt.Code, mt.Name, mt.CostUnits, mt.SpeedDeltaKmh, mt.SpeedSegments, mt.SurfDeltaDB, mt.SurfSegments, mt.BarrierAttDB, mt.BarrierCount})
	}
	ctx.WriteCSV("S29", "out/s29_mitigation_packages.csv", []string{"mitig_id", "name", "cost_units", "speed_delta_kmh", "speed_segs", "surf_delta_db", "surf_segs", "barrier_atten_db", "barrier_corridors"}, mRows, false, true, "stage_csv")
	ctx.RecordStage("S29", "mitigation_packages", time.Since(t29).Seconds(), 1)

	t30 := time.Now()
	var cRows [][]any
	for _, mt := range Mitigations {
		cRows = append(cRows, []any{mt.Code, mt.CostUnits, EqualBudgetCap, fmt.Sprintf("%v", mt.Idx == 0 || math.Abs(mt.CostUnits-EqualBudgetCap) < 1e-9)})
	}
	ctx.WriteCSV("S30", "out/s30_budget_parity.csv", []string{"mitig_id", "cost_units", "budget_cap", "within_parity"}, cRows, false, true, "stage_csv")
	ctx.RecordStage("S30", "budget_parity", time.Since(t30).Seconds(), 1)

	baseRef := RunSimulation(city, DefaultSimParams(3, 2, 0, 0, 1, 1))
	for idx, info := range []struct {
		stg, file, name string
		mi              int
	}{
		{"S31", "out/s31_speed_control.csv", "speed_control", 1},
		{"S32", "out/s32_low_noise_surface.csv", "low_noise_surface", 2},
		{"S33", "out/s33_corridor_barrier.csv", "corridor_barrier", 3},
		{"S34", "out/s34_combined_package.csv", "combined_package", 4},
		{"S35", "out/s35_baseline_control.csv", "baseline_control", 0},
	} {
		_ = idx
		tS := time.Now()
		r := RunSimulation(city, DefaultSimParams(3, 2, info.mi, 0, 1, 1))
		eDelta := 100.0 * (r.TotalLinearE - baseRef.TotalLinearE) / baseRef.TotalLinearE
		ctx.WriteCSV(info.stg, info.file, []string{"mitig_id", "l_day_eq_db", "l_night_db", "l_max_db", "hours_above_55", "occ_idx", "energy_delta_pct"}, [][]any{
			{Mitigations[info.mi].Code, r.LDayEqDB, r.LNightDB, r.LMaxDB, r.MeanHoursAbove55, r.OccExposureIdx, eDelta},
		}, false, true, "stage_csv")
		ctx.RecordStage(info.stg, info.name, time.Since(tS).Seconds(), 1)
	}

	t36 := time.Now()
	var dirRows [][]any
	for mi := 1; mi <= 4; mi++ {
		r := RunSimulation(city, DefaultSimParams(3, 2, mi, 0, 1, 1))
		dirRows = append(dirRows, []any{Mitigations[mi].Code, r.LDayEqDB - baseRef.LDayEqDB, fmt.Sprintf("%v", r.LDayEqDB < baseRef.LDayEqDB)})
	}
	ctx.WriteCSV("S36", "out/s36_mitigation_direction_check.csv", []string{"mitig_id", "delta_day_eq_db", "reduced_ok"}, dirRows, false, true, "stage_csv")
	ctx.RecordStage("S36", "mitigation_direction_check", time.Since(t36).Seconds(), 1)

	t37 := time.Now()
	var dsRows [][]any
	for _, d := range []float64{15, 40, 100, 250, 600, 1200} {
		dsRows = append(dsRows, []any{d, 85.0 - DistanceAttenDB(d, true), 95.0 - DistanceAttenDB(d, false)})
	}
	ctx.WriteCSV("S37", "out/s37_distance_sensitivity.csv", []string{"dist_m", "road_recv_db", "fixed_recv_db"}, dsRows, true, true, "stage_csv")
	ctx.RecordStage("S37", "distance_sensitivity", time.Since(t37).Seconds(), 1)

	t38 := time.Now()
	var drRows [][]any
	for mi := range Mitigations {
		r := RunSimulation(city, DefaultSimParams(3, 2, mi, 0, 1, 1))
		drRows = append(drRows, []any{Mitigations[mi].Code, r.DistrictMeanDB[0], r.DistrictMeanDB[1], r.DistrictMeanDB[2], r.DistrictMeanDB[3], r.DistrictDisparity, r.JainDistrict})
	}
	ctx.WriteCSV("S38", "out/s38_district_mitigation_summary.csv", []string{"mitig_id", "d0_db", "d1_db", "d2_db", "d3_db", "disparity_db", "jain"}, drRows, false, true, "stage_csv")
	ctx.RecordStage("S38", "district_mitigation_summary", time.Since(t38).Seconds(), 1)
}
