package main

import (
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"
)

func countEffectiveGoLines() int {
	entries, err := os.ReadDir(".")
	if err != nil {
		return 0
	}
	total := 0
	for _, ent := range entries {
		if ent.IsDir() || filepath.Ext(ent.Name()) != ".go" {
			continue
		}
		b, err := os.ReadFile(ent.Name())
		if err != nil {
			continue
		}
		for _, line := range strings.Split(string(b), "\n") {
			t := strings.TrimSpace(line)
			if t != "" && !strings.HasPrefix(t, "//") {
				total++
			}
		}
	}
	return total
}

func hashWorkerRun(workers int, small bool) uint64 {
	city := BuildKotaSenandika()
	jobs := BuildFactorialJobs(small)
	recs := RunFactorial(&city, jobs, workers)
	h := FNVOffset
	for _, r := range recs {
		s := fmt.Sprintf("%d:%.6f:%.6f:%d:%.6f", r.ScNum, r.LDayEqDB, r.OccExposureIdx, r.ImprovedCount, r.EnergyDeltaPct)
		h = FNV1aBytes([]byte(s), h)
	}
	return h
}

func main() {
	cmd := "run"
	if len(os.Args) > 1 {
		cmd = os.Args[1]
	}

	switch cmd {
	case "selftest":
		if _, err := RunSelftest(); err != nil {
			fmt.Fprintf(os.Stderr, "[selftest] FAILED: %v\n", err)
			os.Exit(1)
		}
	case "lines":
		fmt.Printf("Effective Go lines: %d\n", countEffectiveGoLines())
	case "workers":
		w := 4
		if len(os.Args) > 2 {
			if parsed, err := strconv.Atoi(os.Args[2]); err == nil {
				w = parsed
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
		goLines := countEffectiveGoLines()
		stOut, err := RunSelftest()
		if err != nil {
			fmt.Fprintf(os.Stderr, "[run] selftest failed: %v\n", err)
			os.Exit(1)
		}

		h1 := hashWorkerRun(1, small)
		h2 := hashWorkerRun(2, small)
		h4 := hashWorkerRun(4, small)
		workerHashes := [3]uint64{h1, h2, h4}

		city := BuildKotaSenandika()
		ctx := NewRunContext(small, workers, goLines, runtime.Version(), runtime.GOARCH, runtime.NumCPU())
		ctx.SelftestOK = true
		var m SharedMetrics10f
		RunGroupsAD(ctx, &city, &m, stOut)
		RunGroupsEG(ctx, &city, &m, workerHashes, true)

		ctx.TotalElapsedSec = time.Since(t0).Seconds()
		ctx.WriteResultsJSON(&m)

		fmt.Printf(
			"[urban_noise_atlas] Completed %d stages in %.2fs | Files=%d | SVGs=%d | Det-CSV-FNV1a=%s | Flags=%d\n",
			len(ctx.Stages), ctx.TotalElapsedSec, len(ctx.Files)+len(ctx.SvgCatalog)+2, len(ctx.SvgCatalog), ctx.CombinedCSVHashHex(), len(ctx.VacuousFlags),
		)
	default:
		fmt.Fprintf(os.Stderr, "Unknown command: %s (expected selftest | run | workers <N> | lines)\n", cmd)
		os.Exit(2)
	}
}
