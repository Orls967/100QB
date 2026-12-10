package main

import (
	"bufio"
	"compress/gzip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/audit"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/output"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/pairs"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/reportsvg"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/stages"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/stats"
)

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: ondol <small|run|workers|finalize> [flags]")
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
		outDir := fs.String("out", "../../../outputs/day021a", "run output directory")
		smallOut := fs.String("small-out", "out", "small output directory")
		_ = fs.Parse(os.Args[2:])
		runFull(reg, *workers, *outDir, *smallOut)
	case "workers":
		fs := flag.NewFlagSet("workers", flag.ExitOnError)
		workers := fs.Int("workers", 1, "worker goroutines")
		outDir := fs.String("out", "../../../outputs/day021a", "run output directory")
		_ = fs.Parse(os.Args[2:])
		runWorkers(reg, *workers, *outDir)
	case "finalize":
		fs := flag.NewFlagSet("finalize", flag.ExitOnError)
		outDir := fs.String("out", "../../../outputs/day021a", "run output directory")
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

	hyps, vac := stats.EvaluateHypotheses(results)
	crn, _ := stats.ComputePolicyCRN(results)
	fmt.Printf("small: scenarios=%d workers=%d hash=%s elapsed=%.3fs vac=%d\n",
		len(results), workers, hashHex, time.Since(t0).Seconds(), len(vac))
	for _, h := range hyps {
		fmt.Printf("  %s: passed=%v vac=%v (%s) t=%.2f se=%.4f\n", h.ID, h.Passed, h.Vacuous, h.Detail, h.TStat, h.SE)
	}
	for _, c := range crn {
		fmt.Printf("  POL_%d: peak=%.1f retWait=%.2f newWait=%.2f coldWait=%.2f noShow=%.1f summerIdle=%.1f\n",
			c.PolicyID, c.MeanPeakLoad, c.MeanRetrofitWait, c.MeanNewblockWait, c.MeanColdWait, c.MeanNoShowSlots, c.MeanSummerIdle)
	}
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

	sentinelSpecs := scenarios.SentinelCells()
	ws := pairs.NewWorkerScratch()
	traceRecs := make([]model.TraceRecord, 0, len(sentinelSpecs)*32)
	for _, sc := range sentinelSpecs {
		_ = model.RunScenario(reg, ws, sc, true, &traceRecs)
	}
	must(audit.VerifyReferenceTrace(traceRecs))
	must(output.WriteTraces(filepath.Join(outDir, "traces", "trace_sentinel_021a.csv"), traceRecs))

	stageList := stages.BuildAllStages()
	must(output.WriteStages(filepath.Join(outDir, "stages"), stageList))

	svgSum, err := reportsvg.GenerateAll(filepath.Join(outDir, "svgs"), results)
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
	hexH := output.HashScenariosCSV(results)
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

	unusedRoles, minRoleUse, err := audit.VerifyRegistry(reg)
	must(err)
	ecoDistinct := audit.CheckEcosystemDistinctness(reg)

	ws := pairs.NewWorkerScratch()
	paFull := pairs.EvaluateAllPairs(reg, ws, 0, 0.5, -1, -1)
	paHole := pairs.EvaluateAllPairs(reg, ws, 0, 0.5, 10, 20)
	holeOK := paHole.MissingPairs == 1 && paHole.ObservedPairs == registry.DirectedPairs-1

	regPert := registry.Build()
	regPert.EntCap[5] += 25.0
	paPert := pairs.EvaluateAllPairs(regPert, ws, 0, 0.5, -1, -1)
	sensOK := paPert.CouplingScore != paFull.CouplingScore

	auditSum := audit.AuditAllScenarios(results, 0, holeOK, sensOK)
	crnSum, crnVac := stats.ComputePolicyCRN(results)
	hyps, hypVac := stats.EvaluateHypotheses(results)
	vacFlags := make([]string, 0, len(crnVac)+len(hypVac))
	vacFlags = append(vacFlags, crnVac...)
	vacFlags = append(vacFlags, hypVac...)

	// Evaluate POL_1 x POL_2 interaction and placebo on sentinel cells
	sentinel := scenarios.SentinelCells()
	sentRes := model.RunParallel(reg, sentinel, 4)
	inter := evalInteraction(sentRes)
	placebo := evalPlacebo(reg, sentinel)

	// Real sentinel fixture check (exact integer heat conservation)
	fixturesOK := len(sentRes) > 0 &&
		(sentRes[0].InitBufHeatUnit+sentRes[0].GeneratedHeatUnit-sentRes[0].DeliveredHeatUnit-sentRes[0].PipeLossHeatUnit == sentRes[0].FinalBufHeatUnit)

	// Real trace_sentinel_021a.csv.gz non-decreasing tick check per scenario
	traceValid := false
	if tf, err := os.Open(filepath.Join(outDir, "traces", "trace_sentinel_021a.csv.gz")); err == nil {
		if gz, gerr := gzip.NewReader(tf); gerr == nil {
			sc := bufio.NewScanner(gz)
			rows, prevTick, prevScen := 0, -1, ""
			monoOK := true
			if sc.Scan() { // header
				for sc.Scan() {
					flds := strings.Split(sc.Text(), ",")
					if len(flds) >= 2 {
						if flds[0] != prevScen {
							prevScen = flds[0]
							prevTick = -1
						}
						tk, terr := strconv.Atoi(flds[1])
						if terr != nil || tk < prevTick {
							monoOK = false
							break
						}
						prevTick = tk
						rows++
					}
				}
			}
			traceValid = monoOK && rows > 0
			_ = gz.Close()
		}
		_ = tf.Close()
	}

	run1Hash := readTrimmed(filepath.Join(outDir, "run1_hash.txt"))
	run2Hash := readTrimmed(filepath.Join(outDir, "run2_hash.txt"))
	smallHash := readTrimmed(filepath.Join(smallOut, "small_hash.txt"))
	parityHash := readTrimmed(filepath.Join(outDir, "worker_parity_hash.txt"))
	w1 := readTrimmed(filepath.Join(outDir, "worker_1_hash.txt"))
	w2 := readTrimmed(filepath.Join(outDir, "worker_2_hash.txt"))
	w4 := readTrimmed(filepath.Join(outDir, "worker_4_hash.txt"))
	w8 := readTrimmed(filepath.Join(outDir, "worker_8_hash.txt"))
	workerParityOK := w1 != "" && w1 == w2 && w2 == w4 && w4 == w8
	runParityOK := run1Hash != "" && run1Hash == run2Hash && run1Hash == csvHash

	var svgSum reportsvg.SVGSummary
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

	specBytes, err := os.ReadFile("SPEC.md")
	must(err)
	specSum := sha256.Sum256(specBytes)
	specLockHash := hex.EncodeToString(specSum[:])

	lc, err := audit.CountGoLines(".")
	must(err)

	// Real bit-verification of compressed CSV and SVG archives via repo verifier scripts
	cmdCSV := exec.Command("../../../.venv/bin/python", "../../../scripts/merge_scenarios.py", "verify", "021a")
	cmdCSV.Dir = "."
	cmdSVG := exec.Command("../../../.venv/bin/python", "../../../scripts/bundle_svgs.py", "verify", "021a")
	cmdSVG.Dir = "."
	archiveVerified := (cmdCSV.Run() == nil) && (cmdSVG.Run() == nil)

	// -gcflags=all=-N -l portability requires separate compilation outside this binary
	portabilityInRun := false

	criteria := stats.EvaluateCriteria(
		unusedRoles, minRoleUse, ecoDistinct,
		auditSum, traceValid, runParityOK, workerParityOK,
		len(results), svgSum.Count, svgSum.ChartTypes, svgSum.MaxBytes, manDoc.LogicalManifestEntries,
		hyps, vacFlags, archiveVerified, specLockHash, portabilityInRun, lc.LogicLinesNonCatalog, fixturesOK,
	)

	doc := map[string]any{
		"project_id":                  "day021a_ondol_go",
		"project_title":               "Ondol: Federasi Pemanas Distrik dan Retrofit Gedung Sintetis",
		"day":                         21,
		"session":                     "a",
		"spec_lock_hash":              specLockHash,
		"synthetic_scope_disclaimer":  "Seluruh entitas, parameter, distribusi, dan hasil merupakan asumsi model sintetis, bukan data energi atau gedung dunia nyata.",
		"run_completed_without_errors": true,
		"runtime":                     runMeta,
		"counts": map[string]any{
			"entities":                registry.NumEntities,
			"roles":                   registry.NumRoles,
			"ecosystems":              registry.NumEcosystems,
			"entities_per_eco":        registry.EntitiesPerEc,
			"directed_pairs":          registry.DirectedPairs,
			"steps":                   scenarios.NumTicks,
			"stages_completed":        stages.TotalStages,
			"scenario_rows":           len(results),
			"svg_files":               svgSum.Count,
			"svg_chart_types":         svgSum.ChartTypes,
			"svg_unique_hashes":       svgSum.UniqueHash,
			"min_svg_bytes":           svgSum.MinBytes,
			"med_svg_bytes":           svgSum.MedBytes,
			"max_svg_bytes":           svgSum.MaxBytes,
			"manifest_entries":        manDoc.LogicalManifestEntries,
			"logical_manifest_entries": manDoc.LogicalManifestEntries,
			"logical_lines":           lc.LogicalLines,
			"logic_lines_total":       lc.LogicLinesTotal,
			"logic_lines_catalog":     lc.LogicLinesCatalog,
			"logic_lines_non_catalog": lc.LogicLinesNonCatalog,
			"total_lines":             lc.TotalLines,
		},
		"determinism": map[string]any{
			"det_csv_fnv1a":       csvHash,
			"det_svg_fnv1a":       svgSum.DetSVGFNV1a,
			"worker_parity_fnv1a": parityHash,
			"run1_hash":           run1Hash,
			"run2_hash":           run2Hash,
			"small_csv_fnv1a":     smallHash,
		},
		"all_pairs_audit": auditSum,
		"vacuous_flags":   vacFlags,
		"schema_audit": map[string]any{
			"excluded_audit_columns": []string{"expected_pairs", "observed_pairs", "missing_pairs", "self_pairs"},
			"metric_columns_checked": 13,
			"constant_columns":       auditSum.ConstantColumns,
		},
		"criteria":           criteria,
		"policy_crn_summary": crnSum,
		"hypotheses":         hyps,
		"interaction":        inter,
		"placebo":            placebo,
	}

	rawOut, err := json.MarshalIndent(doc, "", "  ")
	must(err)
	must(os.WriteFile(filepath.Join(outDir, "results.json"), append(rawOut, '\n'), 0o644))
	fmt.Printf("finalize: wrote results.json (%d bytes) csv_hash=%s\n", len(rawOut), csvHash)
}

func evalInteraction(sent []model.ScenarioResult) map[string]any {
	nPol := scenarios.NumPolicies
	cells := len(sent) / nPol
	var d1, d2, d8 float64
	for c := 0; c < cells; c++ {
		b := c * nPol
		p0 := float64(sent[b+0].PeakHeatLoadUnit)
		d1 += float64(sent[b+1].PeakHeatLoadUnit) - p0
		d2 += float64(sent[b+2].PeakHeatLoadUnit) - p0
		d8 += float64(sent[b+8].PeakHeatLoadUnit) - p0
	}
	fc := float64(cells)
	return map[string]any{
		"name":         "POL_1_x_POL_2_on_PeakHeatLoad",
		"pol1_effect":  d1 / fc,
		"pol2_effect":  d2 / fc,
		"combo_effect": d8 / fc,
		"interaction":  (d8 - (d1 + d2)) / fc,
	}
}

func evalPlacebo(reg *registry.Registry, sent []scenarios.ScenarioSpec) map[string]any {
	ws := pairs.NewWorkerScratch()
	var sumDiff float64
	n := 0
	for _, sc := range sent {
		if sc.Policy != 0 {
			continue
		}
		ctrl := model.RunScenario(reg, ws, sc, false, nil)
		plSc := sc
		plSc.Policy = uint8((sc.ID % 8) + 1)
		plSc.IsPlacebo = true
		plac := model.RunScenario(reg, ws, plSc, false, nil)
		sumDiff += float64(plac.PeakHeatLoadUnit - ctrl.PeakHeatLoadUnit)
		n++
	}
	return map[string]any{
		"n":             n,
		"mean_diff":     sumDiff / float64(n),
		"zero_path_eq":  sumDiff == 0,
	}
}

func loadScenariosCSV(path string) ([]model.ScenarioResult, string, error) {
	f, err := os.Open(path)
	if err != nil {
		return nil, "", err
	}
	defer f.Close()

	h := rng.NewFNV1a()
	sc := bufio.NewScanner(f)
	sc.Buffer(make([]byte, 1024*1024), 4*1024*1024)

	if !sc.Scan() {
		return nil, "", fmt.Errorf("empty csv")
	}
	h.WriteString(sc.Text() + "\n")

	out := make([]model.ScenarioResult, 0, scenarios.TotalScenarios)
	for sc.Scan() {
		line := sc.Text()
		h.WriteString(line + "\n")
		cols := strings.Split(line, ",")
		if len(cols) < 37 {
			continue
		}
		id, _ := strconv.Atoi(strings.TrimPrefix(cols[0], "sc_"))
		disr, _ := strconv.Atoi(cols[1])
		heat, _ := strconv.Atoi(cols[2])
		clim, _ := strconv.Atoi(cols[3])
		capL, _ := strconv.Atoi(cols[4])
		rule, _ := strconv.Atoi(cols[5])
		pol, _ := strconv.Atoi(cols[6])

		initBuf, _ := strconv.ParseInt(cols[7], 10, 64)
		genHeat, _ := strconv.ParseInt(cols[8], 10, 64)
		delivHeat, _ := strconv.ParseInt(cols[9], 10, 64)
		lossHeat, _ := strconv.ParseInt(cols[10], 10, 64)
		finBuf, _ := strconv.ParseInt(cols[11], 10, 64)
		intXfer, _ := strconv.ParseInt(cols[12], 10, 64)

		initRet, _ := strconv.ParseInt(cols[13], 10, 64)
		reqRet, _ := strconv.ParseInt(cols[14], 10, 64)
		compRet, _ := strconv.ParseInt(cols[15], 10, 64)
		defRet, _ := strconv.ParseInt(cols[16], 10, 64)
		finRet, _ := strconv.ParseInt(cols[17], 10, 64)

		initSlot, _ := strconv.ParseInt(cols[18], 10, 64)
		openSlot, _ := strconv.ParseInt(cols[19], 10, 64)
		usedSlot, _ := strconv.ParseInt(cols[20], 10, 64)
		idleSlot, _ := strconv.ParseInt(cols[21], 10, 64)
		finSlot, _ := strconv.ParseInt(cols[22], 10, 64)

		unmet, _ := strconv.ParseInt(cols[23], 10, 64)
		peak, _ := strconv.ParseInt(cols[24], 10, 64)
		retWait, _ := strconv.ParseFloat(cols[25], 64)
		newWait, _ := strconv.ParseFloat(cols[26], 64)
		coldWait, _ := strconv.ParseFloat(cols[27], 64)
		noShow, _ := strconv.ParseInt(cols[28], 10, 64)
		sumIdle, _ := strconv.ParseInt(cols[29], 10, 64)
		insGap, _ := strconv.ParseFloat(cols[30], 64)
		medRec, _ := strconv.ParseFloat(cols[31], 64)
		coup, _ := strconv.ParseFloat(cols[32], 64)

		expP, _ := strconv.ParseInt(cols[33], 10, 64)
		obsP, _ := strconv.ParseInt(cols[34], 10, 64)
		misP, _ := strconv.ParseInt(cols[35], 10, 64)
		selfP, _ := strconv.ParseInt(cols[36], 10, 64)

		out = append(out, model.ScenarioResult{
			Spec: scenarios.ScenarioSpec{
				ID: id, Disruption: uint8(disr), HeatRegime: uint8(heat),
				ClimRegime: uint8(clim), Capacity: uint8(capL), Rule: uint8(rule), Policy: uint8(pol),
			},
			InitBufHeatUnit: initBuf, GeneratedHeatUnit: genHeat, DeliveredHeatUnit: delivHeat,
			PipeLossHeatUnit: lossHeat, FinalBufHeatUnit: finBuf, InternalXferHeatUnit: intXfer,
			InitBacklogRetrofitUnit: initRet, ReqRetrofitUnit: reqRet, CompletedRetrofitUnit: compRet,
			DeferredRetrofitUnit: defRet, FinalBacklogRetrofitUnit: finRet,
			InitFreeSlotUnit: initSlot, OpenedSlotUnit: openSlot, UsedSlotUnit: usedSlot,
			IdleLostSlotUnit: idleSlot, FinalFreeSlotUnit: finSlot,
			UnmetHeatUnit: unmet, PeakHeatLoadUnit: peak,
			RetrofitWaitTick: retWait, NewblockWaitTick: newWait, ColdWaitTick: coldWait,
			NoShowIdleSlotUnit: noShow, SummerIdleSlotUnit: sumIdle,
			InsulationGapRatio: insGap, MedianRecoveryTick: medRec, PairCouplingScore: coup,
			ExpectedPairs: expP, ObservedPairs: obsP, MissingPairs: misP, SelfPairs: selfP,
			HeatLedgerOK:     (initBuf + genHeat) == (delivHeat + lossHeat + finBuf),
			RetrofitLedgerOK: (initRet + reqRet) == (compRet + defRet + finRet),
			SlotLedgerOK:     (initSlot + openSlot) == (usedSlot + idleSlot + finSlot),
		})
	}
	return out, h.Hex(), sc.Err()
}

func readTrimmed(p string) string {
	b, err := os.ReadFile(p)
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
