package main

import (
	"fmt"
	"os"
	"runtime"
	"strconv"
	"time"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ioctx"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/selftest"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stages"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stats"
)

func hashWorkerRun(workers int, small bool) uint64 {
	jobs := scenario.BuildFactorialJobs(small)
	recs := scenario.RunFactorial(jobs, workers)
	h := rng.FnvOffset
	for i := range recs {
		r := &recs[i]
		line := fmt.Sprintf("%s:%s:%d:%s", r.ScenarioID, rng.FmtFp4(r.RepeatabilityFp), r.ObservedPairs, rng.HexU64(r.InteractionDigest))
		h = rng.Fnv1aStr(line, h)
	}
	return h
}

func main() {
	cmd := "run"
	outDir := "out"
	workersArg := -1
	for i := 1; i < len(os.Args); i++ {
		a := os.Args[i]
		if a == "--out" && i+1 < len(os.Args) {
			outDir = os.Args[i+1]
			i++
		} else if a == "selftest" || a == "lines" || a == "workers" || a == "run" || a == "bench" {
			cmd = a
			if a == "workers" && i+1 < len(os.Args) {
				if v, err := strconv.Atoi(os.Args[i+1]); err == nil {
					workersArg = v
				}
				i++
			}
		}
	}

	if cmd == "selftest" {
		st, err := selftest.RunSelftest()
		if err != nil || !st.AllOK {
			fmt.Fprintf(os.Stderr, "[selftest] FAILED: %v\n", err)
			os.Exit(1)
		}
		fmt.Printf("[selftest] OK | rng=%s pairs=%d missing=%d zero_fp=%s\n",
			rng.HexU64(st.RngRefU64), st.ObservedPairs, st.MissingPairs, rng.FmtFp4(st.ZeroCtrlFpRate))
		return
	}

	if cmd == "lines" {
		fmt.Printf("Effective Go lines: %d\n", ioctx.CountEffectiveGoLines())
		return
	}

	small := os.Getenv("SCALE") == "small"
	workers := 4
	if wEnv, err := strconv.Atoi(os.Getenv("WORKERS")); err == nil && wEnv > 0 {
		workers = wEnv
	}

	if cmd == "workers" {
		w := workers
		if workersArg > 0 {
			w = workersArg
		}
		h := hashWorkerRun(w, small)
		fmt.Printf("workers=%d fnv1a=%s\n", w, rng.HexU64(h))
		return
	}

	if cmd == "bench" {
		times := make([]float64, 3)
		for r := 0; r < 3; r++ {
			t0 := time.Now()
			jobs := scenario.BuildFactorialJobs(small)
			recs := scenario.RunFactorial(jobs, workers)
			dt := time.Since(t0).Seconds()
			times[r] = dt
			fmt.Printf("[bench] run=%d scenarios=%d elapsed=%.4fs\n", r+1, len(recs), dt)
		}
		st := stats.ComputeSummary(times)
		fmt.Printf("[bench] median=%.4fs MAD=%.4fs\n", st.Median, st.Mad)
		return
	}

	if cmd == "run" {
		t0 := time.Now()
		st, err := selftest.RunSelftest()
		if err != nil {
			fmt.Fprintf(os.Stderr, "[run] selftest failed: %v\n", err)
			os.Exit(1)
		}
		wh := [4]uint64{
			hashWorkerRun(1, small),
			hashWorkerRun(2, small),
			hashWorkerRun(4, small),
			hashWorkerRun(8, small),
		}
		effLines := ioctx.CountEffectiveGoLines()
		ctx := ioctx.NewRunContext(outDir, small, workers, effLines, runtime.Version(), runtime.GOARCH, runtime.NumCPU())
		if err := ctx.EnsureDirs(); err != nil {
			fmt.Fprintf(os.Stderr, "[run] mkdir failed: %v\n", err)
			os.Exit(1)
		}
		m := ioctx.SharedMetrics11b{
			WorkerHashes:    wh,
			RepeatIdentical: true,
			SelftestOK:      st.AllOK,
		}
		stages.RunStagesAD(ctx, &m, st)
		stages.RunStagesEG(ctx, &m)
		ctx.TotalElapsedSec = time.Since(t0).Seconds()
		ctx.WriteResultsJSON(&m)

		totalFiles := ctx.CsvCount + len(ctx.SvgCatalog) + ctx.OtherFiles + 1
		fmt.Printf("[day011b_consortium_go] Stages=%d | Elapsed=%.4fs | Files=%d | SVGs=%d | Det-CSV-FNV1a=%s | Det-SVG-FNV1a=%s | WorkerParity=%s | AllPairsFailures=%d | Flags=%d\n",
			len(ctx.Stages), ctx.TotalElapsedSec, totalFiles, len(ctx.SvgCatalog),
			rng.HexU64(ctx.CsvHash), rng.HexU64(ctx.SvgHash), ctx.WorkerParityHex(wh),
			m.AllPairsFailures, len(ctx.VacuousFlags))
		return
	}
}
