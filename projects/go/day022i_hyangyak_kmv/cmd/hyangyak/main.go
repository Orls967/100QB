package main

import (
	"flag"
	"fmt"
	"hyangyak/internal/eval"
	"hyangyak/internal/grid"
	"hyangyak/internal/ioout"
	"os"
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
	mode := flag.String("mode", "full", "run mode: full or small")
	workers := flag.Int("workers", 4, "number of worker goroutines (max 4 in full mode)")
	outDir := flag.String("out", "out", "output directory")
	checkParity := flag.Bool("check-parity", false, "check worker 1/2/4/8 parity on mini grid")
	flag.Parse()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var base string
		for _, w := range []int{1, 2, 4, 8} {
			res := grid.RunGrid(mini, 20, w, grid.LockedSeed, true)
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
		res := grid.RunGrid(mini, 20, *workers, grid.LockedSeed, true)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: sets=%d checksum=%s elapsed=%.3fs\n", len(res), cs, time.Since(start).Seconds())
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
	results := grid.RunGrid(specs, 124, w, grid.LockedSeed, true)
	checksum := grid.ComputeGridChecksum(results)
	gzBytes, err := ioout.WriteGridCSVGZ(*outDir, results)
	if err != nil {
		fmt.Fprintf(os.Stderr, "WriteGridCSVGZ error: %v\n", err)
		os.Exit(1)
	}
	elapsed := time.Since(start).Seconds()
	rss := peakRSSMB()
	gzTracked := gzBytes <= 8*1024*1024

	rep := eval.EvaluateAll(results, gzBytes, gzTracked, checksum, elapsed, rss, runtime.Version(), runtime.GOARCH, w)
	if err := ioout.WriteResultsJSON(*outDir, rep); err != nil {
		fmt.Fprintf(os.Stderr, "WriteResultsJSON error: %v\n", err)
		os.Exit(1)
	}
	diag := eval.BuildSlowDiagnostics(results)
	if err := ioout.WriteDiagnosticsJSON(*outDir, diag); err != nil {
		fmt.Fprintf(os.Stderr, "WriteDiagnosticsJSON error: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Hyangyak full run complete: sets=%d checksum=%s gz_bytes=%d tracked=%t elapsed=%.3fs rss=%.2fMB diag_slow=%d criteria=%v\n",
		len(results), checksum, gzBytes, gzTracked, elapsed, rss, diag.TotalNonConverged, rep.CriteriaSummary)
}
