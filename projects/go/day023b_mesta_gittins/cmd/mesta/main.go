package main

import (
	"flag"
	"fmt"
	"mesta/internal/eval"
	"mesta/internal/grid"
	"mesta/internal/ioout"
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
	outDir := flag.String("out", "../../../outputs/day023b", "output directory")
	checkParity := flag.Bool("check-parity", false, "verify worker 1/2/4/8 checksum parity on mini grid")
	flag.Parse()

	if *checkParity {
		miniIdx, miniPol := grid.BuildMiniGrids()
		var ref string
		for _, w := range []int{1, 2, 4, 8} {
			tbl := grid.EnsureNuTableForMini(18, w)
			idxRes := grid.RunIndexGrid(miniIdx, w)
			polRes := grid.RunPolicyGrid(miniPol, &tbl, w)
			cs := grid.ComputeGridChecksum(idxRes, polRes)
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
		miniIdx, miniPol := grid.BuildMiniGrids()
		tbl := grid.EnsureNuTableForMini(18, *workers)
		idxRes := grid.RunIndexGrid(miniIdx, *workers)
		polRes := grid.RunPolicyGrid(miniPol, &tbl, *workers)
		cs := grid.ComputeGridChecksum(idxRes, polRes)
		fmt.Printf("small mode: index=%d policy=%d checksum=%s elapsed=%.3fs\n",
			len(idxRes), len(polRes), cs, time.Since(t0).Seconds())
		return
	}

	t0 := time.Now()
	idxSpecs := grid.BuildFullIndexSpecs()
	polSpecs := grid.BuildFullPolicySpecs()

	idxRes := grid.RunIndexGrid(idxSpecs, *workers)
	tbl := grid.BuildNuLookupTable(idxRes)
	polRes := grid.RunPolicyGrid(polSpecs, &tbl, *workers)
	checksum := grid.ComputeGridChecksum(idxRes, polRes)

	idxGZPath := filepath.Join(*outDir, "index.csv.gz")
	idxGZBytes, err := ioout.WriteIndexCSVGZ(idxGZPath, idxRes)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write index.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	polGZPath := filepath.Join(*outDir, "policy.csv.gz")
	polGZBytes, err := ioout.WritePolicyCSVGZ(polGZPath, polRes)
	if err != nil {
		fmt.Fprintf(os.Stderr, "write policy.csv.gz failed: %v\n", err)
		os.Exit(1)
	}

	elapsed := time.Since(t0).Seconds()
	rss := peakRSSMB()
	report := eval.EvaluateAll(idxRes, polRes, idxGZBytes, polGZBytes, checksum, elapsed, rss, runtime.Version(), runtime.GOARCH, *workers)
	report.Runtime.ElapsedSec = time.Since(t0).Seconds()
	report.Runtime.PeakRSSMB = peakRSSMB()

	resPath := filepath.Join(*outDir, "results.json")
	if err := ioout.WriteResultsJSON(resPath, report); err != nil {
		fmt.Fprintf(os.Stderr, "write results.json failed: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Mesta full run complete: index=%d policy=%d total=%d checksum=%s idx_gz=%d pol_gz=%d elapsed=%.3fs rss=%.2fMB criteria=%v\n",
		len(idxRes), len(polRes), len(idxRes)+len(polRes), checksum, idxGZBytes, polGZBytes, report.Runtime.ElapsedSec, report.Runtime.PeakRSSMB, report.CriteriaSummary)
}
