package main

import (
	"flag"
	"fmt"
	"koinonia/internal/eval"
	"koinonia/internal/grid"
	"koinonia/internal/ioout"
	"os"
	"path/filepath"
	"runtime"
	"syscall"
	"time"
)

func peakRSSMB() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	if runtime.GOOS == "darwin" {
		return float64(ru.Maxrss) / (1024.0 * 1024.0)
	}
	return float64(ru.Maxrss) / 1024.0
}

func main() {
	mode := flag.String("mode", "full", "execution mode: full or small")
	workers := flag.Int("workers", 2, "number of worker goroutines")
	outDir := flag.String("out", "../../../outputs/day023c", "output directory")
	checkParity := flag.Bool("check-parity", false, "verify worker 1/2/4/8 checksum parity on mini grid")
	flag.Parse()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var ref string
		for _, w := range []int{1, 2, 4, 8} {
			res := grid.RunGrid(mini, w)
			cs := grid.ComputeGridChecksum(res)
			fmt.Printf("parity workers=%d checksum=%s\n", w, cs)
			if ref == "" {
				ref = cs
			} else if cs != ref {
				fmt.Fprintf(os.Stderr, "PARITY MISMATCH workers=%d got=%s want=%s\n", w, cs, ref)
				os.Exit(1)
			}
		}
		fmt.Printf("PARITY OK checksum=%s\n", ref)
		return
	}

	if *mode == "small" {
		t0 := time.Now()
		mini := grid.BuildMiniSpecs()
		res := grid.RunGrid(mini, *workers)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: cells=%d checksum=%s elapsed=%.3fs\n", len(res), cs, time.Since(t0).Seconds())
		return
	}

	t0 := time.Now()
	specs := grid.BuildFullSpecs()
	cells := grid.RunGrid(specs, *workers)
	checksum := grid.ComputeGridChecksum(cells)

	cellsGZPath := filepath.Join(*outDir, "cells.csv.gz")
	cellsGZBytes, err := ioout.WriteCellsCSVGZ(cellsGZPath, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write cells.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	pathsGZPath := filepath.Join(*outDir, "paths.csv.gz")
	pathsGZBytes, err := ioout.WritePathsCSVGZ(pathsGZPath, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write paths.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(t0).Seconds()
	rss := peakRSSMB()
	report := eval.EvaluateAll(cells, cellsGZBytes, pathsGZBytes, checksum, elapsed, rss, runtime.Version(), runtime.GOARCH, *workers)
	report.Runtime.ElapsedSec = time.Since(t0).Seconds()
	report.Runtime.PeakRSSMB = peakRSSMB()

	resPath := filepath.Join(*outDir, "results.json")
	if err := ioout.WriteResultsJSON(resPath, report); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json failed: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Koinonia full run complete: cells=%d checksum=%s cells_gz=%d paths_gz=%d elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(cells), checksum, cellsGZBytes, pathsGZBytes, report.Runtime.ElapsedSec, report.Runtime.PeakRSSMB, report.CriteriaSummary)
}
