package main

import (
	"cynefin/internal/eval"
	"cynefin/internal/grid"
	"cynefin/internal/ioout"
	"cynefin/internal/kou"
	"cynefin/internal/special"
	"cynefin/internal/transform"
	"flag"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"time"
)

func main() {
	mode := flag.String("mode", "full", "small or full")
	workers := flag.Int("workers", 8, "number of workers")
	outDir := flag.String("out", "out", "output directory")
	checkParity := flag.Bool("check-parity", false, "check 1/2/4/8 worker parity")
	flag.Parse()

	const seed uint64 = 2026121014

	// Verify Engine 1 primary route (Laplace-Stehfest) on lambda=0 BS; fallback to Gil-Pelaez if > 1e-8.
	bsRef := special.BSCall(100, 100, 0.05, 0.01, 0.16, 0.25)
	lapBS := transform.LaplaceStehfestCall(
		kou.NewParams(100, 100, 0.05, 0.01, 0.16, 0.0, 0.20, 6.0, 4.0, 0.25),
		14,
	)
	if math.Abs(lapBS-bsRef) > 1e-8 {
		transform.RouteUsed = "gil_pelaez"
	}

	if *checkParity {
		var ref uint64
		for i, w := range []int{1, 2, 4, 8} {
			cfg := grid.Config{SmallMode: true, Workers: w, Seed: seed, R: 480, MCPairs: 128}
			cells := grid.RunGrid(cfg)
			ck := grid.ComputeChecksum(cells)
			fmt.Printf("workers=%d checksum=0x%016x\n", w, ck)
			if i == 0 {
				ref = ck
			} else if ck != ref {
				fmt.Fprintf(os.Stderr, "PARITY MISMATCH on workers=%d\n", w)
				os.Exit(1)
			}
		}
		fmt.Println("PARITY OK: bit-identical across 1/2/4/8 workers")
		return
	}

	t0 := time.Now()
	cfg := grid.Config{
		SmallMode: *mode == "small",
		Workers:   *workers,
		Seed:      seed,
		R:         480,
		MCPairs:   128,
	}
	cells := grid.RunGrid(cfg)
	checksum := grid.ComputeChecksum(cells)
	elapsed := time.Since(t0).Seconds()

	projDir := "."
	specSHA := ioout.ComputeFileSHA256(filepath.Join(projDir, "SPEC.md"))
	if specSHA == "" {
		projDir = "projects/go/day021n_cynefin_kou"
		specSHA = ioout.ComputeFileSHA256(filepath.Join(projDir, "SPEC.md"))
	}

	var ms runtime.MemStats
	runtime.ReadMemStats(&ms)

	// Real runtime checks (QNT-18): 1/2/4/8 small-mode parity, PIDE/MC package independence, 3-trigger vacuous detector.
	parityVerified := true
	var refPar uint64
	for i, w := range []int{1, 2, 4, 8} {
		pcfg := grid.Config{SmallMode: true, Workers: w, Seed: seed, R: 480, MCPairs: 128}
		ck := grid.ComputeChecksum(grid.RunGrid(pcfg))
		if i == 0 {
			refPar = ck
		} else if ck != refPar {
			parityVerified = false
		}
	}

	pideSrc, errPide := os.ReadFile(filepath.Join(projDir, "internal", "pide", "pide.go"))
	mcSrc, errMC := os.ReadFile(filepath.Join(projDir, "internal", "mc", "mc.go"))
	pkgIndepVerified := errPide == nil && errMC == nil &&
		!strings.Contains(string(pideSrc), "internal/cos") &&
		!strings.Contains(string(pideSrc), "internal/transform") &&
		!strings.Contains(string(mcSrc), "internal/cos") &&
		!strings.Contains(string(mcSrc), "internal/transform")

	var tmpVac []eval.VacuousFlag
	v1 := eval.EvaluateCriterion(true, false, true, 1e-13, eval.SeFloor, 5.0, 1.0, "T1", &tmpVac)
	v2 := eval.EvaluateCriterion(true, false, true, 1e-3, eval.SeFloor, 1500.0, 1.0, "T2", &tmpVac)
	v3 := eval.EvaluateCriterion(true, false, true, 1e-3, eval.SeFloor, 5.0, 60.0, "T3", &tmpVac)
	vacDetVerified := v1 == "hampa" && v2 == "hampa" && v3 == "hampa" && len(tmpVac) == 3

	// go vet / go test -race require external toolchain invocation outside this binary
	raceVetInRun := false

	eb := eval.EvaluateAll(cells, parityVerified, pkgIndepVerified, raceVetInRun, specSHA != "", vacDetVerified, seed)
	meta := ioout.Meta{
		Workers:     *workers,
		Seed:        seed,
		Checksum:    checksum,
		ElapsedSec:  elapsed,
		Mode:        *mode,
		SpecSHA256:  specSHA,
		PeakRSSByte: ms.Sys,
	}
	if err := ioout.WriteOutputs(*outDir, projDir, cells, eb, meta); err != nil {
		fmt.Fprintf(os.Stderr, "write error: %v\n", err)
		os.Exit(1)
	}

	fmt.Printf("Cynefin (%s, workers=%d, route=%s) done in %.3fs | checksum=0x%016x | tercapai=%d sebagian=%d belum=%d hampa=%d\n",
		*mode, *workers, transform.RouteUsed, elapsed, checksum,
		eb.Summary.Tercapai, eb.Summary.Sebagian, eb.Summary.BelumTercapai, eb.Summary.Hampa)
}
