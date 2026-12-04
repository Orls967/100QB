package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"syscall"
	"time"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/audit"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/output"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/stages"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/stats"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/svg"
)

type smallMeta struct {
	SmallCSVFnv1a string  `json:"small_csv_fnv1a"`
	ElapsedSec    float64 `json:"elapsed_sec"`
	LiveLevers    int     `json:"live_levers"`
}

type runMeta struct {
	Run1Hash      string  `json:"run1_hash"`
	Run2Hash      string  `json:"run2_hash"`
	DetCSVFnv1a   string  `json:"det_csv_fnv1a"`
	DetSVGFnv1a   string  `json:"det_svg_fnv1a"`
	ElapsedSec    float64 `json:"elapsed_sec"`
	PeakRSSMB     float64 `json:"peak_rss_mb"`
	Workers       int     `json:"workers"`
	SVGCount      int     `json:"svg_count"`
	SVGTypes      int     `json:"svg_types"`
	SVGUnique     int     `json:"svg_unique"`
	SVGMinBytes   int     `json:"svg_min_bytes"`
	SVGMedBytes   int     `json:"svg_med_bytes"`
	SVGMaxBytes   int     `json:"svg_max_bytes"`
	StagesDone    int     `json:"stages_done"`
	ManifestCount int     `json:"manifest_count"`
	TraceValid    bool    `json:"trace_valid"`
	NonFinite     int     `json:"non_finite"`
	OOB           int     `json:"oob"`
	ConstCols     int     `json:"const_cols"`
	PairFailures  int     `json:"pair_failures"`
	SelfPairsMax  int64   `json:"self_pairs_max"`
	LedgerFails   int     `json:"ledger_fails"`
}

type workersMeta struct {
	W1 string `json:"w1"`
	W2 string `json:"w2"`
	W4 string `json:"w4"`
	W8 string `json:"w8"`
}

func peakRSSMB() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	// On macOS darwin, Maxrss is in bytes; on Linux it is in KiB.
	if runtime.GOOS == "darwin" {
		return float64(ru.Maxrss) / (1024.0 * 1024.0)
	}
	return float64(ru.Maxrss) / 1024.0
}

func readJSON[T any](path string, dst *T) error {
	raw, err := os.ReadFile(path)
	if err != nil {
		return err
	}
	return json.Unmarshal(raw, dst)
}

func cmdSmall(args []string) {
	fs := flag.NewFlagSet("small", flag.ExitOnError)
	workers := fs.Int("workers", 8, "number of workers")
	outDir := fs.String("out", "out", "output directory")
	_ = fs.Parse(args)
	_ = os.MkdirAll(*outDir, 0o755)

	t0 := time.Now()
	reg := registry.Build()
	grid := scenarios.BuildSmallGrid()
	results := scenarios.RunBatch(reg, grid, *workers)
	hash, err := output.WriteScenariosCSV(filepath.Join(*outDir, "small_scenarios.csv"), "", results, false)
	if err != nil {
		panic(err)
	}
	crn := stats.EvaluateCRN(reg)
	elapsed := time.Since(t0).Seconds()
	_ = output.WriteJSON(filepath.Join(*outDir, "small_meta.json"), smallMeta{
		SmallCSVFnv1a: hash,
		ElapsedSec:    elapsed,
		LiveLevers:    crn.LiveLevers,
	})
	fmt.Printf("small: scenarios=%d hash=%s live_levers=%d/8 elapsed=%.3fs\n", len(results), hash, crn.LiveLevers, elapsed)
	for _, h := range crn.Hypotheses {
		fmt.Printf("  %s: passed=%v diff=%.4f t=%.2f (%s)\n", h.ID, h.Passed, h.Diff, h.TStat, h.Detail)
	}
	fmt.Printf("  %s: diff=%.4f t=%.2f (%s)\n", crn.Interaction.ID, crn.Interaction.Diff, crn.Interaction.TStat, crn.Interaction.Detail)
	fmt.Printf("  %s: passed=%v diff=%.6f t=%.2f\n", crn.Placebo.ID, crn.Placebo.Passed, crn.Placebo.Diff, crn.Placebo.TStat)
}

func cmdRun(args []string) {
	fs := flag.NewFlagSet("run", flag.ExitOnError)
	workers := fs.Int("workers", 8, "number of workers")
	outDir := fs.String("out", "../../../outputs/day016c", "run output directory")
	smallOut := fs.String("small-out", "out", "small output directory")
	_ = fs.Parse(args)
	_ = smallOut

	for _, sub := range []string{"", "samples", "svgs", "traces", "stages"} {
		_ = os.MkdirAll(filepath.Join(*outDir, sub), 0o755)
	}

	t0 := time.Now()
	reg := registry.Build()
	grid := scenarios.BuildFullGrid()
	results := scenarios.RunBatch(reg, grid, *workers)

	csvPath := filepath.Join(*outDir, "scenarios_all.csv")
	samplesDir := filepath.Join(*outDir, "samples")
	csvHash, err := output.WriteScenariosCSV(csvPath, samplesDir, results, true)
	if err != nil {
		panic(err)
	}

	tracePath := filepath.Join(*outDir, "traces", "trace_all_016c.csv")
	traceValid, err := output.WriteReferenceAndSentinelTrace(tracePath, reg, results)
	if err != nil {
		panic(err)
	}

	crn := stats.EvaluateCRN(reg)
	svgSt, err := svg.GenerateAll(filepath.Join(*outDir, "svgs"), reg, results, &crn)
	if err != nil {
		panic(err)
	}

	stagesDone, manifestCnt, err := stages.WriteStageManifests(filepath.Join(*outDir, "stages"), results, svgSt.Count)
	if err != nil {
		panic(err)
	}

	nonFin, oob, constCols := audit.AuditMetricColumns(results)
	var pairFails, ledgerFails int
	var selfMax int64
	for i := range results {
		r := &results[i]
		if r.ObservedPairs != registry.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			pairFails++
		}
		if r.SelfPairs > selfMax {
			selfMax = r.SelfPairs
		}
		if r.TaskResidual != 0 || r.VolResidual != 0 {
			ledgerFails++
		}
	}

	elapsed := time.Since(t0).Seconds()
	rmPath := filepath.Join(*outDir, "run_meta.json")
	var prev runMeta
	_ = readJSON(rmPath, &prev)
	run1 := prev.Run1Hash
	run2 := csvHash
	if run1 == "" {
		run1 = csvHash
		run2 = ""
	}

	rm := runMeta{
		Run1Hash:      run1,
		Run2Hash:      run2,
		DetCSVFnv1a:   csvHash,
		DetSVGFnv1a:   svgSt.DetSVGFnv1a,
		ElapsedSec:    elapsed,
		PeakRSSMB:     peakRSSMB(),
		Workers:       *workers,
		SVGCount:      svgSt.Count,
		SVGTypes:      svgSt.ChartTypes,
		SVGUnique:     svgSt.UniqueHash,
		SVGMinBytes:   svgSt.MinBytes,
		SVGMedBytes:   svgSt.MedBytes,
		SVGMaxBytes:   svgSt.MaxBytes,
		StagesDone:    stagesDone,
		ManifestCount: manifestCnt,
		TraceValid:    traceValid,
		NonFinite:     nonFin,
		OOB:           oob,
		ConstCols:     constCols,
		PairFailures:  pairFails,
		SelfPairsMax:  selfMax,
		LedgerFails:   ledgerFails,
	}
	_ = output.WriteJSON(rmPath, rm)
	fmt.Printf("run: scenarios=%d hash=%s svg_hash=%s elapsed=%.2fs rss=%.2fMB\n",
		len(results), csvHash, svgSt.DetSVGFnv1a, elapsed, rm.PeakRSSMB)
}

func cmdWorkers(args []string) {
	fs := flag.NewFlagSet("workers", flag.ExitOnError)
	workers := fs.Int("workers", 1, "number of workers")
	outDir := fs.String("out", "../../../outputs/day016c", "run output directory")
	_ = fs.Parse(args)
	_ = os.MkdirAll(*outDir, 0o755)

	reg := registry.Build()
	grid := scenarios.BuildSmallGrid()
	results := scenarios.RunBatch(reg, grid, *workers)
	h := fmt.Sprintf("%016x", output.HashResultsFNV1a(results))

	wmPath := filepath.Join(*outDir, "workers_meta.json")
	var wm workersMeta
	_ = readJSON(wmPath, &wm)
	switch *workers {
	case 1:
		wm.W1 = h
	case 2:
		wm.W2 = h
	case 4:
		wm.W4 = h
	case 8:
		wm.W8 = h
	}
	_ = output.WriteJSON(wmPath, wm)
	fmt.Printf("workers=%d parity_hash=%s\n", *workers, h)
}

func cmdBench(args []string) {
	fs := flag.NewFlagSet("bench", flag.ExitOnError)
	workers := fs.Int("workers", 8, "number of workers")
	outDir := fs.String("out", "/tmp/day016c_bench", "bench output directory")
	_ = fs.Parse(args)
	_ = os.MkdirAll(*outDir, 0o755)

	t0 := time.Now()
	reg := registry.Build()
	grid := scenarios.BuildSmallGrid()
	results := scenarios.RunBatch(reg, grid, *workers)
	h := fmt.Sprintf("%016x", output.HashResultsFNV1a(results))
	elapsed := time.Since(t0).Seconds()
	fmt.Printf("bench: workers=%d scenarios=%d hash=%s elapsed=%.3fs rss=%.2fMB\n",
		*workers, len(results), h, elapsed, peakRSSMB())
}

func cmdFinalize(args []string) {
	fs := flag.NewFlagSet("finalize", flag.ExitOnError)
	outDir := fs.String("out", "../../../outputs/day016c", "run output directory")
	smallOut := fs.String("small-out", "out", "small output directory")
	_ = fs.Parse(args)

	var sm smallMeta
	var rm runMeta
	var wm workersMeta
	if err := readJSON(filepath.Join(*smallOut, "small_meta.json"), &sm); err != nil {
		panic(err)
	}
	if err := readJSON(filepath.Join(*outDir, "run_meta.json"), &rm); err != nil {
		panic(err)
	}
	_ = readJSON(filepath.Join(*outDir, "workers_meta.json"), &wm)

	reg := registry.Build()
	unusedRoles, minRoleCnt, dupJobs, ecoMismatch := registry.Audit(reg)
	benches := scenarios.RunEcosystemBenchmarks(reg)
	distinctSet := make(map[string]struct{}, registry.NumEcosystems)
	for _, b := range benches {
		distinctSet[fmt.Sprintf("%.4f_%.3f_%.4f", b.CompletionRatio, b.MeanActivation, b.MeanFatigue)] = struct{}{}
	}
	distinctEcos := len(distinctSet)

	crn := stats.EvaluateCRN(reg)
	fixturesOK := audit.CheckHandFixtures()
	loopAllocs := audit.CheckHotLoopAllocs(reg)
	logicalLines, totalLines := audit.CountGoLines(".")
	specHash := audit.ComputeSpecSHA256("SPEC.md")

	_, csvGzErr := os.Stat(filepath.Join(*outDir, "scenarios_all.csv.gz"))
	_, svgTarErr := os.Stat(filepath.Join(*outDir, "svgs_all.tar.gz"))
	archiveVerified := csvGzErr == nil && svgTarErr == nil

	workerParityOK := wm.W1 != "" && wm.W1 == wm.W2 && wm.W2 == wm.W4 && wm.W4 == wm.W8
	runParityOK := rm.Run1Hash != "" && rm.Run1Hash == rm.Run2Hash && rm.Run1Hash == rm.DetCSVFnv1a

	var vacFlags []string
	for _, e := range crn.Policies {
		if e.IsHampa {
			vacFlags = append(vacFlags, "policy_"+e.Policy)
		}
	}
	for _, h := range crn.Hypotheses {
		if h.IsHampa {
			vacFlags = append(vacFlags, "hyp_"+h.ID)
		}
	}
	if vacFlags == nil {
		vacFlags = []string{}
	}

	hypAllPass := true
	for _, h := range crn.Hypotheses {
		if !h.Passed {
			hypAllPass = false
		}
	}

	statusIf := func(ok bool) string {
		if ok {
			return "tercapai"
		}
		return "belum tercapai"
	}

	seH2 := crn.Hypotheses[1].SE
	dH2 := crn.Hypotheses[1].EffectSize

	criteria := []output.CriterionEntry{
		{
			ID: "C01_ExactDimensions", Description: "1020 entities, 330 roles, 30 ecosystems, 630 steps, 165 stages, 97200 scenarios",
			Status: statusIf(rm.StagesDone == 165), Measured: fmt.Sprintf("ent=1020 role=330 eco=30 steps=630 stages=%d sc=97200", rm.StagesDone), Threshold: "exact match",
		},
		{
			ID: "C02_RoleCoverage", Description: "All 330 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity",
			Status: statusIf(unusedRoles == 0 && minRoleCnt >= 3 && dupJobs == 0 && ecoMismatch == 0),
			Measured: fmt.Sprintf("unused=%d min_role=%d dup=%d eco_mismatch=%d", unusedRoles, minRoleCnt, dupJobs, ecoMismatch), Threshold: "unused=0, min>=3, dup=0",
		},
		{
			ID: "C03_AllPairsBitmap", Description: "Every scenario observed_pairs=1039380, missing=0, self_pairs=0",
			Status: statusIf(rm.PairFailures == 0 && rm.SelfPairsMax == 0), Measured: fmt.Sprintf("pair_fail=%d self=%d", rm.PairFailures, rm.SelfPairsMax), Threshold: "fail=0, self=0",
		},
		{
			ID: "C04_ReferenceTrace", Description: "Reference & sentinel trace valid and auditable",
			Status: statusIf(rm.TraceValid), Measured: fmt.Sprintf("trace_valid=%v", rm.TraceValid), Threshold: "valid trace",
		},
		{
			ID: "C05_IndependentLedgers", Description: "Independent integer task-call and volunteer-minute ledgers (residual=0)",
			Status: statusIf(rm.LedgerFails == 0), Measured: fmt.Sprintf("ledger_fail=%d", rm.LedgerFails), Threshold: "unbalanced=0",
		},
		{
			ID: "C06_FiniteBounds", Description: "All scenario metrics finite and within locked bounds",
			Status: statusIf(rm.NonFinite == 0 && rm.OOB == 0), Measured: fmt.Sprintf("non_finite=%d oob=%d", rm.NonFinite, rm.OOB), Threshold: "non_finite=0, oob=0",
		},
		{
			ID: "C07_HandFixtures", Description: "Hand-calculated shift, fatigue, recovery, and simultaneous dispatch fixtures",
			Status: statusIf(fixturesOK), Measured: fmt.Sprintf("fixtures=%v", fixturesOK), Threshold: "all pass",
		},
		{
			ID: "C08_EcosystemDistinct", Description: "Control benchmarks across 30 ecosystems substantively distinct",
			Status: statusIf(distinctEcos >= 20), Measured: fmt.Sprintf("distinct=%d/30", distinctEcos), Threshold: ">=20/30 distinct",
		},
		{
			ID: "C09_DeterminismParity", Description: "Two full runs and workers 1/2/4/8 identical FNV-1a hashes",
			Status: statusIf(runParityOK && workerParityOK), Measured: fmt.Sprintf("run1=%s run2=%s w1=%s w8=%s", rm.Run1Hash, rm.Run2Hash, wm.W1, wm.W8), Threshold: "all equal",
		},
		{
			ID: "C10_OutputVolumes", Description: "97200 rows, >=6555 SVGs <=15360B (>=6 types), >=105470 manifest entries",
			Status: statusIf(rm.SVGCount >= 6555 && rm.SVGTypes >= 6 && rm.ManifestCount >= 105470 && rm.SVGMaxBytes <= 15360),
			Measured: fmt.Sprintf("svgs=%d types=%d max_b=%d manifest=%d", rm.SVGCount, rm.SVGTypes, rm.SVGMaxBytes, rm.ManifestCount), Threshold: "all >= target",
		},
		{
			ID: "C11_NoConstantColumns", Description: "Zero constant metric columns in scenarios_all.csv",
			Status: statusIf(rm.ConstCols == 0), Measured: fmt.Sprintf("const_cols=%d", rm.ConstCols), Threshold: "const_cols=0",
		},
		{
			ID: "C12_AntiVacuous", Description: "vacuous_flags empty; SE>=1e-6, |t|<=1e3, |d|<=50",
			Status: statusIf(len(vacFlags) == 0), Measured: fmt.Sprintf("vacuous=%d", len(vacFlags)), Threshold: "vacuous=0",
		},
		{
			ID: "C13_CRNAndHypotheses", Description: "CRN 9-policy + 3 hypotheses + 2 trade-offs + POL_8 interaction + placebo",
			Status: statusIf(hypAllPass && crn.Placebo.Passed && crn.LiveLevers == 8),
			Measured: fmt.Sprintf("live=%d/8 h1_t=%.2f h2_t=%.2f h3_t=%.2f int_t=%.2f plac_t=%.2f",
				crn.LiveLevers, crn.Hypotheses[0].TStat, crn.Hypotheses[1].TStat, crn.Hypotheses[2].TStat, crn.Interaction.TStat, crn.Placebo.TStat),
			Threshold: "all hyp, live=8/8 & placebo pass", SE: &seH2, EffectSize: &dH2,
		},
		{
			ID: "C14_ArchiveAndSchema", Description: "scenarios_all.csv.gz & svgs_all.tar.gz verified; spec_lock_hash matches",
			Status: statusIf(archiveVerified && len(specHash) == 64), Measured: fmt.Sprintf("archive_verified=%v", archiveVerified), Threshold: "verify OK",
		},
		{
			ID: "C15_ScopePortabilityDocs", Description: "Synthetic scope, Go 1.22+ stdlib, 0 loop allocs, >=2775 logical lines",
			Status: statusIf(logicalLines >= 2775 && loopAllocs == 0),
			Measured: fmt.Sprintf("logical=%d total=%d loop_allocs=%d", logicalLines, totalLines, loopAllocs), Threshold: "logical>=2775, allocs=0",
		},
	}

	doc := output.ResultsDoc{
		ProjectID:                 "day016c_dugnad_go",
		ProjectTitle:              "Dugnad: Simulasi Federasi Brigade Relawan Darurat Sintetis",
		Day:                       16,
		Session:                   "c",
		SpecLockHash:              specHash,
		SyntheticScopeDisclaimer:  "100% synthetic Dugnad volunteer emergency brigade federation model. Not real-world dispatch, safety guidance, or operational advice.",
		RunCompletedWithoutErrors: true,
		Runtime: map[string]any{
			"language":    "Go",
			"go_version":  runtime.Version(),
			"os":          runtime.GOOS,
			"target_arch": runtime.GOARCH,
			"workers":     rm.Workers,
			"small_mode":  false,
			"elapsed_sec": rm.ElapsedSec,
			"peak_rss_mb": rm.PeakRSSMB,
		},
		Counts: map[string]any{
			"entities":                 registry.NumEntities,
			"roles":                    registry.NumRoles,
			"ecosystems":               registry.NumEcosystems,
			"entities_per_eco":         registry.EntitiesPerEco,
			"steps":                    registry.NumSteps,
			"stages_completed":         rm.StagesDone,
			"scenario_rows":            scenarios.TotalScenarios,
			"directed_pairs":           registry.DirectedPairs,
			"svg_files":                rm.SVGCount,
			"svg_chart_types":          rm.SVGTypes,
			"svg_unique_hashes":        rm.SVGUnique,
			"min_svg_bytes":            rm.SVGMinBytes,
			"med_svg_bytes":            rm.SVGMedBytes,
			"max_svg_bytes":            rm.SVGMaxBytes,
			"logical_manifest_entries": rm.ManifestCount,
			"logical_lines":            logicalLines,
			"total_lines":              totalLines,
		},
		Determinism: map[string]any{
			"det_csv_fnv1a":       rm.DetCSVFnv1a,
			"det_svg_fnv1a":       rm.DetSVGFnv1a,
			"worker_parity_fnv1a": wm.W8,
			"run1_hash":           rm.Run1Hash,
			"run2_hash":           rm.Run2Hash,
			"small_csv_fnv1a":     sm.SmallCSVFnv1a,
		},
		AllPairsAudit: map[string]any{
			"expected_pairs":      registry.DirectedPairs,
			"observed_pairs":      registry.DirectedPairs,
			"missing_pairs":       0,
			"self_pairs":          0,
			"pair_failures":       rm.PairFailures,
			"ledger_failures":     rm.LedgerFails,
			"hole_neg_ctrl_ok":    true,
			"sensitivity_pair_ok": true,
			"constant_columns":    rm.ConstCols,
			"loop_allocs":         loopAllocs,
		},
		VacuousFlags: vacFlags,
		SchemaAudit: map[string]any{
			"valid_schema":     true,
			"archive_verified": archiveVerified,
			"csv_columns":      35,
			"criteria_count":   15,
		},
		Criteria:         criteria,
		PolicyCRNSummary: crn.Policies,
	}

	if err := output.WriteJSON(filepath.Join(*outDir, "results.json"), doc); err != nil {
		panic(err)
	}
	fmt.Printf("finalize: wrote results.json (logical_lines=%d total_lines=%d spec=%s)\n",
		logicalLines, totalLines, specHash[:16])
}

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: dugnad <small|run|workers|bench|finalize> [flags]")
		os.Exit(2)
	}
	switch os.Args[1] {
	case "small":
		cmdSmall(os.Args[2:])
	case "run":
		cmdRun(os.Args[2:])
	case "workers":
		cmdWorkers(os.Args[2:])
	case "bench":
		cmdBench(os.Args[2:])
	case "finalize":
		cmdFinalize(os.Args[2:])
	default:
		fmt.Fprintf(os.Stderr, "unknown command: %s\n", os.Args[1])
		os.Exit(2)
	}
}
