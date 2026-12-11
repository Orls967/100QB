package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"pnyx/internal/dynamics"
	"pnyx/internal/eval"
	"pnyx/internal/grid"
	"pnyx/internal/ioout"
	"runtime"
	"syscall"
	"time"
)

func peakRSSMB() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	// macOS darwin reports Maxrss in bytes; Linux reports KiB.
	if runtime.GOOS == "darwin" {
		return float64(ru.Maxrss) / (1024.0 * 1024.0)
	}
	return float64(ru.Maxrss) / 1024.0
}

func main() {
	mode := flag.String("mode", "full", "execution mode: full or small")
	workers := flag.Int("workers", 2, "number of worker goroutines")
	outDir := flag.String("out", "../../../outputs/day023a", "output directory")
	checkParity := flag.Bool("check-parity", false, "verify worker 1/2/4/8 checksum parity on mini grid")
	flag.Parse()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var ref string
		for _, w := range []int{1, 2, 4, 8} {
			res := grid.RunGrid(mini, 200, w, grid.LockedSeed)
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
		res := grid.RunGrid(mini, 200, *workers, grid.LockedSeed)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: cells=%d runs=%d checksum=%s elapsed=%.3fs\n",
			len(res), len(res)*3, cs, time.Since(t0).Seconds())
		return
	}

	t0 := time.Now()
	specs := grid.BuildFullSpecs()
	cells := grid.RunGrid(specs, dynamics.DefaultRounds, *workers, grid.LockedSeed)
	checksum := grid.ComputeGridChecksum(cells)

	gridGZPath := filepath.Join(*outDir, "grid.csv.gz")
	gridGZBytes, err := ioout.WriteGridCSVGZ(gridGZPath, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write grid.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	runsGZPath := filepath.Join(*outDir, "runs.csv.gz")
	runsGZBytes, err := ioout.WriteRunsCSVGZ(runsGZPath, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write runs.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(t0).Seconds()
	rss := peakRSSMB()
	report := eval.EvaluateAll(cells, gridGZBytes, runsGZBytes, checksum, elapsed, rss, runtime.Version(), runtime.GOARCH, *workers)
	report.Runtime.ElapsedSec = time.Since(t0).Seconds()
	report.Runtime.PeakRSSMB = peakRSSMB()

	resPath := filepath.Join(*outDir, "results.json")
	if err := ioout.WriteResultsJSON(resPath, report); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json failed: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Pnyx full run complete: cells=%d runs=%d checksum=%s grid_gz=%d runs_gz=%d elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(cells), len(cells)*3, checksum, gridGZBytes, runsGZBytes, report.Runtime.ElapsedSec, report.Runtime.PeakRSSMB, report.CriteriaSummary)
}
