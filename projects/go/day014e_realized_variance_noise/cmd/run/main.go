package main

import (
	"flag"
	"fmt"
	"os"
	"runtime"
	"time"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/grid"
)

func main() {
	small := flag.Bool("small", false, "run fast small mode")
	workers := flag.Int("workers", 8, "worker goroutine count")
	seed := flag.Uint64("seed", 20261203, "base PRNG seed")
	outDir := flag.String("out-dir", "outputs/day014e", "output directory")
	noOutputs := flag.Bool("no-outputs", false, "skip writing CSV/JSON/SVG")
	checkParity := flag.Bool("check-parity", false, "verify bit-identical results across workers 1/2/4/8")
	flag.Parse()

	cfg := grid.DefaultConfig()
	cfg.Seed = *seed
	cfg.Workers = *workers
	if *small {
		cfg.NSentinel = 4000
		cfg.NGrid = 400
	}
	if *noOutputs {
		cfg.WriteOutputs = false
	}

	if *checkParity {
		var checksums []uint64
		for _, w := range []int{1, 2, 4, 8} {
			pCfg := cfg
			pCfg.Workers = w
			pCfg.WriteOutputs = false
			res, err := grid.RunPipeline(pCfg, *outDir)
			if err != nil {
				fmt.Fprintf(os.Stderr, "parity run failed: %v\n", err)
				os.Exit(1)
			}
			fmt.Printf("workers=%d checksum=0x%016x tercapai=%d/%d\n", w, res.GridChecksum, res.Summary.Tercapai, res.Summary.Total)
			checksums = append(checksums, res.GridChecksum)
		}
		for i := 1; i < len(checksums); i++ {
			if checksums[i] != checksums[0] {
				fmt.Fprintf(os.Stderr, "worker parity mismatch: %x\n", checksums)
				os.Exit(1)
			}
		}
		fmt.Printf("PARITY OK (%s/%s): 0x%016x\n", runtime.GOOS, runtime.GOARCH, checksums[0])
		return
	}

	t0 := time.Now()
	res, err := grid.RunPipeline(cfg, *outDir)
	if err != nil {
		fmt.Fprintf(os.Stderr, "pipeline error: %v\n", err)
		os.Exit(1)
	}
	elapsed := time.Since(t0).Seconds()
	fmt.Printf("day014e done in %.3fs (%s/%s, workers=%d) | checksum=0x%016x | tercapai=%d/%d belum_tercapai=%d hampa=%d\n",
		elapsed, runtime.GOOS, runtime.GOARCH, cfg.Workers, res.GridChecksum, res.Summary.Tercapai, res.Summary.Total, res.Summary.BelumTercapai, res.Summary.Hampa)
	for _, c := range res.Criteria {
		fmt.Printf("  [%s] %s: %s (thr: %s)\n", c.Status, c.ID, c.Measured, c.Threshold)
	}
}
