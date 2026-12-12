package main

import (
	"flag"
	"fmt"
	"os"
	"runtime"
	"syscall"
	"time"
	"tulou/internal/eval"
	"tulou/internal/grid"
	"tulou/internal/ioout"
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
	outDir := flag.String("out", "../../../outputs/day023e", "Output directory")
	checkParity := flag.Bool("check-parity", false, "Verify worker parity across 1, 2, 4, 8 workers on mini grid")
	flag.Parse()

	rules := grid.BuildQuadRules()

	if *checkParity {
		mini := grid.BuildMiniSpecs()
		var base string
		for _, w := range []int{1, 2, 4, 8} {
			cs := grid.ComputeGridChecksum(grid.RunGrid(mini, &rules, w))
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
		res := grid.RunGrid(mini, &rules, *workers)
		cs := grid.ComputeGridChecksum(res)
		fmt.Printf("small mode: cells=%d checksum=%s elapsed=%.3fs\n", len(res), cs, time.Since(t0).Seconds())
		return
	}

	specs := grid.BuildFullSpecs()
	cells := grid.RunGrid(specs, &rules, *workers)
	cs := grid.ComputeGridChecksum(cells)

	lamBytes, err := ioout.WriteLambdaGZ(*outDir, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "WriteLambdaGZ error: %v\n", err)
		os.Exit(1)
	}
	portBytes, err := ioout.WritePortfolioGZ(*outDir, cells)
	if err != nil {
		fmt.Fprintf(os.Stderr, "WritePortfolioGZ error: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(t0).Seconds()
	rss := peakRSSMB()
	report := eval.EvaluateAll(cells, &rules, lamBytes, portBytes, cs, elapsed, rss, runtime.Version(), runtime.GOARCH, *workers)
	if err := ioout.WriteResultsJSON(*outDir, report); err != nil {
		fmt.Fprintf(os.Stderr, "WriteResultsJSON error: %v\n", err)
		os.Exit(1)
	}
	fmt.Printf("Tulou full run complete: cells=%d checksum=%s lambda_gz=%d portfolio_gz=%d elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(cells), cs, lamBytes, portBytes, elapsed, rss, report.CriteriaSummary)
}
