package main

import (
	"fmt"
	"math"
	"time"
)

// 32 deterministic sentinel configurations: (trafficIdx, networkIdx, mitigIdx, occIdx, windIdx, popIdx)
var Sentinels10f = [][6]int{
	{0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {2, 1, 0, 1, 1, 3}, {3, 2, 0, 0, 1, 1},
	{4, 1, 0, 3, 2, 4}, {5, 2, 0, 2, 1, 2}, {6, 2, 0, 1, 2, 7}, {7, 2, 0, 0, 1, 1},
	{1, 1, 1, 0, 0, 0}, {2, 2, 1, 1, 1, 3}, {3, 2, 1, 0, 2, 5}, {4, 3, 1, 3, 1, 6},
	{5, 0, 2, 2, 0, 4}, {6, 2, 2, 1, 1, 1}, {7, 2, 2, 0, 2, 7}, {3, 1, 2, 0, 0, 2},
	{2, 2, 3, 1, 1, 3}, {3, 2, 3, 0, 1, 1}, {4, 1, 3, 3, 2, 4}, {6, 3, 3, 2, 1, 5},
	{7, 2, 3, 0, 2, 7}, {1, 0, 4, 0, 0, 0}, {2, 2, 4, 1, 1, 3}, {3, 2, 4, 0, 1, 1},
	{4, 1, 4, 3, 2, 4}, {5, 2, 4, 2, 1, 2}, {6, 2, 4, 1, 2, 7}, {7, 2, 4, 0, 1, 1},
	{0, 3, 4, 2, 0, 6}, {5, 3, 3, 3, 2, 5}, {6, 1, 2, 2, 1, 4}, {7, 3, 4, 3, 2, 7},
}

func filterRecs10f(recs []ScenarioRecord, pred func(*ScenarioRecord) bool) []*ScenarioRecord {
	var out []*ScenarioRecord
	for i := range recs {
		if pred(&recs[i]) {
			out = append(out, &recs[i])
		}
	}
	return out
}

func aggregateRow10f(gType, gVal string, sub []*ScenarioRecord) []any {
	n := len(sub)
	day := make([]float64, n)
	ngt := make([]float64, n)
	occ := make([]float64, n)
	hrs := make([]float64, n)
	dsp := make([]float64, n)
	jn := make([]float64, n)
	imp := make([]float64, n)
	edl := make([]float64, n)
	for i, r := range sub {
		day[i] = r.LDayEqDB
		ngt[i] = r.LNightDB
		occ[i] = r.OccExposureIdx
		hrs[i] = r.MeanHoursAbove55
		dsp[i] = r.DistrictDisparity
		jn[i] = r.JainDistrict
		imp[i] = float64(r.ImprovedCount)
		edl[i] = r.EnergyDeltaPct
	}
	medDay, iqrDay := MedianIQR(day)
	return []any{gType, gVal, n, Mean(day), medDay, iqrDay, Mean(ngt), Mean(occ), Mean(hrs), Mean(dsp), Mean(jn), Mean(imp), Mean(edl)}
}

func RunGroupsEG(ctx *RunContext, city *CityModel, m *SharedMetrics10f, workerHashes [3]uint64, repeatIdentical bool) {
	m.WorkerHashes = workerHashes
	m.RepeatIdentical = repeatIdentical

	// Group E: S39-S48 Factorial Grid (15,360 scenarios)
	t39 := time.Now()
	jobs := BuildFactorialJobs(ctx.Small)
	ctx.WriteCSV("S39", "out/s39_job_generator.csv", []string{"total_jobs", "traffic", "network", "mitig", "occ", "wind", "pop"}, [][]any{
		{len(jobs), len(TrafficProfiles), len(NetworkShapes), len(Mitigations), len(OccupancyProfiles), len(WindConditions), len(PopWeightMaps)},
	}, true, true, "stage_csv")
	ctx.RecordStage("S39", "job_generator", time.Since(t39).Seconds(), 1)

	t40 := time.Now()
	expected := 15360
	if ctx.Small {
		expected = 4 * 2 * 5 * 2 * 3 * 2
	}
	matchFlag := 0
	if len(jobs) == expected {
		matchFlag = 1
	}
	ctx.WriteCSV("S40", "out/s40_count_check.csv", []string{"expected_jobs", "actual_jobs", "match_flag"}, [][]any{
		{expected, len(jobs), matchFlag},
	}, true, true, "stage_csv")
	ctx.RecordStage("S40", "count_check", time.Since(t40).Seconds(), 1)

	t41 := time.Now()
	recs := RunFactorial(city, jobs, ctx.Workers)
	el41 := time.Since(t41).Seconds()
	m.TotalScenarios = len(recs)
	allDay := make([]float64, len(recs))
	allNgt := make([]float64, len(recs))
	allOcc := make([]float64, len(recs))
	m.MinDistDisparity, m.MaxDistDisparity = 1e9, -1e9
	for i := range recs {
		allDay[i] = recs[i].LDayEqDB
		allNgt[i] = recs[i].LNightDB
		allOcc[i] = recs[i].OccExposureIdx
		if recs[i].DistrictDisparity < m.MinDistDisparity {
			m.MinDistDisparity = recs[i].DistrictDisparity
		}
		if recs[i].DistrictDisparity > m.MaxDistDisparity {
			m.MaxDistDisparity = recs[i].DistrictDisparity
		}
	}
	m.MeanDayEqDB = Mean(allDay)
	m.MeanNightDB = Mean(allNgt)
	m.MeanOccIdx = Mean(allOcc)
	ctx.WriteCSV("S41", "out/s41_parallel_exec.csv", []string{"workers", "scenarios", "elapsed_sec", "mean_l_day_eq_db", "mean_l_night_db"}, [][]any{
		{ctx.Workers, len(recs), el41, m.MeanDayEqDB, m.MeanNightDB},
	}, false, false, "stage_csv")
	ctx.RecordStage("S41", "parallel_exec", el41, 1)

	t42 := time.Now()
	WriteScenarioBatch(ctx, recs)
	ctx.WriteCSV("S42", "out/s42_scenarios_manifest.csv", []string{"first_id", "last_id", "count"}, [][]any{
		{recs[0].ScNum, recs[len(recs)-1].ScNum, len(recs)},
	}, true, true, "stage_csv")
	ctx.RecordStage("S42", "write_scenario_csvs", time.Since(t42).Seconds(), len(recs)+1)

	t43 := time.Now()
	fullRows := make([][]any, len(recs))
	allRefs := make([]*ScenarioRecord, len(recs))
	for i := range recs {
		r := &recs[i]
		allRefs[i] = r
		fullRows[i] = []any{
			fmt.Sprintf("sc_%05d", r.ScNum), TrafficProfiles[r.Ti].Code, NetworkShapes[r.Ni].Code,
			Mitigations[r.Mi].Code, OccupancyProfiles[r.Oi].Code, WindConditions[r.Wi].Code, PopWeightMaps[r.Pi].Code,
			r.LDayEqDB, r.LNightDB, r.LMaxDB, r.MeanHoursAbove55, r.OccExposureIdx, r.DistrictDisparity, r.ImprovedCount, r.EnergyDeltaPct,
		}
	}
	ctx.WriteCSV("S43", "out/large_s43_all_15360.csv", []string{
		"scenario_id", "traffic_id", "network_id", "mitig_id", "occ_id", "wind_id", "pop_id",
		"l_day_eq_db", "l_night_db", "l_max_db", "hours_above_55", "occ_exposure_idx", "district_disparity_db", "improved_receivers", "energy_delta_pct",
	}, fullRows, false, false, "large_master_csv")

	aggCols := []string{"group_type", "group_value", "n_scenarios", "mean_day_eq_db", "med_day_eq_db", "iqr_day_eq_db", "mean_night_db", "mean_occ_idx", "mean_hours_above_55", "mean_disparity_db", "mean_jain", "mean_improved", "mean_energy_delta_pct"}
	aggRows := [][]any{aggregateRow10f("overall", "ALL", allRefs)}
	for _, tp := range TrafficProfiles {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ti == tp.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("traffic", tp.Code, sub))
		}
	}
	for _, ns := range NetworkShapes {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ni == ns.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("network", ns.Code, sub))
		}
	}
	for _, mt := range Mitigations {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Mi == mt.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("mitig", mt.Code, sub))
		}
	}
	for _, oc := range OccupancyProfiles {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Oi == oc.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("occ", oc.Code, sub))
		}
	}
	for _, wn := range WindConditions {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Wi == wn.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("wind", wn.Code, sub))
		}
	}
	for _, pp := range PopWeightMaps {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Pi == pp.Idx })
		if len(sub) > 0 {
			aggRows = append(aggRows, aggregateRow10f("pop", pp.Code, sub))
		}
	}
	ctx.WriteCSV("S43", "out/s43_regime_aggregates.csv", aggCols, aggRows, true, true, "stage_csv")
	ctx.RecordStage("S43", "regime_aggregates", time.Since(t43).Seconds(), 2)

	t44 := time.Now()
	var mitRows [][]any
	for _, mt := range Mitigations {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Mi == mt.Idx })
		if len(sub) > 0 {
			mitRows = append(mitRows, aggregateRow10f("mitig", mt.Code, sub))
		}
	}
	ctx.WriteCSV("S44", "out/s44_mitigation_comparison.csv", aggCols, mitRows, true, true, "stage_csv")
	var attrRows [][]any
	for _, mt := range Mitigations {
		at := ComputeSourceAttribution(city, DefaultSimParams(3, 2, mt.Idx, 0, 1, 1))
		attrRows = append(attrRows, []any{at.MitigCode, at.RoadSharePct, at.FixedSharePct, at.FloorSharePct, at.TopRoadCode, at.TopRoadShare, at.TopFixedCode, at.TopFixedShare})
	}
	ctx.WriteCSV("S44", "out/s44_source_attribution.csv", []string{"mitig_id", "road_share_pct", "fixed_share_pct", "floor_share_pct", "top_road", "top_road_pct", "top_fixed", "top_fixed_pct"}, attrRows, false, true, "stage_csv")
	ctx.RecordStage("S44", "mitigation_comparison", time.Since(t44).Seconds(), 2)

	t45 := time.Now()
	var hmRows [][]any
	for _, tp := range TrafficProfiles {
		for _, mt := range Mitigations {
			sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ti == tp.Idx && r.Mi == mt.Idx })
			if len(sub) > 0 {
				hmRows = append(hmRows, aggregateRow10f(tp.Code, mt.Code, sub))
			}
		}
	}
	ctx.WriteCSV("S45", "out/s45_traffic_mitig_heatmap.csv", aggCols, hmRows, true, true, "stage_csv")
	ctx.RecordStage("S45", "traffic_mitig_heatmap", time.Since(t45).Seconds(), 1)

	t46 := time.Now()
	var nightRows [][]any
	for _, tp := range TrafficProfiles {
		sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ti == tp.Idx })
		if len(sub) == 0 {
			continue
		}
		dayV, ngtV := make([]float64, len(sub)), make([]float64, len(sub))
		for i, r := range sub {
			dayV[i] = r.LDayEqDB
			ngtV[i] = r.LNightDB
		}
		nightRows = append(nightRows, []any{tp.Code, len(sub), Mean(dayV), Mean(ngtV), Mean(dayV) - Mean(ngtV)})
	}
	ctx.WriteCSV("S46", "out/s46_night_analysis.csv", []string{"traffic_id", "n_scenarios", "mean_day_eq_db", "mean_night_db", "day_minus_night_db"}, nightRows, true, true, "stage_csv")
	ctx.RecordStage("S46", "night_analysis", time.Since(t46).Seconds(), 1)

	t47 := time.Now()
	var eqRows [][]any
	for _, ns := range NetworkShapes {
		for _, mt := range Mitigations {
			sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ni == ns.Idx && r.Mi == mt.Idx })
			if len(sub) == 0 {
				continue
			}
			var dM [NDistricts]float64
			for _, r := range sub {
				for d := 0; d < NDistricts; d++ {
					dM[d] += r.DistrictMeanDB[d]
				}
			}
			for d := 0; d < NDistricts; d++ {
				dM[d] /= float64(len(sub))
			}
			eqRows = append(eqRows, []any{ns.Code, mt.Code, dM[0], dM[1], dM[2], dM[3], JainEquity(dM[:]), GiniCoeff(dM[:])})
		}
	}
	ctx.WriteCSV("S47", "out/s47_district_equity.csv", []string{"network_id", "mitig_id", "d0_db", "d1_db", "d2_db", "d3_db", "jain", "gini"}, eqRows, true, true, "stage_csv")
	dtRows := make([][]any, 0, 20)
	for _, dt := range EvaluateDistrictTradeoffs(city, 3, 2, 0, 1, 1) {
		dtRows = append(dtRows, []any{dt.MitigCode, dt.DistrictName, dt.MeanDayEqDB, dt.DeltaVsM0DB, dt.RoadShareDB, dt.FixedShareDB, dt.Above55Count, dt.LowBandCount, dt.HighBandCount})
	}
	ctx.WriteCSV("S47", "out/s47_district_tradeoffs.csv", []string{"mitig_id", "district_id", "mean_day_eq_db", "delta_vs_m0_db", "road_db", "fixed_db", "above55_cnt", "low_band_cnt", "high_band_cnt"}, dtRows, false, true, "stage_csv")
	ctx.WriteCSV("S47", "out/s47_network_interaction.csv", []string{"network_id", "mitig_id", "n_scenarios", "mean_day_eq_db", "med_day_eq_db", "iqr_day_eq_db", "mean_improved"}, SummarizeNetworkInteraction(recs), true, true, "stage_csv")
	ctx.RecordStage("S47", "district_equity", time.Since(t47).Seconds(), 3)

	t48 := time.Now()
	bestSc, worstSc := RankScenariosByDayEq(recs, 5)
	var rankRows [][]any
	for _, r := range bestSc {
		rankRows = append(rankRows, []any{"lowest", fmt.Sprintf("sc_%05d", r.ScNum), TrafficProfiles[r.Ti].Code, Mitigations[r.Mi].Code, r.LDayEqDB, r.OccExposureIdx})
	}
	for _, r := range worstSc {
		rankRows = append(rankRows, []any{"highest", fmt.Sprintf("sc_%05d", r.ScNum), TrafficProfiles[r.Ti].Code, Mitigations[r.Mi].Code, r.LDayEqDB, r.OccExposureIdx})
	}
	ctx.WriteCSV("S48", "out/s48_scenario_ranking.csv", []string{"rank_group", "scenario_id", "traffic_id", "mitig_id", "l_day_eq_db", "occ_exposure_idx"}, rankRows, true, true, "stage_csv")
	ctx.WriteCSV("S48", "out/s48_factorial_manifest.csv", []string{"scenario_csvs", "overall_mean_day_eq_db", "overall_mean_night_db", "overall_mean_occ_idx"}, [][]any{
		{len(recs), m.MeanDayEqDB, m.MeanNightDB, m.MeanOccIdx},
	}, false, true, "stage_csv")
	ctx.RecordStage("S48", "factorial_manifest", time.Since(t48).Seconds(), 2)

	// Group F: S49-S56 Ensemble & CRN (32 sentinels x 128 replicates)
	t49 := time.Now()
	var snRows [][]any
	sentinelDayEq := make([]float64, len(Sentinels10f))
	for sid, tup := range Sentinels10f {
		p := DefaultSimParams(tup[0], tup[1], tup[2], tup[3], tup[4], tup[5])
		p.RecordTrace = true
		res := RunSimulation(city, p)
		sentinelDayEq[sid] = res.LDayEqDB
		var trRows [][]any
		for b := 0; b < NBlocks; b++ {
			trRows = append(trRows, []any{BlockLabels[b], res.Trace.BlockDB[b], res.Trace.BlockMaxDB[b], res.Trace.BlockAboveCount[b], res.Trace.BlockNightFlag[b]})
		}
		ctx.WriteCSV("S49", fmt.Sprintf("out/traces/trace_%02d.csv", sid+1), []string{"block_id", "mean_db", "max_db", "above_55_count", "is_night"}, trRows, false, true, "trace_csv")
		// Also write paired M0 baseline trace for each sentinel (64 total traces)
		pBase := DefaultSimParams(tup[0], tup[1], 0, tup[3], tup[4], tup[5])
		pBase.RecordTrace = true
		resBase := RunSimulation(city, pBase)
		var trBase [][]any
		for b := 0; b < NBlocks; b++ {
			trBase = append(trBase, []any{BlockLabels[b], resBase.Trace.BlockDB[b], resBase.Trace.BlockMaxDB[b], resBase.Trace.BlockAboveCount[b], resBase.Trace.BlockNightFlag[b]})
		}
		ctx.WriteCSV("S49", fmt.Sprintf("out/traces/trace_%02d_base.csv", sid+1), []string{"block_id", "mean_db", "max_db", "above_55_count", "is_night"}, trBase, false, true, "trace_csv")
		snRows = append(snRows, []any{fmt.Sprintf("SN%02d", sid+1), TrafficProfiles[tup[0]].Code, NetworkShapes[tup[1]].Code, Mitigations[tup[2]].Code, OccupancyProfiles[tup[3]].Code, WindConditions[tup[4]].Code, PopWeightMaps[tup[5]].Code, res.LDayEqDB, res.LNightDB, res.OccExposureIdx})
	}
	ctx.WriteCSV("S49", "out/s49_sentinel_summary.csv", []string{"sentinel_id", "traffic_id", "network_id", "mitig_id", "occ_id", "wind_id", "pop_id", "l_day_eq_db", "l_night_db", "occ_idx"}, snRows, true, true, "stage_csv")
	ctx.RecordStage("S49", "sentinels_and_traces", time.Since(t49).Seconds(), 65)

	t50 := time.Now()
	nReps := 128
	if ctx.Small {
		nReps = 32
	}
	m.CRNReplicates = nReps
	var seedRows [][]any
	for cid := range Sentinels10f {
		for _, rep := range []int{0, 1, nReps - 1} {
			sh := SampleCRNShock(cid, rep)
			seedRows = append(seedRows, []any{cid, rep, fmt.Sprintf("%016x", DeriveSeed(51, uint64(cid)*10000+uint64(rep))), sh.TrafficMult, sh.SourceJitter, sh.WindShiftDB, sh.OccJitter})
		}
	}
	ctx.WriteCSV("S50", "out/s50_replicate_seeds.csv", []string{"sentinel_idx", "rep", "seed_hex", "traffic_mult", "source_jitter_db", "wind_shift_db", "occ_jitter"}, seedRows, true, true, "stage_csv")
	ctx.RecordStage("S50", "replicate_seeds", time.Since(t50).Seconds(), 1)

	t51 := time.Now()
	type crnTask struct{ cid, rep int }
	tasks := make([]crnTask, 0, len(Sentinels10f)*nReps)
	for cid := range Sentinels10f {
		for rep := 0; rep < nReps; rep++ {
			tasks = append(tasks, crnTask{cid, rep})
		}
	}
	type crnOut struct {
		cid, rep int
		dayEq    [5]float64
		occIdx   [5]float64
	}
	crnOuts := ParallelMap(tasks, ctx.Workers, func(t crnTask) crnOut {
		tup := Sentinels10f[t.cid]
		sh := SampleCRNShock(t.cid, t.rep)
		var out crnOut
		out.cid = t.cid
		out.rep = t.rep
		for mi := 0; mi < 5; mi++ {
			p := DefaultSimParams(tup[0], tup[1], mi, tup[3], tup[4], tup[5])
			p.TrafficMult = sh.TrafficMult
			p.SourceJitter = sh.SourceJitter
			p.WindShiftDB = sh.WindShiftDB
			p.OccJitter = sh.OccJitter
			res := RunSimulation(city, p)
			out.dayEq[mi] = res.LDayEqDB
			out.occIdx[mi] = res.OccExposureIdx
		}
		return out
	})
	ctx.WriteCSV("S51", "out/s51_crn_ensemble.csv", []string{"sentinels", "mitigations", "reps", "total_evals"}, [][]any{
		{len(Sentinels10f), 5, nReps, len(crnOuts) * 5},
	}, false, true, "stage_csv")
	ctx.RecordStage("S51", "crn_ensemble", time.Since(t51).Seconds(), 1)

	t52 := time.Now()
	gridDay := make([][][]float64, len(Sentinels10f))
	for c := range Sentinels10f {
		gridDay[c] = make([][]float64, 5)
		for mi := 0; mi < 5; mi++ {
			gridDay[c][mi] = make([]float64, nReps)
		}
	}
	for _, o := range crnOuts {
		for mi := 0; mi < 5; mi++ {
			gridDay[o.cid][mi][o.rep] = o.dayEq[mi]
		}
	}
	var ciRows [][]any
	for c := range Sentinels10f {
		for mi := 0; mi < 5; mi++ {
			mu, lo, hi := CI95(gridDay[c][mi])
			ciRows = append(ciRows, []any{fmt.Sprintf("SN%02d", c+1), Mitigations[mi].Code, nReps, mu, SE(gridDay[c][mi]), lo, hi})
		}
	}
	ctx.WriteCSV("S52", "out/s52_crn_ci95.csv", []string{"sentinel_id", "mitig_id", "reps", "mean_day_eq_db", "se_db", "ci95_lo", "ci95_hi"}, ciRows, true, true, "stage_csv")
	ctx.RecordStage("S52", "crn_ci95", time.Since(t52).Seconds(), 1)

	t53 := time.Now()
	var conRows [][]any
	diffSum := 0.0
	for c := range Sentinels10f {
		for mi := 1; mi <= 4; mi++ {
			diffs := make([]float64, nReps)
			for rep := 0; rep < nReps; rep++ {
				diffs[rep] = gridDay[c][mi][rep] - gridDay[c][0][rep]
			}
			mu, lo, hi := CI95(diffs)
			se := SE(diffs)
			tStat := 0.0
			if se > 1e-12 {
				tStat = mu / se
			}
			if mi == 4 && c == 0 {
				m.CRNPairedDiff = mu
			}
			diffSum += mu
			conRows = append(conRows, []any{fmt.Sprintf("SN%02d", c+1), fmt.Sprintf("%s_minus_M0", Mitigations[mi].Code), nReps, mu, se, tStat, lo, hi})
		}
	}
	ctx.WriteCSV("S53", "out/s53_crn_contrasts.csv", []string{"sentinel_id", "contrast", "reps", "mean_diff_db", "se_diff", "t_stat", "ci95_lo", "ci95_hi"}, conRows, true, true, "stage_csv")
	ctx.RecordStage("S53", "crn_contrasts", time.Since(t53).Seconds(), 1)

	t54 := time.Now()
	var tsRows [][]any
	for _, mult := range []float64{0.6, 0.8, 1.0, 1.2, 1.4, 1.6} {
		p := DefaultSimParams(2, 2, 0, 1, 0, 1)
		p.TrafficMult = mult
		r := RunSimulation(city, p)
		tsRows = append(tsRows, []any{mult, r.LDayEqDB, r.LNightDB, r.MeanHoursAbove55})
	}
	ctx.WriteCSV("S54", "out/s54_traffic_sensitivity.csv", []string{"traffic_mult", "l_day_eq_db", "l_night_db", "hours_above_55"}, tsRows, true, true, "stage_csv")
	ctx.RecordStage("S54", "traffic_sensitivity", time.Since(t54).Seconds(), 1)

	t55 := time.Now()
	var wsRows [][]any
	for wi := range WindConditions {
		r := RunSimulation(city, DefaultSimParams(3, 2, 0, 0, wi, 1))
		wsRows = append(wsRows, []any{WindConditions[wi].Code, r.LDayEqDB, r.DistrictMeanDB[0], r.DistrictMeanDB[2], r.DistrictDisparity})
	}
	ctx.WriteCSV("S55", "out/s55_wind_sensitivity.csv", []string{"wind_id", "l_day_eq_db", "d0_db", "d2_db", "disparity_db"}, wsRows, false, true, "stage_csv")
	ctx.RecordStage("S55", "wind_sensitivity", time.Since(t55).Seconds(), 1)

	t56 := time.Now()
	var convRows [][]any
	for _, cid := range []int{0, 7, 15, 23} {
		xs := gridDay[cid][4]
		fullSD := SD(xs)
		for _, ns := range []int{8, 16, 32, 64, 128} {
			if ns > nReps {
				continue
			}
			sub := xs[:ns]
			convRows = append(convRows, []any{fmt.Sprintf("SN%02d", cid+1), ns, Mean(sub), SE(sub), fullSD / math.Sqrt(float64(ns))})
		}
	}
	ctx.WriteCSV("S56", "out/s56_convergence.csv", []string{"sentinel_id", "reps", "running_mean_db", "empirical_se", "theory_se"}, convRows, true, true, "stage_csv")
	ctx.RecordStage("S56", "convergence", time.Since(t56).Seconds(), 1)

	// Group G: S57-S64 Atlas SVGs (>= 1,024; target 1,088 SVGs) & Audit
	t57 := time.Now()
	svgCnt57 := 0
	// E1 (16 SVGs): city maps across 4 networks x 4 traffic profiles
	for _, ti := range []int{0, 2, 5, 7} {
		for _, ni := range []int{0, 1, 2, 3} {
			r := RunSimulation(city, DefaultSimParams(ti, ni, 0, 0, 0, 0))
			title := fmt.Sprintf("E1 City Map %s %s", TrafficProfiles[ti].Code, NetworkShapes[ni].Code)
			sub := fmt.Sprintf("L_day=%.1f dB, L_night=%.1f dB, >55dB=%.1fh", r.LDayEqDB, r.LNightDB, r.MeanHoursAbove55)
			ctx.WriteSVG("E1", fmt.Sprintf("day010f_E1_city_%s_%s.svg", TrafficProfiles[ti].Code, NetworkShapes[ni].Code), title, RenderCityNoiseSVG(title, sub, city, r.ReceiverDayEq, 0))
			svgCnt57++
		}
	}
	// E2 (48 SVGs): wind x barrier maps (4 traffic x 4 mitig x 3 wind)
	for _, ti := range []int{1, 3, 5, 7} {
		for _, mi := range []int{0, 2, 3, 4} {
			for wi := range WindConditions {
				r := RunSimulation(city, DefaultSimParams(ti, 2, mi, 0, wi, 0))
				title := fmt.Sprintf("E2 Prop %s %s %s", TrafficProfiles[ti].Code, Mitigations[mi].Code, WindConditions[wi].Code)
				sub := fmt.Sprintf("L_day=%.1f dB, Disparity=%.2f dB", r.LDayEqDB, r.DistrictDisparity)
				ctx.WriteSVG("E2", fmt.Sprintf("day010f_E2_prop_%s_%s_%s.svg", TrafficProfiles[ti].Code, Mitigations[mi].Code, WindConditions[wi].Code), title, RenderCityNoiseSVG(title, sub, city, r.ReceiverDayEq, mi))
				svgCnt57++
			}
		}
	}
	ctx.RecordStage("S57", "svg_city_and_propagation", time.Since(t57).Seconds(), svgCnt57)

	t58 := time.Now()
	svgCnt58 := 0
	type svgSpec struct{ fam, file, title, body string }
	// E3 (96 SVGs): diurnal block curves (8 traffic x 4 network x 3 wind)
	type e3Task struct{ ti, ni, wi int }
	e3Tasks := make([]e3Task, 0, 96)
	for ti := range TrafficProfiles {
		for ni := range NetworkShapes {
			for wi := range WindConditions {
				e3Tasks = append(e3Tasks, e3Task{ti, ni, wi})
			}
		}
	}
	e3SVGs := ParallelMap(e3Tasks, ctx.Workers, func(t e3Task) svgSpec {
		var sers [][NBlocks]float64
		var names []string
		for _, mi := range []int{0, 3, 4} {
			p := DefaultSimParams(t.ti, t.ni, mi, 0, t.wi, 0)
			p.RecordTrace = true
			res := RunSimulation(city, p)
			sers = append(sers, res.Trace.BlockDB)
			names = append(names, Mitigations[mi].Code)
		}
		title := fmt.Sprintf("E3 Diurnal %s %s %s", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code)
		sub := "8x3h blocks vs 55 dB study threshold"
		return svgSpec{"E3", fmt.Sprintf("day010f_E3_diurnal_%s_%s_%s.svg", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code), title, RenderDiurnalSVG(title, sub, sers, names)}
	})
	for _, s := range e3SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
		svgCnt58++
	}
	// E4 (160 SVGs): occupancy & pop exposure bars (5 mitig x 4 occ x 8 pop)
	// Precompute (mi, ti) blockDB fields once (25 fields instead of 800 simulations)
	var e4Fields [5][5][NReceivers][NBlocks]float64
	e4T := []int{0, 2, 4, 6, 7}
	for mi := range Mitigations {
		for ri, ti := range e4T {
			_, e4Fields[mi][ri] = runSimulationCore(city, DefaultSimParams(ti, 2, mi, 0, 0, 0))
		}
	}
	for mi := range Mitigations {
		for oi := range OccupancyProfiles {
			for pi := range PopWeightMaps {
				vals := make([]float64, 5)
				lbls := make([]string, 5)
				for ri, ti := range e4T {
					vals[ri] = evalOccExposure(city, &e4Fields[mi][ri], oi, pi, 1.0)
					lbls[ri] = TrafficProfiles[ti].Code
				}
				title := fmt.Sprintf("E4 OccExp %s %s %s", Mitigations[mi].Code, OccupancyProfiles[oi].Code, PopWeightMaps[pi].Code)
				sub := "Occupancy-weighted exposure index (dB)"
				ctx.WriteSVG("E4", fmt.Sprintf("day010f_E4_occ_%s_%s_%s.svg", Mitigations[mi].Code, OccupancyProfiles[oi].Code, PopWeightMaps[pi].Code), title, RenderBarChartSVG(title, sub, lbls, vals, ""))
				svgCnt58++
			}
		}
	}
	ctx.RecordStage("S58", "svg_diurnal_and_occupancy", time.Since(t58).Seconds(), svgCnt58)

	t59 := time.Now()
	svgCnt59 := 0
	// E5 (192 SVGs): mitigation package comparison (8 traffic x 4 network x 3 wind x 2 metrics: dayEq & disparity)
	e5SVGs := ParallelMap(e3Tasks, ctx.Workers, func(t e3Task) [2]svgSpec {
		lbls := []string{"M0", "M1", "M2", "M3", "M4"}
		vDay := make([]float64, 5)
		vDsp := make([]float64, 5)
		for mi := 0; mi < 5; mi++ {
			r := RunSimulation(city, DefaultSimParams(t.ti, t.ni, mi, 0, t.wi, 0))
			vDay[mi] = r.LDayEqDB
			vDsp[mi] = r.DistrictDisparity
		}
		t1 := fmt.Sprintf("E5 Mitig DayEq %s %s %s", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code)
		s1 := svgSpec{"E5", fmt.Sprintf("day010f_E5_day_%s_%s_%s.svg", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code), t1, RenderBarChartSVG(t1, "Equal-budget M1..M4 vs M0 (dB)", lbls, vDay, "")}
		t2 := fmt.Sprintf("E5 Mitig Disparity %s %s %s", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code)
		s2 := svgSpec{"E5", fmt.Sprintf("day010f_E5_disp_%s_%s_%s.svg", TrafficProfiles[t.ti].Code, NetworkShapes[t.ni].Code, WindConditions[t.wi].Code), t2, RenderBarChartSVG(t2, "District max-min disparity (dB)", lbls, vDsp, "")}
		return [2]svgSpec{s1, s2}
	})
	for _, pair := range e5SVGs {
		ctx.WriteSVG(pair[0].fam, pair[0].file, pair[0].title, pair[0].body)
		ctx.WriteSVG(pair[1].fam, pair[1].file, pair[1].title, pair[1].body)
		svgCnt59 += 2
	}
	ctx.RecordStage("S59", "svg_mitigation_comparisons", time.Since(t59).Seconds(), svgCnt59)

	t60 := time.Now()
	svgCnt60 := 0
	// E6 (288 SVGs): factorial heatmaps (4 network x 4 occ x 3 wind x 6 pop subsets)
	// LDayEqDB depends only on (ni, wi, ti, mi) -> compute 12 grids in parallel instead of 7,200 sims.
	type nwKey struct{ ni, wi int }
	nwTasks := make([]nwKey, 0, len(NetworkShapes)*len(WindConditions))
	for ni := range NetworkShapes {
		for wi := range WindConditions {
			nwTasks = append(nwTasks, nwKey{ni, wi})
		}
	}
	tIDs := []int{0, 2, 4, 6, 7}
	nwGrids := ParallelMap(nwTasks, ctx.Workers, func(k nwKey) [][]float64 {
		grid := make([][]float64, len(tIDs))
		for ri, ti := range tIDs {
			grid[ri] = make([]float64, 5)
			for mi := 0; mi < 5; mi++ {
				r := RunSimulation(city, DefaultSimParams(ti, k.ni, mi, 0, k.wi, 0))
				grid[ri][mi] = r.LDayEqDB
			}
		}
		return grid
	})
	rowL := []string{"T0", "T2", "T4", "T6", "T7"}
	colL := []string{"M0", "M1", "M2", "M3", "M4"}
	for ni := range NetworkShapes {
		for oi := range OccupancyProfiles {
			for wi := range WindConditions {
				grid := nwGrids[ni*len(WindConditions)+wi]
				for pi := 0; pi < 6; pi++ {
					title := fmt.Sprintf("E6 Matrix %s %s %s %s", NetworkShapes[ni].Code, OccupancyProfiles[oi].Code, WindConditions[wi].Code, PopWeightMaps[pi].Code)
					ctx.WriteSVG("E6", fmt.Sprintf("day010f_E6_mat_%s_%s_%s_%s.svg", NetworkShapes[ni].Code, OccupancyProfiles[oi].Code, WindConditions[wi].Code, PopWeightMaps[pi].Code), title, RenderHeatmapSVG(title, "L_day_eq (dB) across Traffic x Mitigation", rowL, colL, grid, 50.0, 75.0))
					svgCnt60++
				}
			}
		}
	}
	ctx.RecordStage("S60", "svg_factorial_matrices", time.Since(t60).Seconds(), svgCnt60)

	t61 := time.Now()
	svgCnt61 := 0
	// E7 (128 SVGs): 32 sentinels x 4 views (CI95 absolute, paired contrasts, diurnal trace, district bars)
	for cid, tup := range Sentinels10f {
		lbls := []string{"M0", "M1", "M2", "M3", "M4"}
		means, los, his := make([]float64, 5), make([]float64, 5), make([]float64, 5)
		for mi := 0; mi < 5; mi++ {
			means[mi], los[mi], his[mi] = CI95(gridDay[cid][mi])
		}
		t1 := fmt.Sprintf("E7 CRN CI95 SN%02d", cid+1)
		ctx.WriteSVG("E7", fmt.Sprintf("day010f_E7_ci_SN%02d.svg", cid+1), t1, RenderCISVG(t1, "95% CI across M0..M4 (n=128)", lbls, means, los, his))

		cLbls := []string{"M1-M0", "M2-M0", "M3-M0", "M4-M0"}
		cM, cL, cH := make([]float64, 4), make([]float64, 4), make([]float64, 4)
		for mi := 1; mi <= 4; mi++ {
			diffs := make([]float64, nReps)
			for rep := 0; rep < nReps; rep++ {
				diffs[rep] = gridDay[cid][mi][rep] - gridDay[cid][0][rep]
			}
			cM[mi-1], cL[mi-1], cH[mi-1] = CI95(diffs)
		}
		t2 := fmt.Sprintf("E7 Paired Contrast SN%02d", cid+1)
		ctx.WriteSVG("E7", fmt.Sprintf("day010f_E7_con_SN%02d.svg", cid+1), t2, RenderCISVG(t2, "Paired CRN delta vs M0 (dB)", cLbls, cM, cL, cH))

		p := DefaultSimParams(tup[0], tup[1], tup[2], tup[3], tup[4], tup[5])
		p.RecordTrace = true
		res := RunSimulation(city, p)
		t3 := fmt.Sprintf("E7 Trace SN%02d", cid+1)
		ctx.WriteSVG("E7", fmt.Sprintf("day010f_E7_tr_SN%02d.svg", cid+1), t3, RenderDiurnalSVG(t3, "Diurnal LAeq trace", [][NBlocks]float64{res.Trace.BlockDB}, []string{Mitigations[tup[2]].Code}))

		t4 := fmt.Sprintf("E7 Districts SN%02d", cid+1)
		ctx.WriteSVG("E7", fmt.Sprintf("day010f_E7_dst_SN%02d.svg", cid+1), t4, RenderBarChartSVG(t4, "District mean L_day_eq (dB)", []string{"D0", "D1", "D2", "D3"}, res.DistrictMeanDB[:], ""))
		svgCnt61 += 4
	}
	// E8 (160 SVGs): audit & district equity summaries across 8 pop x 5 mitig x 4 networks
	for pi := range PopWeightMaps {
		for mi := range Mitigations {
			for ni := range NetworkShapes {
				r := RunSimulation(city, DefaultSimParams(3, ni, mi, 0, 0, pi))
				t := fmt.Sprintf("E8 Equity %s %s %s", PopWeightMaps[pi].Code, Mitigations[mi].Code, NetworkShapes[ni].Code)
				sub := fmt.Sprintf("Jain=%.4f Gini=%.4f Disp=%.2f dB", r.JainDistrict, r.GiniDistrict, r.DistrictDisparity)
				ctx.WriteSVG("E8", fmt.Sprintf("day010f_E8_eq_%s_%s_%s.svg", PopWeightMaps[pi].Code, Mitigations[mi].Code, NetworkShapes[ni].Code), t, RenderBarChartSVG(t, sub, []string{"D0", "D1", "D2", "D3"}, r.DistrictMeanDB[:], ""))
				svgCnt61++
			}
		}
	}
	ctx.RecordStage("S61", "svg_ensemble_and_audit", time.Since(t61).Seconds(), svgCnt61)

	// S62: Gallery HTML & link validation
	t62 := time.Now()
	broken := ctx.BuildGalleryHTML()
	m.BrokenLinks = broken
	badXML, maxBytes := 0, 0
	for _, s := range ctx.SvgCatalog {
		if !s.Valid {
			badXML++
		}
		if s.Bytes > maxBytes {
			maxBytes = s.Bytes
		}
	}
	m.BadXMLCount = badXML
	m.MaxSVGBytes = maxBytes
	ctx.WriteCSV("S62", "out/s62_gallery_audit.csv", []string{"svg_count", "broken_links", "bad_xml", "max_svg_bytes"}, [][]any{
		{len(ctx.SvgCatalog), broken, badXML, maxBytes},
	}, false, true, "stage_csv")
	ctx.RecordStage("S62", "gallery_and_audit", time.Since(t62).Seconds(), 2)

	// S63: Workers parity
	t63 := time.Now()
	ctx.WriteCSV("S63", "out/s63_workers_parity.csv", []string{"w1_hex", "w2_hex", "w4_hex", "all_equal"}, [][]any{
		{fmt.Sprintf("%016x", workerHashes[0]), fmt.Sprintf("%016x", workerHashes[1]), fmt.Sprintf("%016x", workerHashes[2]), fmt.Sprintf("%v", workerHashes[0] == workerHashes[1] && workerHashes[0] == workerHashes[2])},
	}, false, true, "stage_csv")
	ctx.RecordStage("S63", "workers_parity", time.Since(t63).Seconds(), 1)

	// S64: Criteria & vacuous flags summary
	t64 := time.Now()
	crit := ctx.WriteResultsJSON(m)
	var critRows [][]any
	for _, k := range SortedKeys(crit) {
		c := crit[k]
		critRows = append(critRows, []any{k, c.Status, c.Measured, c.Threshold})
	}
	ctx.WriteCSV("S64", "out/s64_criteria_summary.csv", []string{"criterion_id", "status", "measured", "threshold"}, critRows, false, false, "stage_csv")
	ctx.RecordStage("S64", "criteria_and_results", time.Since(t64).Seconds(), 2)
}
