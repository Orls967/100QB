package main

import (
	"flag"
	"fmt"
	"os"
	"runtime"
	"syscall"
	"time"
	"wuxing/internal/eval"
	"wuxing/internal/grid"
	"wuxing/internal/ioout"
)

func peakRSSMB() float64 {
	var ru syscall.Rusage
	if err := syscall.Getrusage(syscall.RUSAGE_SELF, &ru); err != nil {
		return 0
	}
	return float64(ru.Maxrss) / (1024.0 * 1024.0)
}

func main() {
	mode := flag.String("mode", "full", "Execution mode: full or small")
	workers := flag.Int("workers", 2, "Number of worker goroutines")
	outDir := flag.String("out", "../../../outputs/day023f", "Output directory")
	checkParity := flag.Bool("check-parity", false, "Verify worker parity across 1, 2, 4, 8 workers on mini grid")
	flag.Parse()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var base string
		for _, w := range []int{1, 2, 4, 8} {
			cs := grid.ComputeGridChecksum(grid.RunGrid(mini, w))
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

	t0 := time.Now()
	if *mode == "small" {
		mini := grid.BuildMiniSpecs()
		res := grid.RunGrid(mini, *workers)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: cells=%d checksum=%s elapsed=%.3fs\n", len(res), cs, time.Since(t0).Seconds())
		return
	}

	specs := grid.BuildFullSpecs()
	cells := grid.RunGrid(specs, *workers)
	cs := grid.ComputeGridChecksum(cells)

	cellsBytes, err := ioout.WriteCellsGZ(*outDir, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "WriteCellsGZ error: %v\n", err)
		os.Exit(1)
	}
	addBytes, err := ioout.WriteAdditiveGZ(*outDir, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "WriteAdditiveGZ error: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(t0).Seconds()
	rss := peakRSSMB()
	report := eval.EvaluateAll(cells, specs, cellsBytes, addBytes, cs, elapsed, rss, runtime.Version(), runtime.GOARCH, *workers)
	if err := ioout.WriteResultsJSON(*outDir, report); err != nil {
		fmt.Fprintf(os.Stderr, "WriteResultsJSON error: %v\n", err)
		os.Exit(1)
	}
	fmt.Printf("Wuxing full run complete: cells=%d checksum=%s cells_gz=%d add_gz=%d elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(cells), cs, cellsBytes, addBytes, elapsed, rss, report.CriteriaSummary)
}
