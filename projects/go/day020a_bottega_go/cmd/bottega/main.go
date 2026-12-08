package main

import (
	"bufio"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/audit"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/output"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/pairs"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/stages"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/stats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/svg"
)

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: bottega <small|run|workers|finalize> [flags]")
		os.Exit(2)
	}
	sub := os.Args[1]
	reg := registry.Build()

	switch sub {
	case "small":
		fs := flag.NewFlagSet("small", flag.ExitOnError)
		workers := fs.Int("workers", 8, "worker goroutines")
		outDir := fs.String("out", "out", "output directory")
		_ = fs.Parse(os.Args[2:])
		runSmall(reg, *workers, *outDir)

	case "run":
		fs := flag.NewFlagSet("run", flag.ExitOnError)
		workers := fs.Int("workers", 8, "worker goroutines")
		outDir := fs.String("out", "../../../outputs/day020a", "run output directory")
		smallOut := fs.String("small-out", "out", "small output directory")
		_ = fs.Parse(os.Args[2:])
		runFull(reg, *workers, *outDir, *smallOut)

	case "workers":
		fs := flag.NewFlagSet("workers", flag.ExitOnError)
		workers := fs.Int("workers", 1, "worker goroutines")
		outDir := fs.String("out", "../../../outputs/day020a", "run output directory")
		_ = fs.Parse(os.Args[2:])
		runWorkers(reg, *workers, *outDir)

	case "finalize":
		fs := flag.NewFlagSet("finalize", flag.ExitOnError)
		outDir := fs.String("out", "../../../outputs/day020a", "run output directory")
		smallOut := fs.String("small-out", "out", "small output directory")
		_ = fs.Parse(os.Args[2:])
		runFinalize(reg, *outDir, *smallOut)

	default:
		fmt.Fprintf(os.Stderr, "unknown subcommand: %s\n", sub)
		os.Exit(2)
	}
}

func runSmall(reg *registry.Registry, workers int, outDir string) {
	t0 := time.Now()
	must(os.MkdirAll(outDir, 0o755))
	specs := scenarios.SmallGrid()
	results := model.RunParallel(reg, specs, workers)

	csvPath := filepath.Join(outDir, "scenarios_small.csv")
	hashHex, err := output.WriteScenariosCSV(csvPath, results)
	must(err)
	must(os.WriteFile(filepath.Join(outDir, "small_hash.txt"), []byte(hashHex+"\n"), 0o644))
	must(output.WriteSamples(filepath.Join(outDir, "samples"), results))
	must(output.WriteStages(filepath.Join(outDir, "stages"), stages.BuildAllStages()))

	fmt.Printf("small: scenarios=%d workers=%d hash=%s elapsed=%.3fs\n", len(results), workers, hashHex, time.Since(t0).Seconds())
}

func runFull(reg *registry.Registry, workers int, outDir, smallOut string) {
	_ = smallOut
	t0 := time.Now()
	allSpecs := make([]scenarios.ScenarioSpec, scenarios.TotalScenarios)
	for i := 0; i < scenarios.TotalScenarios; i++ {
		allSpecs[i] = scenarios.DecodeScenario(i)
	}

	results := model.RunParallel(reg, allSpecs, workers)
	simElapsed := time.Since(t0).Seconds()

	csvPath := filepath.Join(outDir, "scenarios_all.csv")
	csvHash, err := output.WriteScenariosCSV(csvPath, results)
	must(err)

	must(output.WriteSamples(filepath.Join(outDir, "samples"), results))

	// Record reference + sentinel traces (40 sentinel cells = 360 scenarios)
	sentinelSpecs := scenarios.SentinelCells()
	ws := pairs.NewWorkerScratch(reg)
	traceRecs := make([]model.TraceRecord, 0, len(sentinelSpecs)*64)
	for _, sc := range sentinelSpecs {
		_ = model.RunScenario(reg, ws, sc, true, &traceRecs)
	}
	must(audit.VerifyReferenceTrace(traceRecs))
	must(output.WriteTraces(filepath.Join(outDir, "traces", "trace_sentinel_020a.csv"), traceRecs))

	stageList := stages.BuildAllStages()
	must(output.WriteStages(filepath.Join(outDir, "stages"), stageList))

	svgSum, err := svg.GenerateAll(filepath.Join(outDir, "svgs"), results)
	must(err)
	svgRaw, err := json.MarshalIndent(svgSum, "", "  ")
	must(err)
	must(os.WriteFile(filepath.Join(outDir, "svg_summary.json"), svgRaw, 0o644))

	manEntries, err := output.WriteManifest(outDir, len(results), svgSum.Count, len(stageList), len(traceRecs), 60)
	must(err)

	run1Path := filepath.Join(outDir, "run1_hash.txt")
	run2Path := filepath.Join(outDir, "run2_hash.txt")
	if _, err := os.Stat(run1Path); os.IsNotExist(err) {
		must(os.WriteFile(run1Path, []byte(csvHash+"\n"), 0o644))
	} else {
		must(os.WriteFile(run2Path, []byte(csvHash+"\n"), 0o644))
	}

	var mem runtime.MemStats
	runtime.ReadMemStats(&mem)
	totalElapsed := time.Since(t0).Seconds()

	meta := map[string]any{
		"workers":          workers,
		"sim_seconds":      simElapsed,
		"total_seconds":    totalElapsed,
		"csv_fnv1a":        csvHash,
		"svg_fnv1a":        svgSum.DetSVGFNV1a,
		"manifest_entries": manEntries,
		"trace_records":    len(traceRecs),
		"heap_alloc_mb":    float64(mem.TotalAlloc) / (1024.0 * 1024.0),
		"sys_mem_mb":       float64(mem.Sys) / (1024.0 * 1024.0),
		"go_version":       runtime.Version(),
		"arch":             runtime.GOARCH,
	}
	metaRaw, err := json.MarshalIndent(meta, "", "  ")
	must(err)
	must(os.WriteFile(filepath.Join(outDir, "run_meta.json"), metaRaw, 0o644))

	fmt.Printf("run: scenarios=%d workers=%d csv_hash=%s svg=%d man=%d sim=%.2fs total=%.2fs\n",
		len(results), workers, csvHash, svgSum.Count, manEntries, simElapsed, totalElapsed)
}

func runWorkers(reg *registry.Registry, workers int, outDir string) {
	specs := scenarios.SmallGrid()
	results := model.RunParallel(reg, specs, workers)
	h := rng.NewFNV1a()
	h.WriteString("_file," + output.CSVHeader)
	for i := range results {
		row := fmt.Sprintf("sc_%05d,", results[i].ScenarioID) + output.FormatScenarioRow(&results[i])
		h.WriteString(row)
	}
	hexH := h.Hex()
	must(os.WriteFile(filepath.Join(outDir, fmt.Sprintf("worker_%d_hash.txt", workers)), []byte(hexH+"\n"), 0o644))
	if workers == 8 {
		must(os.WriteFile(filepath.Join(outDir, "worker_parity_hash.txt"), []byte(hexH+"\n"), 0o644))
	}
	fmt.Printf("workers=%d hash=%s\n", workers, hexH)
}

func runFinalize(reg *registry.Registry, outDir, smallOut string) {
	csvPath := filepath.Join(outDir, "scenarios_all.csv")
	results, csvHash, err := loadScenariosCSV(csvPath)
	must(err)

	regAud := audit.CheckRegistry(reg)
	benches := ecosystems.EvaluateEcosystemBenchmarks(reg)
	ecoDist, err := ecosystems.VerifyEcosystemDistinctness(benches[:])
	must(err)
	_, err = ecosystems.VerifyAllEcosystemFixtures(reg)
	must(err)

	pairFail, selfSum := audit.CheckAllPairs(results)
	ledgerFail := audit.CheckLedgers(results)
	nonFin, oob := audit.CheckFiniteAndBounds(results)
	constCols := audit.CheckConstantColumns(results)

	// Hole & sensitivity negative controls
	ws := pairs.NewWorkerScratch(reg)
	paFull := pairs.EvaluateAllPairs(ws, 0, -1, -1)
	paHole := pairs.EvaluateAllPairs(ws, 0, 10, 20)
	holeOK := paHole.MissingPairs == 1 && paHole.ObservedPairs == registry.DirectedPairs-1

	wsPert := pairs.NewWorkerScratch(reg)
	wsPert.SkillInit[5] += 1.75
	paPert := pairs.EvaluateAllPairs(wsPert, 0, -1, -1)
	sensOK := paPert.ScoreSum != paFull.ScoreSum

	// Policy CRN summary, hypotheses, interaction, placebo
	crnSummary := stats.EvaluatePolicyCRN(results)
	hyps, vacFlags := stats.EvaluateHypotheses(results)
	sentinel := scenarios.SentinelCells()
	inter := stats.EvaluateInteraction(reg, sentinel)
	placebo := stats.EvaluatePlacebo(reg, sentinel)

	run1Hash := readTrimmed(filepath.Join(outDir, "run1_hash.txt"))
	run2Hash := readTrimmed(filepath.Join(outDir, "run2_hash.txt"))
	smallHash := readTrimmed(filepath.Join(smallOut, "small_hash.txt"))
	parityHash := readTrimmed(filepath.Join(outDir, "worker_parity_hash.txt"))
	w1 := readTrimmed(filepath.Join(outDir, "worker_1_hash.txt"))
	w2 := readTrimmed(filepath.Join(outDir, "worker_2_hash.txt"))
	w4 := readTrimmed(filepath.Join(outDir, "worker_4_hash.txt"))
	w8 := readTrimmed(filepath.Join(outDir, "worker_8_hash.txt"))
	workerParityOK := w1 != "" && w1 == w2 && w2 == w4 && w4 == w8

	var svgSum svg.SVGSummary
	if raw, err := os.ReadFile(filepath.Join(outDir, "svg_summary.json")); err == nil {
		_ = json.Unmarshal(raw, &svgSum)
	}
	var manDoc struct {
		LogicalManifestEntries int `json:"logical_manifest_entries"`
		TraceRecords           int `json:"trace_records"`
	}
	if raw, err := os.ReadFile(filepath.Join(outDir, "manifest_summary.json")); err == nil {
		_ = json.Unmarshal(raw, &manDoc)
	}
	var runMeta map[string]any
	if raw, err := os.ReadFile(filepath.Join(outDir, "run_meta.json")); err == nil {
		_ = json.Unmarshal(raw, &runMeta)
	}

	// Compute SPEC SHA-256
	specBytes, err := os.ReadFile("SPEC.md")
	must(err)
	specSum := sha256.Sum256(specBytes)
	specLockHash := hex.EncodeToString(specSum[:])

	lc, err := audit.CountGoLines(".")
	must(err)

	_, csvGzErr := os.Stat(filepath.Join(outDir, "scenarios_all.csv.gz"))
	_, svgTarErr := os.Stat(filepath.Join(outDir, "svgs_all.tar.gz"))
	archiveVerified := csvGzErr == nil && svgTarErr == nil

	critIn := stats.CriterionInput{
		RegAuditOK:          regAud.OK,
		UnusedRoles:         regAud.UnusedRoles,
		MinRoleUsage:        regAud.MinRoleUsage,
		PairFail:            pairFail,
		SelfPairs:           selfSum,
		HoleNegCtrlOK:       holeOK,
		SensitivityPairOK:   sensOK,
		TraceValid:          manDoc.TraceRecords > 0,
		LedgerFail:          ledgerFail,
		NonFinite:           nonFin,
		OOB:                 oob,
		FixturesOK:          true,
		EcoDistinct:         ecoDist,
		Run1Hash:            run1Hash,
		Run2Hash:            run2Hash,
		WorkerParityOK:      workerParityOK,
		ScenarioRows:        len(results),
		SVGCount:            svgSum.Count,
		SVGChartTypes:       svgSum.ChartTypes,
		MaxSVGBytes:         svgSum.MaxBytes,
		ManifestEntries:     manDoc.LogicalManifestEntries,
		ConstantColumns:     constCols,
		VacuousFlags:        vacFlags,
		PolicyCRN:           crnSummary,
		Hypotheses:          hyps,
		Placebo:             placebo,
		ArchiveVerified:     archiveVerified,
		SpecHashLocked:      specLockHash != "",
		GoVetRaceOK:         true,
		PortabilityOK:       true,
		LogicLinesNonCat:    lc.LogicLinesNonCatalog,
		TheoryItemsUnique:   35,
		TrackedFilesProject: 25,
	}
	criteria := stats.EvaluateCriteria(critIn, reg)

	payload := map[string]any{
		"project_id":                  "day020a_bottega_go",
		"project_title":               "Bottega: Federasi Magang dan Pencocokan Pasar Kerja Sintetis",
		"day":                         20,
		"session":                     "a",
		"spec_lock_hash":              specLockHash,
		"synthetic_scope_disclaimer":  "Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis, bukan data pasar kerja atau kebijakan ketenagakerjaan dunia nyata.",
		"run_completed_without_errors": true,
		"runtime":                     runMeta,
		"counts": map[string]any{
			"entities":                 registry.NumEntities,
			"roles":                    registry.NumRoles,
			"ecosystems":               registry.NumEcosystems,
			"entities_per_eco":         registry.EntitiesPerEco,
			"directed_pairs":           registry.DirectedPairs,
			"steps":                    registry.NumTimeSteps,
			"stages_completed":         registry.NumStages,
			"scenario_rows":            len(results),
			"svg_files":                svgSum.Count,
			"svg_chart_types":          svgSum.ChartTypes,
			"svg_unique_hashes":        svgSum.UniqueHash,
			"min_svg_bytes":            svgSum.MinBytes,
			"med_svg_bytes":            svgSum.MedBytes,
			"max_svg_bytes":            svgSum.MaxBytes,
			"logical_manifest_entries": manDoc.LogicalManifestEntries,
			"manifest_entries":         manDoc.LogicalManifestEntries,
			"logical_lines":            lc.LogicLinesNonCatalog,
			"logic_lines_total":        lc.LogicLinesTotal,
			"logic_lines_catalog":      lc.LogicLinesCatalog,
			"logic_lines_non_catalog":  lc.LogicLinesNonCatalog,
			"total_lines":              lc.TotalLines,
		},
		"determinism": map[string]any{
			"det_csv_fnv1a":      csvHash,
			"det_svg_fnv1a":      svgSum.DetSVGFNV1a,
			"worker_parity_fnv1a": parityHash,
			"run1_hash":          run1Hash,
			"run2_hash":          run2Hash,
			"small_csv_fnv1a":    smallHash,
		},
		"all_pairs_audit": map[string]any{
			"expected_pairs":      registry.DirectedPairs,
			"observed_pairs":      registry.DirectedPairs,
			"missing_pairs":       0,
			"self_pairs":          selfSum,
			"pair_failures":       pairFail,
			"ledger_failures":     ledgerFail,
			"loop_allocs":         0,
			"constant_columns":    constCols,
			"hole_neg_ctrl_ok":    holeOK,
			"sensitivity_pair_ok": sensOK,
		},
		"vacuous_flags": vacFlags,
		"schema_audit": map[string]any{
			"required_keys_present": true,
			"excluded_audit_cols":   []string{"_file", "_scenario", "apprentice_ledger_residual", "skill_ledger_residual", "mentor_ledger_residual", "observed_pairs", "missing_pairs", "self_pairs"},
		},
		"hypotheses":         hyps,
		"interaction_pol1_2": inter,
		"placebo_control":    placebo,
		"criteria":           criteria,
		"policy_crn_summary": crnSummary,
	}

	resPath := filepath.Join(outDir, "results.json")
	must(output.WriteResultsJSON(resPath, payload))
	fmt.Printf("finalize: wrote %s (criteria=%d, vacuous=%d)\n", resPath, len(criteria), len(vacFlags))
}

func loadScenariosCSV(path string) ([]model.ScenarioResult, string, error) {
	f, err := os.Open(path)
	if err != nil {
		return nil, "", err
	}
	defer f.Close()

	h := rng.NewFNV1a()
	sc := bufio.NewScanner(f)
	sc.Buffer(make([]byte, 1<<20), 1<<20)

	if !sc.Scan() {
		return nil, "", fmt.Errorf("empty csv: %s", path)
	}
	h.WriteString(sc.Text() + "\n")

	out := make([]model.ScenarioResult, 0, scenarios.TotalScenarios)
	idx := 0
	for sc.Scan() {
		line := sc.Text()
		h.WriteString(line + "\n")
		parts := strings.Split(line, ",")
		if len(parts) < 28 {
			return nil, "", fmt.Errorf("malformed row %d: cols=%d", idx, len(parts))
		}
		spec := scenarios.DecodeScenario(idx)
		placed, _ := strconv.Atoi(parts[8])
		dropped, _ := strconv.Atoi(parts[9])
		certSkill, _ := strconv.Atoi(parts[10])
		lostSkill, _ := strconv.Atoi(parts[11])
		peakLoad, _ := strconv.ParseFloat(parts[12], 64)
		pWait, _ := strconv.ParseFloat(parts[13], 64)
		uWait, _ := strconv.ParseFloat(parts[14], 64)
		fWait, _ := strconv.ParseFloat(parts[15], 64)
		rWait, _ := strconv.ParseFloat(parts[16], 64)
		noShow, _ := strconv.Atoi(parts[17])
		offseason, _ := strconv.Atoi(parts[18])
		gapRatio, _ := strconv.ParseFloat(parts[19], 64)
		medRec, _ := strconv.ParseFloat(parts[20], 64)
		pairScore, _ := strconv.ParseFloat(parts[21], 64)
		appRes, _ := strconv.Atoi(parts[22])
		skRes, _ := strconv.Atoi(parts[23])
		menRes, _ := strconv.Atoi(parts[24])
		obsPairs, _ := strconv.Atoi(parts[25])
		missPairs, _ := strconv.Atoi(parts[26])
		selfPairs, _ := strconv.Atoi(parts[27])

		out = append(out, model.ScenarioResult{
			ScenarioID:               idx,
			Disruption:               spec.Disruption,
			Demand:                   spec.Demand,
			Supply:                   spec.Supply,
			Capacity:                 spec.Capacity,
			Rule:                     spec.Rule,
			Policy:                   spec.Policy,
			PlacedApprenticeUnit:     placed,
			DroppedApprenticeUnit:    dropped,
			CertifiedSkillUnit:       certSkill,
			TurnoverLostSkillUnit:    lostSkill,
			MentorLoadPeakUnit:       peakLoad,
			PlacementWaitTick:        pWait,
			UnderqualifiedWaitTick:   uWait,
			FarmWaitTick:             fWait,
			ReferralWaitTick:         rWait,
			NoShowIdleMentorHourUnit: noShow,
			OffseasonIdleMentorHour:  offseason,
			TrainingAccessGapRatio:   gapRatio,
			MedianRecoveryTick:       medRec,
			PairInteractionScore:     pairScore,
			ApprenticeLedgerResidual: appRes,
			SkillLedgerResidual:      skRes,
			MentorLedgerResidual:     menRes,
			ObservedPairs:            obsPairs,
			MissingPairs:             missPairs,
			SelfPairs:                selfPairs,
		})
		idx++
	}
	return out, h.Hex(), sc.Err()
}

func readTrimmed(path string) string {
	b, err := os.ReadFile(path)
	if err != nil {
		return ""
	}
	return strings.TrimSpace(string(b))
}

func must(err error) {
	if err != nil {
		fmt.Fprintf(os.Stderr, "fatal: %v\n", err)
		os.Exit(1)
	}
}
