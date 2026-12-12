package main

import (
	"crypto/sha256"
	"day024c_hanok_psa/internal/convergence"
	"day024c_hanok_psa/internal/eval"
	"day024c_hanok_psa/internal/grid"
	"day024c_hanok_psa/internal/ioout"
	"day024c_hanok_psa/internal/psa"
	"day024c_hanok_psa/internal/treehash"
	"encoding/hex"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"syscall"
	"time"
)

func main() {
	mode := flag.String("mode", "full", "execution mode: full or small")
	workers := flag.Int("workers", 4, "number of worker goroutines (1..8)")
	outDir := flag.String("out", "out", "output directory")
	checkParity := flag.Bool("check-parity", false, "verify worker parity for 1,2,4,8 workers on mini grid")
	dumpFull := flag.String("dump-full", "", "optional path (outside repo, e.g. /tmp/...) for full 4.86M Layer A gzip CSV dump")
	flag.Parse()

	tbl := psa.NewTables(grid.CBPGrid, grid.YBPGrid, grid.PSAGrid)
	fullA := grid.BuildLayerASpecs()
	fullB := grid.BuildLayerBSpecs()
	fullC := convergence.BuildSpecs()
	mb := grid.BuildMiniBundle(fullA, fullB, fullC)

	if *checkParity {
		parityOK, ref := runWorkerParityCheck(tbl, mb)
		if !parityOK {
			fmt.Fprintf(os.Stderr, "PARITY MISMATCH across workers 1/2/4/8\n")
			os.Exit(1)
		}
		fmt.Printf("PARITY OK (workers 1/2/4/8): %s\n", ref)
		return
	}

	if *mode != "full" && *mode != "small" {
		fmt.Fprintf(os.Stderr, "invalid --mode: %s\n", *mode)
		os.Exit(2)
	}

	tStart := time.Now()
	projDir := findProjectDir()
	specSHA, err := sha256File(filepath.Join(projDir, "SPEC.md"))
	if err != nil {
		fmt.Fprintf(os.Stderr, "failed to hash SPEC.md: %v\n", err)
		os.Exit(1)
	}

	// Real in-run checks (QNT-18: zero boolean literals).
	parityOK, parityHash := runWorkerParityCheck(tbl, mb)
	vacProbes, vacOK := eval.CheckVacuousDetector()
	loopAllocs := eval.MeasureLoopAllocs(tbl)

	var resA grid.LayerAResult
	var resB grid.LayerBResult
	var resC grid.LayerCResult
	var a5Paths, a6Steps int

	if *mode == "full" {
		resA, err = grid.RunLayerA(tbl, fullA, *workers, nil, *dumpFull)
		if err != nil {
			fmt.Fprintf(os.Stderr, "Layer A error: %v\n", err)
			os.Exit(1)
		}
		resB = grid.RunLayerB(grid.Seed, fullB, grid.FullPairsB, *workers, nil)
		resC = grid.RunLayerC(grid.Seed, fullC, convergence.Sizes, convergence.StreamsPerSize, *workers)
		a5Paths = 200000
		a6Steps = 1000000
	} else {
		resA, err = grid.RunLayerA(tbl, mb.SeriesA, *workers, nil, *dumpFull)
		if err != nil {
			fmt.Fprintf(os.Stderr, "Layer A (small) error: %v\n", err)
			os.Exit(1)
		}
		resB = grid.RunLayerB(grid.Seed, mb.SpecsB, grid.SmallPairsB, *workers, nil)
		resC = grid.RunLayerC(grid.Seed, mb.SpecsC, [3]int{32, 64, 128}, 4, *workers)
		a5Paths = 4000
		a6Steps = 50000
	}

	checksum := treehash.CombineThree(resA.Digest, resB.Digest, resC.Digest)

	tAnch := time.Now()
	anchors := eval.RunAnchors(tbl, resA, resB, mb, a5Paths, a6Steps, *workers)
	anchorsSec := time.Since(tAnch).Seconds()

	hyps, uniq := eval.RunHypotheses(resA, resB, resC, anchors)

	// Write tracked deterministic gzip archives BEFORE evaluating K01/K14 so sizes and elapsed time are real.
	szSum, err1 := ioout.WritePSASummaryGZ(filepath.Join(*outDir, "psa_summary.csv.gz"), resA.Summary)
	szSam, err2 := ioout.WritePSASampleGZ(filepath.Join(*outDir, "psa_sample.csv.gz"), resA.Samples)
	szOAS, err3 := ioout.WriteOASGZ(filepath.Join(*outDir, "oas.csv.gz"), resB.Cells)
	szCnv, err4 := ioout.WriteConvergenceGZ(filepath.Join(*outDir, "convergence.csv.gz"), resC.Cells)
	if err1 != nil || err2 != nil || err3 != nil || err4 != nil {
		fmt.Fprintf(os.Stderr, "archive write errors: %v %v %v %v\n", err1, err2, err3, err4)
		os.Exit(1)
	}
	maxArch := szSum
	for _, s := range []int64{szSam, szOAS, szCnv} {
		if s > maxArch {
			maxArch = s
		}
	}
	archivesOK := szSum > 0 && szSam > 0 && szOAS > 0 && szCnv > 0

	totLines, catLines, nonCatLines := eval.CountLogicLines(projDir)
	trackedFiles := countProjectFiles(projDir)
	elapsed := time.Since(tStart).Seconds()
	peakMB := getPeakRSSMB()

	audit := eval.RunAudit{
		Mode:              *mode,
		SpecSHA:           specSHA,
		ParityMatch:       parityOK,
		ParityHash:        parityHash,
		VacuousProbes:     vacProbes,
		VacuousOK:         vacOK,
		LoopAllocs:        loopAllocs,
		ArchivesOK:        archivesOK,
		MaxArchiveBytes:   maxArch,
		ElapsedSec:        elapsed,
		PeakRSSMB:         peakMB,
		TrackedFilesCount: trackedFiles,
	}
	criteria, summary, flags := eval.BuildCriteria(resA, resB, resC, anchors, hyps, uniq, audit)

	doc := ioout.ResultsDoc{
		Project:                  "day024c",
		Seed:                     grid.Seed,
		Workers:                  *workers,
		TestsCount:               1,
		RunCompletedWithoutErr:   true,
		SpecSHA256:               specSHA,
		GridChecksumFNV1A:        checksum,
		LayerADigest:             fmt.Sprintf("%016x", resA.Digest),
		LayerBDigest:             fmt.Sprintf("%016x", resB.Digest),
		LayerCDigest:             fmt.Sprintf("%016x", resC.Digest),
		CellsLayerA:              resA.CellCount,
		SeriesLayerA:             resA.SeriesCount,
		CellsLayerB:              len(resB.Cells),
		CellsLayerC:              len(resC.Cells),
		SizeMultipleVsLargestSim: uniq.SizeMultipleVsLargestSim,
		Archives: ioout.ArchiveInfo{
			PSASummaryBytes:  szSum,
			PSASampleBytes:   szSam,
			OASBytes:         szOAS,
			ConvergenceBytes: szCnv,
		},
		UniqueSection:        uniq,
		Anchors:              anchors,
		Hypotheses:           hyps,
		CriteriaSummary:      summary,
		Criteria:             criteria,
		Runtime: ioout.RuntimeInfo{
			ElapsedSec: elapsed,
			LayerASec:  resA.ElapsedSec,
			LayerBSec:  resB.ElapsedSec,
			LayerCSec:  resC.ElapsedSec,
			AnchorsSec: anchorsSec,
			PeakRSSMB:  peakMB,
			GoVersion:  runtime.Version(),
			Arch:       runtime.GOARCH,
			Workers:    *workers,
			LoopAllocs: loopAllocs,
			ParityHash: parityHash,
		},
		VacuousFlags:         flags,
		LogicLinesTotal:      totLines,
		LogicLinesCatalog:    catLines,
		LogicLinesNonCatalog: nonCatLines,
		TheoryItemsTotal:     24,
		TheoryItemsUnique:    24,
		DataSource:           "synthetic",
	}

	if err := ioout.WriteResultsJSON(filepath.Join(*outDir, "results.json"), doc); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("day024c (%s, w=%d): %d/%d tercapai (seb=%d, bel=%d, ham=%d) | checksum=%s | A=%.2fs B=%.2fs C=%.2fs anch=%.2fs tot=%.2fs | rss=%.2fMB | allocs=%d\n",
		*mode, *workers, summary.Tercapai, summary.Total, summary.Sebagian, summary.BelumTercapai, summary.Hampa,
		checksum, resA.ElapsedSec, resB.ElapsedSec, resC.ElapsedSec, anchorsSec, elapsed, peakMB, loopAllocs)
}

func runWorkerParityCheck(tbl *psa.Tables, mb grid.MiniBundle) (bool, string) {
	var ref string
	for _, w := range []int{1, 2, 4, 8} {
		chk := grid.RunMiniChecksum(tbl, mb, w, nil, nil)
		if ref == "" {
			ref = chk
		} else if chk != ref {
			return false, ""
		}
	}
	return ref != "", ref
}

func findProjectDir() string {
	candidates := []string{".", "../..", "projects/go/day024c_hanok_psa"}
	for _, c := range candidates {
		if _, err := os.Stat(filepath.Join(c, "SPEC.md")); err == nil {
			return c
		}
	}
	return "."
}

func countProjectFiles(projDir string) int {
	cnt := 0
	_ = filepath.WalkDir(projDir, func(path string, d os.DirEntry, err error) error {
		if err != nil {
			return nil
		}
		if d.IsDir() {
			name := d.Name()
			if name == "out" || name == "build" || name == ".git" {
				return filepath.SkipDir
			}
			return nil
		}
		cnt++
		return nil
	})
	return cnt
}

func sha256File(path string) (string, error) {
	b, err := os.ReadFile(path)
	if err != nil {
		return "", err
	}
	sum := sha256.Sum256(b)
	return hex.EncodeToString(sum[:]), nil
}

func getPeakRSSMB() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	if runtime.GOOS == "darwin" {
		return float64(ru.Maxrss) / (1024.0 * 1024.0)
	}
	return float64(ru.Maxrss) / 1024.0
}
