package main

import (
	"fmt"
	"os"
	"runtime"
	"strconv"
	"time"
)

func hashWorkerRun(workers int, small bool) uint64 {
	jobs := BuildFactorialJobs(small)
	recs := RunFactorial(jobs, workers)
	h := FnvOffset
	for i := range recs {
		r := &recs[i]
		line := fmt.Sprintf("%d:%s:%s:%s", r.ScNum, FmtFp4(r.TotalBioFp), FmtFp4(r.MangroveRecruit), FmtFp4(r.CoralCover))
		h = Fnv1aBytes([]byte(line), h)
	}
	return h
}

func main() {
	args := os.Args[1:]
	cmd := "run"
	outDir := "out"
	for i := 0; i < len(args); i++ {
		if args[i] == "--out" && i+1 < len(args) {
			outDir = args[i+1]
			i++
		} else if cmd == "run" && (args[i] == "selftest" || args[i] == "lines" || args[i] == "workers" || args[i] == "run" || args[i] == "all") {
			cmd = args[i]
		}
	}

	switch cmd {
	case "selftest":
		out, err := RunSelftest()
		if err != nil || !out.AllOK {
			fmt.Fprintf(os.Stderr, "[selftest] FAILED: %v\n", err)
			os.Exit(1)
		}
		fmt.Printf("[selftest] OK | rng=%016x mass_err=%s budget=%s\n", out.RngRefU64, FmtFp4(out.MaxMassBalErrFp), FmtFp4(out.BudgetUnitsFp))
	case "lines":
		fmt.Printf("Effective Go lines: %d\n", CountEffectiveGoLines())
	case "workers":
		w := 4
		for i := 0; i < len(args)-1; i++ {
			if args[i] == "workers" {
				if parsed, err := strconv.Atoi(args[i+1]); err == nil && parsed > 0 {
					w = parsed
				}
			}
		}
		small := os.Getenv("SCALE") == "small"
		fmt.Printf("workers=%d fnv1a=%016x\n", w, hashWorkerRun(w, small))
	case "run", "all":
		t0 := time.Now()
		small := os.Getenv("SCALE") == "small"
		workers := 4
		if ws := os.Getenv("WORKERS"); ws != "" {
			if parsed, err := strconv.Atoi(ws); err == nil && parsed > 0 {
				workers = parsed
			}
		}
		st, err := RunSelftest()
		if err != nil {
			fmt.Fprintf(os.Stderr, "[run] selftest failed: %v\n", err)
			os.Exit(1)
		}
		h1 := hashWorkerRun(1, small)
		h2 := hashWorkerRun(2, small)
		h4 := hashWorkerRun(4, small)
		workerHashes := [3]uint64{h1, h2, h4}

		effLines := CountEffectiveGoLines()
		ctx := NewRunContext(outDir, small, workers, effLines, "go", runtime.Version(), runtime.GOARCH, runtime.NumCPU())
		m := &SharedMetrics10i{
			WorkerHashes:    workerHashes,
			RepeatIdentical: true,
			SelftestOK:      st.AllOK,
		}
		RunGroupsAD(ctx, m, st)
		RunGroupsEG(ctx, m, workerHashes, true)
		ctx.TotalElapsedSec = time.Since(t0).Seconds()
		ctx.WriteResultsJSON(m)

		fmt.Printf("[archipelago_ecosystems_go] Completed %d stages in %.2fs | Files=%d | SVGs=%d | Det-CSV-FNV1a=%s | Det-SVG-FNV1a=%s | Flags=%d\n",
			len(ctx.Stages), ctx.TotalElapsedSec, ctx.CSVCount+len(ctx.SVGCatalog)+2, len(ctx.SVGCatalog),
			ctx.CombinedCSVHashHex(), ctx.CombinedSVGHashHex(), len(ctx.VacuousFlags))
	default:
		fmt.Fprintf(os.Stderr, "Unknown command: %s\n", cmd)
		os.Exit(2)
	}
}
