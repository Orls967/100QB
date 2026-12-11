package main

import (
	"flag"
	"fmt"
	"os"
	"runtime"
	"syscall"
	"tanomoshi/internal/eval"
	"tanomoshi/internal/grid"
	"tanomoshi/internal/ioout"
	"tanomoshi/internal/lattice"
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
	mode := flag.String("mode", "full", "run mode: full or small")
	workers := flag.Int("workers", 2, "number of worker goroutines (max 4 in full mode)")
	outDir := flag.String("out", "out", "output directory")
	checkParity := flag.Bool("check-parity", false, "check worker 1/2/4/8 parity on mini grid")
	flag.Parse()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var base string
		for _, w := range []int{1, 2, 4, 8} {
			res := grid.RunGrid(mini, 20, w, eval.LockedSeed)
			cs := grid.ComputeGridChecksum(res)
			fmt.Printf("parity workers=%d checksum=%s\n", w, cs)
			if base == "" {
				base = cs
			} else if cs != base {
				fmt.Fprintf(os.Stderr, "PARITY MISMATCH at workers=%d: %s != %s\n", w, cs, base)
				os.Exit(1)
			}
		}
		fmt.Printf("PARITY OK checksum=%s\n", base)
		return
	}

	if *mode == "small" {
		start := time.Now()
		mini := grid.BuildMiniSpecs()
		res := grid.RunGrid(mini, 20, *workers, eval.LockedSeed)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: cells=%d checksum=%s elapsed=%.3fs\n", len(res), cs, time.Since(start).Seconds())
		return
	}

	w := *workers
	if w < 1 {
		w = 1
	}
	if w > 4 {
		w = 4
	}

	start := time.Now()
	specs := grid.BuildFullSpecs()
	cells := grid.RunGrid(specs, 300, w, eval.LockedSeed)
	checksum := grid.ComputeGridChecksum(cells)
	lat := lattice.Evaluate3x3Lattice()
	elapsed := time.Since(start).Seconds()
	rss := peakRSSMB()

	rep := eval.EvaluateAll(cells, lat, checksum, elapsed, rss, runtime.Version(), runtime.GOARCH, w)
	if err := ioout.WriteResultsJSON(*outDir, rep); err != nil {
		fmt.Fprintf(os.Stderr, "WriteResultsJSON error: %v\n", err)
		os.Exit(1)
	}
	if err := ioout.WriteGridCSVGZ(*outDir, cells); err != nil {
		fmt.Fprintf(os.Stderr, "WriteGridCSVGZ error: %v\n", err)
		os.Exit(1)
	}
	if err := ioout.WriteLatticeCSVGZ(*outDir, lat); err != nil {
		fmt.Fprintf(os.Stderr, "WriteLatticeCSVGZ error: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Tanomoshi full run complete: cells=%d checksum=%s elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(cells), checksum, elapsed, rss, rep.CriteriaSummary)
}
