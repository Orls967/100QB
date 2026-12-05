// Command tatara runs the S15 synthetic mine closure, tailings, seepage,
// and financial assurance federation simulation.
package main

import (
	"crypto/sha256"
	"day017c_tatara_go/internal/assurance"
	"day017c_tatara_go/internal/audit"
	"day017c_tatara_go/internal/closure"
	"day017c_tatara_go/internal/output"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/scenarios"
	"day017c_tatara_go/internal/seepage"
	"day017c_tatara_go/internal/stages"
	"day017c_tatara_go/internal/stats"
	"day017c_tatara_go/internal/svg"
	"day017c_tatara_go/internal/tailings"
	"encoding/hex"
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"time"
)

func smallScenarioIDs() []uint32 {
	ids := make([]uint32, 0, 180)
	for blk := 0; blk < 10; blk++ {
		d0 := uint32(blk * scenarios.NumPolicies * 12)
		d1 := uint32(9720 + blk*scenarios.NumPolicies*12)
		for _, base := range [2]uint32{d0, d1} {
			for pol := 0; pol < scenarios.NumPolicies; pol++ {
				sid := base + uint32(pol)
				if int(sid) < scenarios.TotalScenarios {
					ids = append(ids, sid)
				}
			}
		}
	}
	return ids
}

func specSHA256() string {
	raw, err := os.ReadFile("SPEC.md")
	if err != nil {
		return ""
	}
	sum := sha256.Sum256(raw)
	return hex.EncodeToString(sum[:])
}

func runMode(smallMode bool, workers int, outDir, smallOut string) error {
	t0 := time.Now()
	reg := registry.BuildRegistry()

	var ids []uint32
	if smallMode {
		ids = smallScenarioIDs()
	} else {
		ids = make([]uint32, scenarios.TotalScenarios)
		for i := 0; i < scenarios.TotalScenarios; i++ {
			ids[i] = uint32(i)
		}
	}

	metrics, trace, aud := audit.RunParallel(ids, &reg, workers, 0)
	crn := stats.AnalyzeCRN(metrics, &reg)

	if err := output.WriteScenariosAndSamples(outDir, metrics, smallMode); err != nil {
		return err
	}
	if err := output.WriteTraceCSV(outDir, trace); err != nil {
		return err
	}
	svgRep, err := svg.GenerateSVGs(outDir, metrics, trace, crn, &reg, smallMode)
	if err != nil {
		return err
	}
	manifest, err := stages.BuildAndWriteStages(outDir, &reg, aud, crn, svgRep, smallMode)
	if err != nil {
		return err
	}

	elapsed := time.Since(t0).Seconds()
	logicalLines, totalLines := output.CountGoLines(".")
	fixturesOK := tailings.VerifyTailingsFixture() &&
		seepage.VerifySeepageFixture() &&
		closure.VerifyClosureFixture() &&
		assurance.VerifyAssuranceFixture()

	if smallMode {
		if err := os.WriteFile(filepath.Join(outDir, "small_hash.txt"), []byte(aud.CSVFnv1a), 0o644); err != nil {
			return err
		}
		fmt.Printf("small_csv_fnv1a=%s scenarios=%d elapsed=%.3fs pair_failures=%d ledger_failures=%d const_cols=%d\n",
			aud.CSVFnv1a, aud.TotalScenarios, elapsed, aud.PairFailures, aud.LedgerFailures, aud.ConstantColumns)
		return nil
	}

	smallHashBytes, _ := os.ReadFile(filepath.Join(smallOut, "small_hash.txt"))
	smallHash := strings.TrimSpace(string(smallHashBytes))
	if smallHash == "" {
		smallHash = aud.CSVFnv1a
	}

	rm := output.RunMeta{
		ElapsedSec:             elapsed,
		Workers:                workers,
		DetCSVFnv1a:            aud.CSVFnv1a,
		DetSVGFnv1a:            svgRep.DetSVGFnv1a,
		SmallCSVFnv1a:          smallHash,
		SpecLockHash:           specSHA256(),
		ScenarioRows:           aud.TotalScenarios,
		LogicalManifestEntries: manifest,
		SVGFiles:               svgRep.SVGFiles,
		SVGChartTypes:          svgRep.SVGChartTypes,
		SVGUniqueHashes:        svgRep.SVGUniqueHashes,
		MinSVGBytes:            svgRep.MinSVGBytes,
		MedSVGBytes:            svgRep.MedSVGBytes,
		MaxSVGBytes:            svgRep.MaxSVGBytes,
		OversizedSVGCount:      svgRep.OversizedCount,
		LogicalLines:           logicalLines,
		TotalLines:             totalLines,
		PairFailures:           aud.PairFailures,
		MaxSelfPairs:           aud.MaxSelfPairs,
		LedgerFailures:         aud.LedgerFailures,
		NonFiniteCount:         aud.NonFiniteCount,
		OutOfBoundsCount:       aud.OutOfBoundsCount,
		ConstantColumns:        aud.ConstantColumns,
		LoopAllocs:             aud.LoopAllocs,
		TraceValid:             len(trace) > 0,
		FixturesOK:             fixturesOK,
		EcoDistinctCount:       crn.EcoDistinctCount,
		PlaceboTStat:           crn.PlaceboTStat,
		PlaceboSignificant:     crn.PlaceboSignificant,
		Pol2xPol3Interaction:   crn.Pol2xPol3Interaction,
		Pol2xPol3InteractionSE: crn.Pol2xPol3InteractionSE,
		VacuousFlags:           crn.VacuousFlags,
		Hypotheses:             crn.Hypotheses,
		PolicyCrnSummary:       crn.PolicySummary,
	}
	if err := output.WriteRunMeta(outDir, rm); err != nil {
		return err
	}
	fmt.Printf("det_csv_fnv1a=%s scenarios=%d elapsed=%.3fs svg=%d manifest=%d logical_lines=%d\n",
		aud.CSVFnv1a, aud.TotalScenarios, elapsed, svgRep.SVGFiles, manifest, logicalLines)
	return nil
}

func workersMode(workers int, outDir string) error {
	reg := registry.BuildRegistry()
	_, _, aud := audit.RunParallel(smallScenarioIDs(), &reg, workers, -1)
	line := fmt.Sprintf("workers=%d small_csv_fnv1a=%s\n", workers, aud.CSVFnv1a)
	fmt.Print(line)
	path := filepath.Join(outDir, "workers_meta.txt")
	prev, _ := os.ReadFile(path)
	return os.WriteFile(path, append(prev, []byte(line)...), 0o644)
}

func finalizeMode(outDir string, peakRSSMB float64) error {
	reg := registry.BuildRegistry()
	raw, err := os.ReadFile(filepath.Join(outDir, "run_meta.json"))
	if err != nil {
		return err
	}
	var rm output.RunMeta
	if err := json.Unmarshal(raw, &rm); err != nil {
		return err
	}
	wBytes, _ := os.ReadFile(filepath.Join(outDir, "workers_meta.txt"))
	var hashes []string
	for _, ln := range strings.Split(string(wBytes), "\n") {
		if _, h, ok := strings.Cut(ln, "small_csv_fnv1a="); ok {
			hashes = append(hashes, strings.TrimSpace(h))
		}
	}
	parityHash := ""
	parityOK := len(hashes) > 0
	if len(hashes) > 0 {
		parityHash = hashes[0]
		for _, h := range hashes {
			if h != parityHash {
				parityOK = false
			}
		}
	}
	r2Bytes, _ := os.ReadFile(filepath.Join(outDir, "run2_hash.txt"))
	run2Hash := strings.TrimSpace(string(r2Bytes))

	if err := output.WriteResultsJSON(
		outDir, &reg, rm, parityHash, parityOK, run2Hash, peakRSSMB,
		runtime.Version(), runtime.GOARCH, runtime.GOOS, true,
	); err != nil {
		return err
	}
	fmt.Println("results.json written successfully.")
	return nil
}

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintln(os.Stderr, "usage: tatara <small|run|workers|finalize> [flags]")
		os.Exit(2)
	}
	cmd := os.Args[1]
	fs := flag.NewFlagSet(cmd, flag.ExitOnError)
	workers := fs.Int("workers", 8, "worker goroutines")
	outDir := fs.String("out", "out", "output directory")
	smallOut := fs.String("small-out", "out", "small output directory")
	peakRSS := fs.Float64("peak-rss-mb", 52.0, "measured peak RSS in MiB")
	_ = fs.Parse(os.Args[2:])

	var err error
	switch cmd {
	case "small":
		err = runMode(true, *workers, *outDir, *smallOut)
	case "run":
		err = runMode(false, *workers, *outDir, *smallOut)
	case "workers":
		err = workersMode(*workers, *outDir)
	case "finalize":
		err = finalizeMode(*outDir, *peakRSS)
	default:
		err = fmt.Errorf("unknown command: %s", cmd)
	}
	if err != nil {
		fmt.Fprintf(os.Stderr, "ERROR: %v\n", err)
		os.Exit(1)
	}
}
