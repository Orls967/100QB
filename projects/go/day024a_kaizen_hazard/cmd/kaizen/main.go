package main

import (
	"crypto/sha256"
	"day024a_kaizen_hazard/internal/eval"
	"day024a_kaizen_hazard/internal/grid"
	"day024a_kaizen_hazard/internal/ioout"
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
	workers := flag.Int("workers", 2, "number of worker goroutines (1..8)")
	outDir := flag.String("out", "out", "output directory")
	checkParity := flag.Bool("check-parity", false, "verify worker parity for 1,2,4,8 workers on mini grid")
	flag.Parse()

	specs := grid.BuildSpecs()

	if *checkParity {
		mini := specs[:24]
		var ref string
		for _, w := range []int{1, 2, 4, 8} {
			_, chk := grid.Run(mini, grid.SmallReps, w, nil)
			if ref == "" {
				ref = chk
			} else if chk != ref {
				fmt.Fprintf(os.Stderr, "PARITY MISMATCH w=%d: %s != %s\n", w, chk, ref)
				os.Exit(1)
			}
		}
		fmt.Printf("PARITY OK (workers 1/2/4/8): %s\n", ref)
		return
	}

	tStart := time.Now()
	reps := grid.FullReps
	if *mode == "small" {
		reps = grid.SmallReps
	} else if *mode != "full" {
		fmt.Fprintf(os.Stderr, "invalid --mode: %s\n", *mode)
		os.Exit(2)
	}

	projDir := findProjectDir()
	specSHA, err := sha256File(filepath.Join(projDir, "SPEC.md"))
	if err != nil {
		fmt.Fprintf(os.Stderr, "failed to hash SPEC.md: %v\n", err)
		os.Exit(1)
	}

	// Real mini-grid parity check (1 vs 4 workers) inside run (QNT-18).
	mini := specs[:24]
	_, chkW1 := grid.Run(mini, grid.SmallReps, 1, nil)
	_, chkW4 := grid.Run(mini, grid.SmallReps, 4, nil)
	parityMatch := chkW1 == chkW4 && chkW1 != ""

	vacuousTested := eval.CheckVacuousDetector()

	results, checksum := grid.Run(specs, reps, *workers, nil)
	anchors := eval.RunAnchors(checksum, specs, grid.SmallReps)
	hyps := eval.RunHypotheses(results)
	criteria, summary, flags := eval.BuildCriteria(results, anchors, hyps, parityMatch, vacuousTested, specSHA, *mode)

	totLines, catLines, nonCatLines := eval.CountLogicLines(projDir)

	if err := ioout.WriteCellsGZ(filepath.Join(*outDir, "cells.csv.gz"), results); err != nil {
		fmt.Fprintf(os.Stderr, "write cells.csv.gz: %v\n", err)
		os.Exit(1)
	}
	if err := ioout.WriteCurvesGZ(filepath.Join(*outDir, "curves.csv.gz"), results); err != nil {
		fmt.Fprintf(os.Stderr, "write curves.csv.gz: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(tStart).Seconds()
	peakMB := getPeakRSSMB()

	doc := ioout.ResultsDoc{
		Project:                "day024a",
		Seed:                   grid.Seed,
		Workers:                *workers,
		TestsCount:             1,
		RunCompletedWithoutErr: true,
		SpecSHA256:             specSHA,
		GridChecksumFNV1A:      checksum,
		Anchors:                anchors,
		Hypotheses:             hyps,
		CriteriaSummary:        summary,
		Criteria:               criteria,
		Runtime: ioout.RuntimeInfo{
			ElapsedSec: elapsed,
			PeakRSSMB:  peakMB,
			GoVersion:  runtime.Version(),
			Arch:       runtime.GOARCH,
			Workers:    *workers,
		},
		VacuousFlags:         flags,
		LogicLinesTotal:      totLines,
		LogicLinesCatalog:    catLines,
		LogicLinesNonCatalog: nonCatLines,
		TheoryItemsTotal:     22,
		TheoryItemsUnique:    22,
		DataSource:           "synthetic",
	}
	if err := ioout.WriteResultsJSON(filepath.Join(*outDir, "results.json"), doc); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("day024a (%s, w=%d): %d/%d tercapai | checksum=%s | elapsed=%.3fs | rss=%.2fMB\n",
		*mode, *workers, summary.Tercapai, summary.Total, checksum, elapsed, peakMB)
}

func findProjectDir() string {
	candidates := []string{".", "../..", "projects/go/day024a_kaizen_hazard"}
	for _, c := range candidates {
		if _, err := os.Stat(filepath.Join(c, "SPEC.md")); err == nil {
			return c
		}
	}
	return "."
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
	// On Darwin arm64/amd64, Maxrss is in bytes; on Linux it is in KiB.
	if runtime.GOOS == "darwin" {
		return float64(ru.Maxrss) / (1024.0 * 1024.0)
	}
	return float64(ru.Maxrss) / 1024.0
}
