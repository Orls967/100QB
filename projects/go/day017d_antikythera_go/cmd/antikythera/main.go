package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"time"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/audit"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/model"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/output"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/stages"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/stats"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/svg"
)

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: antikythera <small|run|workers|finalize> [flags]")
		os.Exit(2)
	}
	cmd := os.Args[1]
	fs := flag.NewFlagSet(cmd, flag.ExitOnError)
	workers := fs.Int("workers", 8, "worker goroutines")
	outDir := fs.String("out", "out", "output directory")
	smallOut := fs.String("small-out", "out", "small mode output directory")
	peakRSS := fs.Float64("peak-rss-mb", 0, "optional peak RSS in MiB")
	_ = fs.Parse(os.Args[2:])

	reg := registry.BuildRegistry()

	switch cmd {
	case "small":
		t0 := time.Now()
		grid := scenarios.BuildSmallGrid()
		results := model.RunGrid(reg, grid, *workers, true)
		ecoBench := model.RunEcosystemBenchmarks(reg)
		aud := audit.CheckResults(reg, results, ecoBench)
		levers := audit.VerifyPolicyLeversLive(results)
		covOK := audit.VerifyGridCoverage(results)
		_ = covOK
		crn := stats.AnalyzeCRN(results)
		var cTemp, cLoad [registry.NumClusters]float64
		for c := 0; c < registry.NumClusters; c++ {
			cTemp[c] = results[0].PeakHallTempUnit - float64(c%4)*1.2
			cLoad[c] = float64(results[0].CompletedJobUnit) / float64(model.NumTicks*registry.NumClusters)
		}
		ecoTel := ecosystems.EvaluateAllEcosystems(reg, cTemp, cLoad, results[0].BackupReserveUnit, results[0].MigrationLinkUtilRatio, results[0].SLAViolationRatio)
		telDiv, telOK := audit.CheckEcosystemTelemetry(ecoTel)
		csvHash, err := output.WriteScenariosAndSamples(*outDir, results, true)
		if err != nil {
			panic(err)
		}
		if err := output.WriteTraces(*outDir, results); err != nil {
			panic(err)
		}
		svgStats, err := svg.GenerateSVGs(*outDir, results, 36)
		if err != nil {
			panic(err)
		}
		if err := os.WriteFile(filepath.Join(*outDir, "small_hash.txt"), []byte(csvHash+"\n"), 0644); err != nil {
			panic(err)
		}
		fmt.Printf("small_csv_fnv1a=%s scenarios=%d elapsed=%.3fs svg=%d eco_distinct=%d tel_div=%d(%v) live_levers=%d/8 ledger_fail=%d pair_fail=%d\n",
			csvHash, len(results), time.Since(t0).Seconds(), svgStats.Count, aud.EcoDistinctCount, telDiv, telOK, levers.LiveLevers, aud.LedgerFailures, aud.PairFailures)
		for _, h := range crn.Hypotheses {
			fmt.Printf("hyp %s passed=%v %s\n", h.ID, h.Passed, h.Detail)
		}
		fmt.Printf("pol1xpol4=%.2f se=%.2f placebo_sig=%v vacuous=%d\n", crn.Pol1xPol4Interact, crn.Pol1xPol4InteractSE, crn.PlaceboSignificant, len(crn.VacuousFlags))

	case "workers":
		grid := scenarios.BuildSmallGrid()
		results := model.RunGrid(reg, grid, *workers, false)
		csvHash, err := output.WriteScenariosAndSamples(*outDir, results, false)
		if err != nil {
			panic(err)
		}
		_ = os.WriteFile(filepath.Join(*outDir, "worker_parity_hash.txt"), []byte(csvHash+"\n"), 0644)
		fmt.Printf("workers=%d worker_parity_fnv1a=%s\n", *workers, csvHash)

	case "run":
		t0 := time.Now()
		grid := scenarios.BuildFullGrid()
		results := model.RunGrid(reg, grid, *workers, true)
		ecoBench := model.RunEcosystemBenchmarks(reg)
		aud := audit.CheckResults(reg, results, ecoBench)
		crn := stats.AnalyzeCRN(results)
		csvHash, err := output.WriteScenariosAndSamples(*outDir, results, true)
		if err != nil {
			panic(err)
		}
		if err := output.WriteTraces(*outDir, results); err != nil {
			panic(err)
		}
		svgStats, err := svg.GenerateSVGs(*outDir, results, svg.TargetSVGCount)
		if err != nil {
			panic(err)
		}
		var cTemp, cLoad [registry.NumClusters]float64
		for c := 0; c < registry.NumClusters; c++ {
			cTemp[c] = results[0].PeakHallTempUnit - float64(c%4)*1.2
			cLoad[c] = float64(results[0].CompletedJobUnit) / float64(model.NumTicks*registry.NumClusters)
		}
		ecoTel := ecosystems.EvaluateAllEcosystems(reg, cTemp, cLoad, results[0].BackupReserveUnit, results[0].MigrationLinkUtilRatio, results[0].SLAViolationRatio)
		manEntries, err := stages.RunStages(*outDir, reg, results, ecoTel)
		if err != nil {
			panic(err)
		}
		logicalLines, totalLines := output.CountGoLines(".")
		var ms runtime.MemStats
		runtime.ReadMemStats(&ms)
		rssMB := float64(ms.Sys) / (1024.0 * 1024.0)
		if *peakRSS > 0 {
			rssMB = *peakRSS
		}
		meta := output.RunMeta{
			ElapsedSec:      time.Since(t0).Seconds(),
			PeakRSSMB:       rssMB,
			Workers:         *workers,
			DetCSVFNV1a:     csvHash,
			DetSVGFNV1a:     svgStats.DetSVGFNV1a,
			ScenarioRows:    len(results),
			SVGStats:        svgStats,
			ManifestEntries: manEntries,
			Audit:           aud,
			CRN:             crn,
			LogicalLines:    logicalLines,
			TotalLines:      totalLines,
		}
		if err := output.WriteRunMeta(*outDir, meta); err != nil {
			panic(err)
		}
		fmt.Printf("det_csv_fnv1a=%s scenarios=%d elapsed=%.3fs svg=%d manifest=%d logical_lines=%d\n",
			csvHash, len(results), meta.ElapsedSec, svgStats.Count, manEntries, logicalLines)

	case "finalize":
		if err := output.FinalizeResultsJSON(*outDir, *smallOut, ".", *peakRSS); err != nil {
			panic(err)
		}

	default:
		fmt.Fprintf(os.Stderr, "unknown subcommand: %s\n", cmd)
		os.Exit(2)
	}
}
