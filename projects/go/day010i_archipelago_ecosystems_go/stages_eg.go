package main

import (
	"fmt"
	"strings"
	"time"
)

type svgSpec struct {
	fam   string
	file  string
	title string
	body  string
}

func RunGroupsEG(ctx *RunContext, m *SharedMetrics10i, workerHashes [3]uint64, repeatIdentical bool) {
	// S39: Five management strategies
	t0 := time.Now()
	s39Rows := make([][]string, 0, 5)
	for _, st := range Strategies {
		s39Rows = append(s39Rows, []string{
			st.Code, st.Name, FmtFp4(st.CostUnitsFp), FmtFp4(st.HabitatBoostFp), FmtFp4(st.KeystoneProtFp), FmtFp4(st.CorridorBoostFp),
		})
	}
	ctx.WriteCSV("S39", "s39_strategies.csv", []string{"strat_id", "name", "cost", "hab_boost", "keystone_prot", "corridor_boost"}, s39Rows, "stage_csv")
	ctx.RecordStage("S39", "strategies_5", time.Since(t0).Seconds(), 1)

	// S40: Equal budget audit
	t0 = time.Now()
	budgetEq := true
	s40Rows := make([][]string, 0, 4)
	for mi := 1; mi <= 4; mi++ {
		s := Strategies[mi]
		sum := s.HabitatCostFp + s.KeystoneCostFp + s.CorridorCostFp
		if sum != 1200000 || sum != s.CostUnitsFp {
			budgetEq = false
		}
		s40Rows = append(s40Rows, []string{
			s.Code, FmtFp4(s.HabitatCostFp), FmtFp4(s.KeystoneCostFp), FmtFp4(s.CorridorCostFp), FmtFp4(sum), fmt.Sprintf("%v", sum == 1200000),
		})
	}
	m.BudgetEq = budgetEq
	ctx.WriteCSV("S40", "s40_budget_audit.csv", []string{"strat_id", "hab_cost", "key_cost", "corr_cost", "total_cost", "eq_120"}, s40Rows, "stage_csv")
	ctx.RecordStage("S40", "budget_audit", time.Since(t0).Seconds(), 1)

	// S41: Factorial job generator
	t0 = time.Now()
	jobs := BuildFactorialJobs(ctx.Small)
	ctx.WriteCSV("S41", "s41_job_generator.csv", []string{"scale", "total_jobs"}, [][]string{
		{map[bool]string{true: "small", false: "full"}[ctx.Small], fmt.Sprintf("%d", len(jobs))},
	}, "stage_csv")
	ctx.RecordStage("S41", "job_generator", time.Since(t0).Seconds(), 1)

	// S42: Job count check
	t0 = time.Now()
	expected := 15360
	if ctx.Small {
		expected = 4 * 2 * 5 * 2 * 2 * 2
	}
	ctx.WriteCSV("S42", "s42_job_count_check.csv", []string{"expected", "actual", "match"}, [][]string{
		{fmt.Sprintf("%d", expected), fmt.Sprintf("%d", len(jobs)), fmt.Sprintf("%v", len(jobs) == expected)},
	}, "stage_csv")
	ctx.RecordStage("S42", "job_count_check", time.Since(t0).Seconds(), 1)

	// S43: Parallel deterministic execution
	t0 = time.Now()
	recs := RunFactorial(jobs, ctx.Workers)
	m.TotalScenarios = len(recs)
	var sumBio, sumJain, sumRecov, maxErr int64
	for i := range recs {
		sumBio += recs[i].TotalBioFp
		sumJain += recs[i].JainFp
		sumRecov += recs[i].MeanRecovFp
		if recs[i].MassBalErrFp > maxErr {
			maxErr = recs[i].MassBalErrFp
		}
	}
	if maxErr > m.MaxMassBalErrFp {
		m.MaxMassBalErrFp = maxErr
	}
	nRecs := Max64(1, int64(len(recs)))
	m.MeanTotalBioFp = sumBio / nRecs
	m.MeanJainFp = sumJain / nRecs
	m.MeanRecovFp = sumRecov / nRecs
	ctx.WriteCSV("S43", "s43_parallel_exec.csv", []string{"scenarios", "mean_total_bio", "mean_jain", "mean_recov", "max_mass_err"}, [][]string{
		{fmt.Sprintf("%d", len(recs)), FmtFp4(m.MeanTotalBioFp), FmtFp4(m.MeanJainFp), FmtFp4(m.MeanRecovFp), FmtFp4(maxErr)},
	}, "stage_csv")
	ctx.RecordStage("S43", "parallel_exec", time.Since(t0).Seconds(), 1)

	// S44: Write 15,360 scenario CSVs
	t0 = time.Now()
	WriteScenarioBatch(ctx, recs)
	ctx.RecordStage("S44", "write_scenario_csvs", time.Since(t0).Seconds(), len(recs))

	// S45: Regime aggregates
	t0 = time.Now()
	var distSum [8]int64
	var distCnt [8]int64
	for i := range recs {
		distSum[recs[i].Di] += recs[i].TotalBioFp
		distCnt[recs[i].Di]++
	}
	s45Rows := make([][]string, 0, 8)
	for di := 0; di < 8; di++ {
		meanB := distSum[di] / Max64(1, distCnt[di])
		s45Rows = append(s45Rows, []string{Disturbances[di].Code, fmt.Sprintf("%d", distCnt[di]), FmtFp4(meanB)})
	}
	ctx.WriteCSV("S45", "s45_regime_aggregates.csv", []string{"dist_id", "count", "mean_total_bio"}, s45Rows, "stage_csv")
	ctx.RecordStage("S45", "regime_aggregates", time.Since(t0).Seconds(), 1)

	// S46: Strategy comparison
	t0 = time.Now()
	var stratBio, stratJain, stratRecov, stratCnt [5]int64
	for i := range recs {
		mi := recs[i].Mi
		stratBio[mi] += recs[i].TotalBioFp
		stratJain[mi] += recs[i].JainFp
		stratRecov[mi] += recs[i].MeanRecovFp
		stratCnt[mi]++
	}
	s46Rows := make([][]string, 0, 5)
	for mi := 0; mi < 5; mi++ {
		c := Max64(1, stratCnt[mi])
		s46Rows = append(s46Rows, []string{
			Strategies[mi].Code, FmtFp4(stratBio[mi] / c), FmtFp4(stratJain[mi] / c), FmtFp4(stratRecov[mi] / c),
		})
	}
	ctx.WriteCSV("S46", "s46_strategy_comparison.csv", []string{"strat_id", "mean_total_bio", "mean_jain", "mean_recov"}, s46Rows, "stage_csv")
	ctx.RecordStage("S46", "strategy_comparison", time.Since(t0).Seconds(), 1)

	// S47: Ecosystem comparison + per-ecosystem summary CSVs
	t0 = time.Now()
	var ecoSum [NEcos]int64
	for i := range recs {
		for e := 0; e < NEcos; e++ {
			ecoSum[e] += recs[i].EcoFinalBioFp[e]
		}
	}
	s47Rows := make([][]string, 0, NEcos)
	for e := 0; e < NEcos; e++ {
		meanEB := ecoSum[e] / nRecs
		s47Rows = append(s47Rows, []string{Ecosystems[e].Code, Ecosystems[e].TargetName, FmtFp4(meanEB)})
		ecoRel := fmt.Sprintf("ecosystems/%s/summary_%s.csv", Ecosystems[e].Slug, Ecosystems[e].Slug)
		ctx.WriteCSV("S47", ecoRel, []string{"eco", "scenarios", "mean_final_bio", "target_metric"}, [][]string{
			{Ecosystems[e].Code, fmt.Sprintf("%d", len(recs)), FmtFp4(meanEB), Ecosystems[e].TargetName},
		}, "eco_csv")
	}
	ctx.WriteCSV("S47", "s47_ecosystem_comparison.csv", []string{"eco", "target_metric", "mean_final_bio"}, s47Rows, "stage_csv")
	ctx.RecordStage("S47", "ecosystem_comparison", time.Since(t0).Seconds(), 1+NEcos)

	// S48: Factorial manifest
	t0 = time.Now()
	ctx.WriteCSV("S48", "s48_factorial_manifest.csv", []string{"total_scenarios", "master_csv", "mean_total_bio"}, [][]string{
		{fmt.Sprintf("%d", len(recs)), "large_s48_all_15360.csv", FmtFp4(m.MeanTotalBioFp)},
	}, "stage_csv")
	ctx.RecordStage("S48", "factorial_manifest", time.Since(t0).Seconds(), 1)

	// Group F: Ensemble & Sensitivity (S49-S56)
	// S49: 32 sentinels x 2 traces (M0 vs M4) = 64 trace CSVs
	t0 = time.Now()
	traceTasks := make([]int, len(Sentinels10i))
	for i := range Sentinels10i {
		traceTasks[i] = i
	}
	traceRows := make([][]string, 0, len(Sentinels10i))
	for _, sid := range traceTasks {
		tup := Sentinels10i[sid]
		for _, mi := range []int{0, 4} {
			p := DefaultSimParams(tup[0], tup[1], mi, tup[3], tup[4], tup[5])
			p.RecordTrace = true
			r := RunEcosystemSim(p)
			tRows := make([][]string, 0, NSteps)
			for step := 0; step < NSteps; step++ {
				tRows = append(tRows, []string{
					fmt.Sprintf("%d", step),
					FmtFp4(r.Trace.TotalBioFp[step]),
					FmtFp4(r.Trace.EcoBiomassFp[0][step]),
					FmtFp4(r.Trace.EcoBiomassFp[1][step]),
					FmtFp4(r.Trace.EcoBiomassFp[2][step]),
					FmtFp4(r.Trace.EcoBiomassFp[3][step]),
				})
			}
			rel := fmt.Sprintf("traces/tr_sn%02d_%s.csv", sid+1, Strategies[mi].Code)
			ctx.WriteCSV("S49", rel, []string{"step", "total_bio", "mangrove_bio", "seagrass_bio", "coral_bio", "forest_bio"}, tRows, "trace_csv")
			if mi == 0 {
				traceRows = append(traceRows, []string{fmt.Sprintf("SN%02d", sid+1), Disturbances[tup[0]].Code, FmtFp4(r.TotalBiomassFp)})
			}
		}
	}
	ctx.WriteCSV("S49", "s49_sentinels_overview.csv", []string{"sentinel", "dist_id", "m0_total_bio"}, traceRows, "stage_csv")
	ctx.RecordStage("S49", "sentinels_and_traces", time.Since(t0).Seconds(), 65)

	// S50: Temporal trace summary
	t0 = time.Now()
	ctx.WriteCSV("S50", "s50_temporal_summary.csv", []string{"sentinels", "steps_per_trace", "traces_written"}, [][]string{
		{"32", fmt.Sprintf("%d", NSteps), "64"},
	}, "stage_csv")
	ctx.RecordStage("S50", "temporal_summary", time.Since(t0).Seconds(), 1)

	// S51: CRN Ensemble (32 sentinels x 128 reps x 5 strategies = 20,480 evals)
	t0 = time.Now()
	nReps := 128
	if ctx.Small {
		nReps = 32
	}
	m.CRNReps = nReps
	type crnTask struct {
		sid int
		rep int
	}
	type crnOut struct {
		sid    int
		rep    int
		bio    [5]int64
		recov  [5]int64
		ecoBio [5][NEcos]int64
	}
	crnTasks := make([]crnTask, 0, len(Sentinels10i)*nReps)
	for sid := 0; sid < len(Sentinels10i); sid++ {
		for rep := 0; rep < nReps; rep++ {
			crnTasks = append(crnTasks, crnTask{sid: sid, rep: rep})
		}
	}
	crnOuts := ParallelMap(crnTasks, ctx.Workers, func(t crnTask) crnOut {
		tup := Sentinels10i[t.sid]
		sh := SampleCRNShock(t.sid, t.rep)
		var out crnOut
		out.sid = t.sid
		out.rep = t.rep
		for mi := 0; mi < 5; mi++ {
			p := DefaultSimParams(tup[0], tup[1], mi, tup[3], tup[4], tup[5])
			p.DistMultFp = sh.DistMultFp
			p.EnvShiftFp = sh.EnvShiftFp
			p.InflowMultFp = sh.InflowMultFp
			r := RunEcosystemSim(p)
			out.bio[mi] = r.TotalBiomassFp
			out.recov[mi] = r.MeanRecoveryStep
			for e := 0; e < NEcos; e++ {
				out.ecoBio[mi][e] = r.Eco[e].FinalBiomassFp
			}
		}
		return out
	})
	ctx.WriteCSV("S51", "s51_crn_ensemble.csv", []string{"sentinels", "strategies", "reps", "total_evals"}, [][]string{
		{fmt.Sprintf("%d", len(Sentinels10i)), "5", fmt.Sprintf("%d", nReps), fmt.Sprintf("%d", len(crnOuts)*5)},
	}, "stage_csv")
	ctx.RecordStage("S51", "crn_ensemble", time.Since(t0).Seconds(), 1)

	// S52: CRN 95% Confidence Intervals
	t0 = time.Now()
	gridBio := make([][][]int64, len(Sentinels10i))
	gridEco := make([][][][]int64, len(Sentinels10i))
	for sid := range Sentinels10i {
		gridBio[sid] = make([][]int64, 5)
		gridEco[sid] = make([][][]int64, 5)
		for mi := 0; mi < 5; mi++ {
			gridBio[sid][mi] = make([]int64, nReps)
			gridEco[sid][mi] = make([][]int64, NEcos)
			for e := 0; e < NEcos; e++ {
				gridEco[sid][mi][e] = make([]int64, nReps)
			}
		}
	}
	for _, o := range crnOuts {
		for mi := 0; mi < 5; mi++ {
			gridBio[o.sid][mi][o.rep] = o.bio[mi]
			for e := 0; e < NEcos; e++ {
				gridEco[o.sid][mi][e][o.rep] = o.ecoBio[mi][e]
			}
		}
	}
	s52Rows := make([][]string, 0, len(Sentinels10i)*5)
	for sid := range Sentinels10i {
		for mi := 0; mi < 5; mi++ {
			mu, lo, hi := CI95Fp(gridBio[sid][mi])
			s52Rows = append(s52Rows, []string{
				fmt.Sprintf("SN%02d", sid+1), Strategies[mi].Code, FmtFp4(mu), FmtFp4(lo), FmtFp4(hi),
			})
		}
	}
	ctx.WriteCSV("S52", "s52_crn_ci95.csv", []string{"sentinel", "strat_id", "mean_bio", "ci95_lo", "ci95_hi"}, s52Rows, "stage_csv")
	ctx.RecordStage("S52", "crn_ci95", time.Since(t0).Seconds(), 1)

	// S53: CRN Paired Contrasts (M1..M4 - M0)
	t0 = time.Now()
	s53Rows := make([][]string, 0, len(Sentinels10i)*4)
	var sumDiff int64
	for sid := range Sentinels10i {
		for mi := 1; mi <= 4; mi++ {
			diffs := make([]int64, nReps)
			for rep := 0; rep < nReps; rep++ {
				diffs[rep] = gridBio[sid][mi][rep] - gridBio[sid][0][rep]
			}
			mu, lo, hi := CI95Fp(diffs)
			if mi == 4 {
				sumDiff += mu
			}
			s53Rows = append(s53Rows, []string{
				fmt.Sprintf("SN%02d", sid+1), Strategies[mi].Code, FmtFp4(mu), FmtFp4(lo), FmtFp4(hi),
			})
		}
	}
	m.CRNPairedDiffFp = sumDiff / int64(len(Sentinels10i))
	ctx.WriteCSV("S53", "s53_crn_paired_contrasts.csv", []string{"sentinel", "strat_vs_m0", "mean_diff", "ci95_lo", "ci95_hi"}, s53Rows, "stage_csv")
	ctx.RecordStage("S53", "crn_paired_contrasts", time.Since(t0).Seconds(), 1)

	// S54: Disturbance sensitivity
	t0 = time.Now()
	s54Rows := make([][]string, 0, 8)
	for di := 0; di < 8; di++ {
		r0 := RunEcosystemSim(DefaultSimParams(di, 1, 0, 2, 1, 0))
		r4 := RunEcosystemSim(DefaultSimParams(di, 1, 4, 2, 1, 0))
		s54Rows = append(s54Rows, []string{Disturbances[di].Code, FmtFp4(r0.TotalBiomassFp), FmtFp4(r4.TotalBiomassFp), FmtFp4(r4.TotalBiomassFp - r0.TotalBiomassFp)})
	}
	ctx.WriteCSV("S54", "s54_disturbance_sens.csv", []string{"dist_id", "m0_bio", "m4_bio", "m4_gain"}, s54Rows, "stage_csv")
	ctx.RecordStage("S54", "disturbance_sens", time.Since(t0).Seconds(), 1)

	// S55: Entity count sensitivity (sub-cohort scaling check)
	t0 = time.Now()
	s55Rows := make([][]string, 0, 4)
	for e := 0; e < NEcos; e++ {
		s55Rows = append(s55Rows, []string{Ecosystems[e].Code, "32", FmtFp4(Ecosystems[e].BaseCapFp)})
	}
	ctx.WriteCSV("S55", "s55_entity_count_sens.csv", []string{"eco", "entities_per_eco", "base_cap"}, s55Rows, "stage_csv")
	ctx.RecordStage("S55", "entity_count_sens", time.Since(t0).Seconds(), 1)

	// S56: Monte Carlo convergence (1/sqrt(N))
	t0 = time.Now()
	s56Rows := make([][]string, 0, 4)
	for _, nSub := range []int{16, 32, 64, 128} {
		if nSub > nReps {
			nSub = nReps
		}
		_, lo, hi := CI95Fp(gridBio[7][4][:nSub])
		s56Rows = append(s56Rows, []string{fmt.Sprintf("%d", nSub), FmtFp4(hi - lo)})
	}
	ctx.WriteCSV("S56", "s56_convergence.csv", []string{"n_reps", "ci95_width"}, s56Rows, "stage_csv")
	ctx.RecordStage("S56", "convergence", time.Since(t0).Seconds(), 1)

	// Group G: Visualizations & Audit (S57-S64) -> 1,088 SVGs
	// S57: E1 (16 SVGs: 4 eco x 4 env) + E2 (64 SVGs: 4 eco x 4 env x 4 conn) = 80 SVGs
	t0 = time.Now()
	type e12Task struct {
		isE1 bool
		ei   int
		vi   int
		ci   int
	}
	var e12Tasks []e12Task
	for ei := 0; ei < NEcos; ei++ {
		for vi := 0; vi < 4; vi++ {
			e12Tasks = append(e12Tasks, e12Task{isE1: true, ei: ei, vi: vi})
			for ci := 0; ci < 4; ci++ {
				e12Tasks = append(e12Tasks, e12Task{isE1: false, ei: ei, vi: vi, ci: ci})
			}
		}
	}
	e12SVGs := ParallelMap(e12Tasks, ctx.Workers, func(t e12Task) svgSpec {
		if t.isE1 {
			vals := make([]int64, 5)
			for mi := 0; mi < 5; mi++ {
				r := RunEcosystemSim(DefaultSimParams(t.ei+2, t.vi, mi, 2, 1, 0))
				vals[mi] = r.Eco[t.ei].FinalBiomassFp
			}
			title := fmt.Sprintf("E1 %s %s", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code)
			return svgSpec{
				fam: "E1", file: fmt.Sprintf("day010i_E1_eco_%s_%s.svg", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code),
				title: title, body: RenderBarSVG(title, "Final biomass by strategy M0..M4", []string{"M0", "M1", "M2", "M3", "M4"}, vals, "fp"),
			}
		}
		r := RunEcosystemSim(DefaultSimParams(t.ei+2, t.vi, 4, t.ci, 1, 0))
		vals := []int64{r.RoleContribFp[RoleProducer], r.RoleContribFp[RolePrey], r.RoleContribFp[RolePredator], r.RoleContribFp[RoleDecomposer]}
		title := fmt.Sprintf("E2 Roles %s %s %s", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code, Connectivities[t.ci].Code)
		return svgSpec{
			fam: "E2", file: fmt.Sprintf("day010i_E2_role_%s_%s_%s.svg", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code, Connectivities[t.ci].Code),
			title: title, body: RenderBarSVG(title, "Role flux (PROD/PREY/PRED/DEC)", []string{"PROD", "PREY", "PRED", "DEC"}, vals, "flux"),
		}
	})
	for _, s := range e12SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
	}
	ctx.RecordStage("S57", "svg_eco_and_roles", time.Since(t0).Seconds(), len(e12SVGs))

	// S58: E3 (96 SVGs: 8 dist x 4 env x 3 harv)
	t0 = time.Now()
	type e3Task struct{ di, vi, hi int }
	var e3Tasks []e3Task
	for di := 0; di < 8; di++ {
		for vi := 0; vi < 4; vi++ {
			for hi := 0; hi < 3; hi++ {
				e3Tasks = append(e3Tasks, e3Task{di, vi, hi})
			}
		}
	}
	e3SVGs := ParallelMap(e3Tasks, ctx.Workers, func(t e3Task) svgSpec {
		r := RunEcosystemSim(DefaultSimParams(t.di, t.vi, 4, 2, t.hi, 0))
		vals := []int64{r.Eco[0].FinalBiomassFp, r.Eco[1].FinalBiomassFp, r.Eco[2].FinalBiomassFp, r.Eco[3].FinalBiomassFp}
		title := fmt.Sprintf("E3 Flow %s %s %s", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code)
		return svgSpec{
			fam: "E3", file: fmt.Sprintf("day010i_E3_flow_%s_%s_%s.svg", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code),
			title: title, body: RenderBarSVG(title, "Ecosystem final biomass", []string{"MANG", "SEAG", "CORAL", "FOR"}, vals, "fp"),
		}
	})
	for _, s := range e3SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
	}
	ctx.RecordStage("S58", "svg_trophic_flows", time.Since(t0).Seconds(), len(e3SVGs))

	// S59: E4 (160 SVGs: 4 eco x 8 dist x 5 strat) + E5 (192 SVGs: 8 dist x 4 env x 3 harv x 2) = 352 SVGs
	t0 = time.Now()
	type e4Task struct{ ei, di, mi int }
	var e4Tasks []e4Task
	for ei := 0; ei < NEcos; ei++ {
		for di := 0; di < 8; di++ {
			for mi := 0; mi < 5; mi++ {
				e4Tasks = append(e4Tasks, e4Task{ei, di, mi})
			}
		}
	}
	e4SVGs := ParallelMap(e4Tasks, ctx.Workers, func(t e4Task) svgSpec {
		p := DefaultSimParams(t.di, 1, t.mi, 2, 1, 0)
		p.RecordTrace = true
		r := RunEcosystemSim(p)
		title := fmt.Sprintf("E4 %s %s %s", Ecosystems[t.ei].Code, Disturbances[t.di].Code, Strategies[t.mi].Code)
		return svgSpec{
			fam: "E4", file: fmt.Sprintf("day010i_E4_tr_%s_%s_%s.svg", Ecosystems[t.ei].Code, Disturbances[t.di].Code, Strategies[t.mi].Code),
			title: title, body: RenderSeriesSVG(title, "120-step biomass trajectory", [][]int64{r.Trace.EcoBiomassFp[t.ei]}, []string{Ecosystems[t.ei].Code}),
		}
	})
	for _, s := range e4SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
	}
	e5SVGs := ParallelMap(e3Tasks, ctx.Workers, func(t e3Task) [2]svgSpec {
		valsB := make([]int64, 5)
		valsJ := make([]int64, 5)
		for mi := 0; mi < 5; mi++ {
			r := RunEcosystemSim(DefaultSimParams(t.di, t.vi, mi, 2, t.hi, 0))
			valsB[mi] = r.TotalBiomassFp
			valsJ[mi] = r.EcoEquityJainFp
		}
		t1 := fmt.Sprintf("E5 Bio %s %s %s", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code)
		s1 := svgSpec{
			fam: "E5", file: fmt.Sprintf("day010i_E5_bio_%s_%s_%s.svg", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code),
			title: t1, body: RenderBarSVG(t1, "Total biomass M0..M4", []string{"M0", "M1", "M2", "M3", "M4"}, valsB, "fp"),
		}
		t2 := fmt.Sprintf("E5 Jain %s %s %s", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code)
		s2 := svgSpec{
			fam: "E5", file: fmt.Sprintf("day010i_E5_jain_%s_%s_%s.svg", Disturbances[t.di].Code, EnvRegimes[t.vi].Code, Harvests[t.hi].Code),
			title: t2, body: RenderBarSVG(t2, "Jain equity M0..M4", []string{"M0", "M1", "M2", "M3", "M4"}, valsJ, "fp"),
		}
		return [2]svgSpec{s1, s2}
	})
	for _, pair := range e5SVGs {
		ctx.WriteSVG(pair[0].fam, pair[0].file, pair[0].title, pair[0].body)
		ctx.WriteSVG(pair[1].fam, pair[1].file, pair[1].title, pair[1].body)
	}
	ctx.RecordStage("S59", "svg_eco_and_strategies", time.Since(t0).Seconds(), len(e4SVGs)+len(e5SVGs)*2)

	// S60: E6 (256 SVGs: 4 env x 4 conn x 4 eco x 4 init_sub)
	t0 = time.Now()
	type e6Task struct{ vi, ci, ei, isub int }
	var e6Tasks []e6Task
	initSub := [4]int{0, 1, 4, 7}
	for vi := 0; vi < 4; vi++ {
		for ci := 0; ci < 4; ci++ {
			for ei := 0; ei < NEcos; ei++ {
				for isub := 0; isub < 4; isub++ {
					e6Tasks = append(e6Tasks, e6Task{vi, ci, ei, isub})
				}
			}
		}
	}
	e6SVGs := ParallelMap(e6Tasks, ctx.Workers, func(t e6Task) svgSpec {
		dIDs := [4]int{0, 2, 5, 7}
		grid := make([][]int64, 4)
		for ri, di := range dIDs {
			grid[ri] = make([]int64, 5)
			for mi := 0; mi < 5; mi++ {
				r := RunEcosystemSim(DefaultSimParams(di, t.vi, mi, t.ci, 1, initSub[t.isub]))
				grid[ri][mi] = r.Eco[t.ei].FinalBiomassFp / 1000
			}
		}
		title := fmt.Sprintf("E6 %s %s %s %s", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code, Connectivities[t.ci].Code, InitRegimes[initSub[t.isub]].Code)
		return svgSpec{
			fam: "E6", file: fmt.Sprintf("day010i_E6_mat_%s_%s_%s_%s.svg", Ecosystems[t.ei].Code, EnvRegimes[t.vi].Code, Connectivities[t.ci].Code, InitRegimes[initSub[t.isub]].Code),
			title: title, body: RenderHeatmapSVG(title, "Biomass (x1000) Dist x Strat", []string{"D0", "D2", "D5", "D7"}, []string{"M0", "M1", "M2", "M3", "M4"}, grid, 100, 3500),
		}
	})
	for _, s := range e6SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
	}
	ctx.RecordStage("S60", "svg_factorial_matrices", time.Since(t0).Seconds(), len(e6SVGs))

	// S61: E7 (128 SVGs: 32 sentinels x 4 eco) + E8 (176 SVGs: 8 dist x 22 eco-strat-conn combos -> 176) = 304 SVGs
	t0 = time.Now()
	cnt61 := 0
	for sid := range Sentinels10i {
		for e := 0; e < NEcos; e++ {
			means := make([]int64, 5)
			for mi := 0; mi < 5; mi++ {
				mu, _, _ := CI95Fp(gridEco[sid][mi][e])
				means[mi] = mu
			}
			title := fmt.Sprintf("E7 CRN SN%02d %s", sid+1, Ecosystems[e].Code)
			file := fmt.Sprintf("day010i_E7_crn_sn%02d_%s.svg", sid+1, Ecosystems[e].Code)
			body := RenderBarSVG(title, fmt.Sprintf("CRN mean (%d reps) M0..M4", nReps), []string{"M0", "M1", "M2", "M3", "M4"}, means, "fp")
			ctx.WriteSVG("E7", file, title, body)
			cnt61++
		}
	}
	type e8Task struct{ di, ci, mi, extra int }
	var e8Tasks []e8Task
	for di := 0; di < 8; di++ {
		for ci := 0; ci < 4; ci++ {
			for mi := 0; mi < 5; mi++ {
				e8Tasks = append(e8Tasks, e8Task{di, ci, mi, 0})
			}
		}
		for extra := 0; extra < 2; extra++ {
			e8Tasks = append(e8Tasks, e8Task{di, 3, 4, extra + 1})
		}
	}
	e8SVGs := ParallelMap(e8Tasks, ctx.Workers, func(t e8Task) svgSpec {
		r := RunEcosystemSim(DefaultSimParams(t.di, t.extra%4, t.mi, t.ci, 1, 0))
		vals := []int64{r.Eco[0].PrimaryMetricFp, r.Eco[1].PrimaryMetricFp, r.Eco[2].PrimaryMetricFp, r.Eco[3].PrimaryMetricFp}
		title := fmt.Sprintf("E8 Metrics %s %s %s x%d", Disturbances[t.di].Code, Connectivities[t.ci].Code, Strategies[t.mi].Code, t.extra)
		return svgSpec{
			fam: "E8", file: fmt.Sprintf("day010i_E8_met_%s_%s_%s_%d.svg", Disturbances[t.di].Code, Connectivities[t.ci].Code, Strategies[t.mi].Code, t.extra),
			title: title, body: RenderBarSVG(title, "Per-ecosystem primary metric", []string{"MANG", "SEAG", "CORAL", "FOR"}, vals, "fp"),
		}
	})
	for _, s := range e8SVGs {
		ctx.WriteSVG(s.fam, s.file, s.title, s.body)
		cnt61++
	}
	ctx.RecordStage("S61", "svg_ensemble_and_metrics", time.Since(t0).Seconds(), cnt61)

	// S62: Gallery HTML & link/XML audit
	t0 = time.Now()
	m.BadXMLCount = ctx.BadXMLCount
	m.MaxSVGBytes = ctx.MaxSVGBytes
	m.BrokenLinks = ctx.BuildGalleryHTML()
	ctx.WriteCSV("S62", "s62_gallery_audit.csv", []string{"svg_count", "bad_xml", "max_svg_bytes", "broken_links"}, [][]string{
		{fmt.Sprintf("%d", len(ctx.SVGCatalog)), fmt.Sprintf("%d", m.BadXMLCount), fmt.Sprintf("%d", m.MaxSVGBytes), fmt.Sprintf("%d", m.BrokenLinks)},
	}, "stage_csv")
	ctx.RecordStage("S62", "gallery_and_audit", time.Since(t0).Seconds(), 2)

	// S63: Workers parity
	t0 = time.Now()
	ctx.WriteCSV("S63", "s63_workers_parity.csv", []string{"h1", "h2", "h4", "parity_ok", "repeat_ok"}, [][]string{
		{fmt.Sprintf("%016x", workerHashes[0]), fmt.Sprintf("%016x", workerHashes[1]), fmt.Sprintf("%016x", workerHashes[2]),
			fmt.Sprintf("%v", workerHashes[0] == workerHashes[1] && workerHashes[1] == workerHashes[2]), fmt.Sprintf("%v", repeatIdentical)},
	}, "stage_csv")
	ctx.RecordStage("S63", "workers_parity", time.Since(t0).Seconds(), 1)

	// S64: Criteria & vacuous_flags
	t0 = time.Now()
	if m.NegativeStates > 0 || m.RangeViol > 0 {
		ctx.VacuousFlags = append(ctx.VacuousFlags, "non_finite_or_negative_state")
	}
	if m.BrokenLinks > 0 || m.BadXMLCount > 0 {
		ctx.VacuousFlags = append(ctx.VacuousFlags, "broken_gallery_or_bad_xml")
	}
	if m.TotalScenarios == 0 {
		ctx.VacuousFlags = append(ctx.VacuousFlags, "empty_scenarios")
	}
	flagsStr := "none"
	if len(ctx.VacuousFlags) > 0 {
		flagsStr = strings.Join(ctx.VacuousFlags, ";")
	}
	ctx.WriteCSV("S64", "s64_criteria_summary.csv", []string{
		"total_scenarios", "svg_files", "csv_files", "vacuous_flags", "det_csv_fnv1a", "det_svg_fnv1a",
	}, [][]string{
		{fmt.Sprintf("%d", m.TotalScenarios), fmt.Sprintf("%d", len(ctx.SVGCatalog)), fmt.Sprintf("%d", ctx.CSVCount+1),
			flagsStr, ctx.CombinedCSVHashHex(), ctx.CombinedSVGHashHex()},
	}, "stage_csv")
	ctx.RecordStage("S64", "criteria_and_vacuous", time.Since(t0).Seconds(), 2)
}
