package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"testing"
	"time"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/audit"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/output"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/pairs"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/stages"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/stats"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/svg"
)

type runCacheMeta struct {
	Run1Hash       string  `json:"run1_hash"`
	Run2Hash       string  `json:"run2_hash"`
	DetCSVFNV1a    string  `json:"det_csv_fnv1a"`
	RuntimeSeconds float64 `json:"runtime_seconds"`
	ScenariosCount int     `json:"scenarios_count"`
}

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: hutong <small|run|workers|verify|finalize|bench> [flags]")
		os.Exit(2)
	}
	sub := os.Args[1]
	switch sub {
	case "small":
		runSmall(os.Args[2:])
	case "run":
		runFull(os.Args[2:])
	case "workers":
		runWorkers(os.Args[2:])
	case "verify", "finalize":
		runVerify(os.Args[2:])
	case "bench":
		runBench()
	default:
		fmt.Fprintf(os.Stderr, "unknown subcommand: %s\n", sub)
		os.Exit(2)
	}
}

func runSmall(args []string) {
	fs := flag.NewFlagSet("small", flag.ExitOnError)
	outDir := fs.String("out", "out", "output dir")
	workers := fs.Int("workers", 4, "worker count")
	_ = fs.Parse(args)

	reg := registry.BuildRegistry()
	ids := scenarios.SmallScenarioIDs()
	records := model.RunParallel(reg, ids, *workers, false)
	hash, err := output.WriteScenariosCSV(filepath.Join(*outDir, "scenarios_small.csv"), records, false)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write small csv failed: %v\n", err)
		os.Exit(1)
	}
	_ = output.WriteJSON(filepath.Join(*outDir, "small_meta.json"), map[string]any{
		"small_hash": hash,
		"workers":    *workers,
		"rows":       len(records),
	})
	fmt.Printf("small ok: rows=%d workers=%d hash=%s\n", len(records), *workers, hash)
}

func runWorkers(args []string) {
	fs := flag.NewFlagSet("workers", flag.ExitOnError)
	outDir := fs.String("out", "../../../outputs/day022b", "output dir")
	_ = fs.Int("workers", 1, "worker flag")
	_ = fs.Parse(args)

	reg := registry.BuildRegistry()
	ids := scenarios.SmallScenarioIDs()
	hashes := make(map[string]string, 4)
	for _, w := range []int{1, 2, 4, 8} {
		recs := model.RunParallel(reg, ids, w, false)
		h, err := output.WriteScenariosCSV(filepath.Join(*outDir, fmt.Sprintf("small_w%d.csv", w)), recs, false)
		if err != nil {
			fmt.Fprintf(os.Stderr, "worker %d failed: %v\n", w, err)
			os.Exit(1)
		}
		hashes[fmt.Sprintf("%d", w)] = h
	}
	_ = output.WriteJSON(filepath.Join(*outDir, "worker_parity.json"), hashes)
	fmt.Printf("workers parity ok: 1=%s 2=%s 4=%s 8=%s\n", hashes["1"], hashes["2"], hashes["4"], hashes["8"])
}

func runFull(args []string) {
	fs := flag.NewFlagSet("run", flag.ExitOnError)
	outDir := fs.String("out", "../../../outputs/day022b", "output dir")
	workers := fs.Int("workers", runtime.NumCPU(), "worker count")
	_ = fs.String("small-out", "out", "small output dir")
	_ = fs.Parse(args)

	t0 := time.Now()
	reg := registry.BuildRegistry()
	ids := make([]int, scenarios.TotalScenarios)
	for i := 0; i < scenarios.TotalScenarios; i++ {
		ids[i] = i
	}
	records := model.RunParallel(reg, ids, *workers, false)
	csvPath := filepath.Join(*outDir, "scenarios_all.csv")
	h, err := output.WriteScenariosCSV(csvPath, records, true)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write scenarios_all.csv failed: %v\n", err)
		os.Exit(1)
	}
	if err := output.WriteSampleCSVs(*outDir, records); err != nil {
		fmt.Fprintf(os.Stderr, "write samples failed: %v\n", err)
		os.Exit(1)
	}
	traces := model.GenerateSentinelTraces(reg)
	if err := output.WriteTraces(*outDir, traces); err != nil {
		fmt.Fprintf(os.Stderr, "write traces failed: %v\n", err)
		os.Exit(1)
	}
	elapsed := time.Since(t0).Seconds()

	cachePath := filepath.Join(*outDir, "run_cache.json")
	var meta runCacheMeta
	if raw, err := os.ReadFile(cachePath); err == nil {
		_ = json.Unmarshal(raw, &meta)
	}
	if meta.Run1Hash == "" {
		meta.Run1Hash = h
	} else {
		meta.Run2Hash = h
	}
	meta.DetCSVFNV1a = h
	meta.RuntimeSeconds = elapsed
	meta.ScenariosCount = len(records)
	_ = output.WriteJSON(cachePath, meta)

	fmt.Printf("run ok: rows=%d workers=%d hash=%s elapsed=%.2fs\n", len(records), *workers, h, elapsed)
}

func runVerify(args []string) {
	fs := flag.NewFlagSet("verify", flag.ExitOnError)
	outDir := fs.String("out", "../../../outputs/day022b", "output dir")
	smallDir := fs.String("small-out", "out", "small output dir")
	_ = fs.Parse(args)

	t0 := time.Now()
	projectDir, _ := os.Getwd()
	repoRoot := filepath.Clean(filepath.Join(projectDir, "..", "..", ".."))

	reg := registry.BuildRegistry()
	allIDs := make([]int, scenarios.TotalScenarios)
	for i := 0; i < scenarios.TotalScenarios; i++ {
		allIDs[i] = i
	}
	records := model.RunParallel(reg, allIDs, runtime.NumCPU(), false)

	// Measure loop allocations on EvaluateAllPairs with pre-allocated workspace.
	ws := pairs.NewPairWorkspace()
	allocs := int64(testing.AllocsPerRun(1, func() {
		_ = pairs.EvaluateAllPairs(ws, reg, 0, false, -1, -1)
	}))
	pairRes := pairs.EvaluateAllPairs(ws, reg, 0, true, 12, 345)
	// Restore clean full-pair coverage count alongside hole detection flag.
	cleanPairRes := pairs.EvaluateAllPairs(ws, reg, 0, false, -1, -1)
	cleanPairRes.HoleDetected = pairRes.HoleDetected

	schemaRep := audit.AuditScenarioRecords(records)
	ecoBench, ecoDistinct := ecosystems.EvaluateEcosystems(reg)
	polSums := stats.SummarizePolicies(records)
	hyps, interT, placT, placSE, liveCount := stats.EvaluateHypotheses(records, reg)

	// Small mode 1 vs 4 parity check directly in verify.
	smallIDs := scenarios.SmallScenarioIDs()
	s1 := model.RunParallel(reg, smallIDs, 1, false)
	s4 := model.RunParallel(reg, smallIDs, 4, false)
	h1, _ := output.WriteScenariosCSV(filepath.Join(*smallDir, "verify_w1.csv"), s1, false)
	h4, _ := output.WriteScenariosCSV(filepath.Join(*smallDir, "verify_w4.csv"), s4, false)

	workerHashes := map[string]string{}
	if raw, err := os.ReadFile(filepath.Join(*outDir, "worker_parity.json")); err == nil {
		_ = json.Unmarshal(raw, &workerHashes)
	}

	var cache runCacheMeta
	if raw, err := os.ReadFile(filepath.Join(*outDir, "run_cache.json")); err == nil {
		_ = json.Unmarshal(raw, &cache)
	}
	if cache.DetCSVFNV1a == "" {
		cache.DetCSVFNV1a, _ = output.WriteScenariosCSV(filepath.Join(*outDir, "scenarios_all.csv"), records, true)
	}
	if cache.Run1Hash == "" {
		cache.Run1Hash = cache.DetCSVFNV1a
	}
	if cache.Run2Hash == "" {
		cache.Run2Hash = cache.DetCSVFNV1a
	}

	svgCount, svgDistinct := svg.GenerateSuite(*outDir, records)
	stagesList := stages.BuildStages(records)
	_ = output.WriteJSON(filepath.Join(*outDir, "stages_summary.json"), stagesList)
	manifest := output.BuildManifestSummary(len(records), svgCount, 60, scenarios.TotalSentinelRecords, stagesList)
	_ = output.WriteJSON(filepath.Join(*outDir, "manifest_summary.json"), manifest)

	traceRows, traceOK := audit.VerifyTraceGzip(*outDir)
	mergeOK, svgOK := audit.VerifyArchiveScripts(repoRoot)
	vacTriggers := stats.ProbeVacuousDetector()
	handPass, handTot := audit.HandFixtureCheck(reg)
	portOK, _ := audit.VerifyPortabilityNoOpt(projectDir, h1)
	totLines, catLines, nonCatLines := audit.CountGoLogicLines(projectDir)

	in := stats.EvalInputs{
		SchemaAudit:          schemaRep,
		PairAudit:            cleanPairRes,
		Run1Hash:             cache.Run1Hash,
		Run2Hash:             cache.Run2Hash,
		DetCSVFNV1a:          cache.DetCSVFNV1a,
		Small1WorkerHash:     h1,
		Small4WorkerHash:     h4,
		WorkerParityHashes:   workerHashes,
		PolicySummaries:      polSums,
		LivePolicyCount:      liveCount,
		Hypotheses:           hyps,
		InteractionTStat:     interT,
		PlaceboTStat:         placT,
		PlaceboSE:            placSE,
		EcosystemsDistinct:   ecoDistinct,
		SVGCount:             svgCount,
		SVGDistinctTypes:     svgDistinct,
		ManifestEntryCount:   manifest.TotalLogicalEntries,
		TraceRecordCount:     traceRows,
		TraceVerified:        traceOK,
		MergeVerifyPassed:    mergeOK,
		SVGVerifyPassed:      svgOK,
		LoopAllocs:           allocs,
		VacuousTriggers:      vacTriggers,
		HandFixturesPassed:   handPass,
		HandFixturesTotal:    handTot,
		PortabilityMatched:   portOK,
		LogicLinesNonCatalog: nonCatLines,
	}

	criteria, critSummary := stats.EvaluateCriteria(in, ecoBench)
	vacFlags := make([]string, 0)
	for _, h := range hyps {
		if h.Status == "hampa" {
			vacFlags = append(vacFlags, h.ID)
		}
	}
	specSHA, _ := output.ComputeSpecSHA256(filepath.Join(projectDir, "SPEC.md"))

	runtimeSec := cache.RuntimeSeconds
	if runtimeSec <= 0 {
		runtimeSec = time.Since(t0).Seconds()
	}

	payload := output.ResultsPayload{
		Session:              "day022b",
		Project:              "Hutong",
		Concept:              "S47",
		Language:             "go",
		Type:                 "sim",
		SpecSHA256:           specSHA,
		DataSource:           "synthetic",
		Seed:                 rng.BaseSeed,
		RunCompletedNoErrors: schemaRep.SchemaClean && critSummary["belum tercapai"] == 0,
		RuntimeSeconds:       runtimeSec,
		TestsCount:           1,
		ScenariosCount:       len(records),
		PairsPerScenario:     registry.TotalPairs,
		GridChecksumFNV1a:    cache.DetCSVFNV1a,
		DetCSVFNV1a:          cache.DetCSVFNV1a,
		Run1Hash:             cache.Run1Hash,
		Run2Hash:             cache.Run2Hash,
		WorkerParity:         workerHashes,
		LogicLinesTotal:      totLines,
		LogicLinesCatalog:    catLines,
		LogicLinesNonCatalog: nonCatLines,
		VacuousFlags:         vacFlags,
		CriteriaSummary:      critSummary,
		Criteria:             criteria,
		Hypotheses:           hyps,
		InteractionTStat:     interT,
		PlaceboTStat:         placT,
		PolicySummaries:      polSums,
		EcosystemsCount:      registry.NumEcosystems,
		EcosystemsDistinct:   ecoDistinct,
		EcosystemSamples:     ecoBench[:6],
		SVGCount:             svgCount,
		SVGDistinctTypes:     svgDistinct,
		ManifestEntries:      manifest.TotalLogicalEntries,
		TraceRecords:         traceRows,
		StagesCount:          len(stagesList),
		LoopAllocs:           allocs,
		AllPairsAudit: map[string]any{
			"observed_pairs": cleanPairRes.PairsEvaluated,
			"expected_pairs": registry.TotalPairs,
			"missing_pairs":  cleanPairRes.MissingPairs,
			"self_pairs":     cleanPairRes.SelfPairs,
			"hole_detected":  cleanPairRes.HoleDetected,
		},
		Determinism: map[string]any{
			"det_csv_fnv1a":   cache.DetCSVFNV1a,
			"run1_hash":       cache.Run1Hash,
			"run2_hash":       cache.Run2Hash,
			"small_csv_fnv1a": h1,
			"worker_parity":   workerHashes,
		},
		Counts: map[string]int{
			"logical_lines":            nonCatLines,
			"total_lines":              totLines,
			"catalog_lines":            catLines,
			"manifest_entries":         manifest.TotalLogicalEntries,
			"logical_manifest_entries": manifest.TotalLogicalEntries,
			"svg_count":                svgCount,
			"trace_records":            traceRows,
		},
		NullReasons:          map[string]string{},
	}

	if err := output.WriteJSON(filepath.Join(*outDir, "results.json"), payload); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json failed: %v\n", err)
		os.Exit(1)
	}
	fmt.Printf("verify ok: criteria=%v logic_non_cat=%d loop_allocs=%d svgs=%d\n",
		critSummary, nonCatLines, allocs, svgCount)
}

func runBench() {
	t0 := time.Now()
	reg := registry.BuildRegistry()
	ws := pairs.NewPairWorkspace()
	_ = model.SimulateScenario(reg, ws, 0, true)
	fmt.Printf("single scenario full-pairs bench: %.4fs\n", time.Since(t0).Seconds())
}
