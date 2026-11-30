package main

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"sort"
	"strconv"
	"strings"

	"day011f_kintsugi_go/internal/analytics"
	"day011f_kintsugi_go/internal/model"
	"day011f_kintsugi_go/internal/pairs"
	"day011f_kintsugi_go/internal/registry"
	"day011f_kintsugi_go/internal/rng"
	"day011f_kintsugi_go/internal/scenarios"
	"day011f_kintsugi_go/internal/stages"
)

func countLogicalGoLines() int {
	total := 0
	for _, root := range []string{"cmd", "internal"} {
		_ = filepath.Walk(root, func(p string, info os.FileInfo, err error) error {
			if err != nil || info.IsDir() || !strings.HasSuffix(p, ".go") {
				return nil
			}
			raw, rerr := os.ReadFile(p)
			if rerr != nil {
				return nil
			}
			for _, ln := range strings.Split(string(raw), "\n") {
				s := strings.TrimSpace(ln)
				if s != "" && !strings.HasPrefix(s, "//") {
					total++
				}
			}
			return nil
		})
	}
	return total
}

func runSelftest() int {
	r1 := rng.NewXoshiro256(registry.MasterSeed)
	r2 := rng.NewXoshiro256(registry.MasterSeed)
	v1, v2 := r1.Next(), r2.Next()
	if v1 != v2 || v1 == 0 {
		fmt.Fprintln(os.Stderr, "[selftest] FAIL: PRNG")
		return 1
	}

	roles := registry.BuildRoles275()
	ents := registry.BuildEntities850(&roles)
	ra := registry.AuditRegistry(&ents, &roles)
	if !ra.OK {
		fmt.Fprintf(os.Stderr, "[selftest] FAIL: registry unused=%d min=%d\n", ra.UnusedRoles, ra.MinPerRole)
		return 1
	}
	if !model.VerifyModelFixturesAndNegatives() || !model.Verify75EcosystemFixtures() {
		fmt.Fprintln(os.Stderr, "[selftest] FAIL: model or 75 ecosystem fixtures")
		return 1
	}
	ecoBench := model.RunEcosystemControlBenchmarks()
	var ecoVals [registry.NumEcosystems]float64
	for i := 0; i < registry.NumEcosystems; i++ {
		ecoVals[i] = ecoBench[i].PreserveRatio
	}
	_, _, _, stdE := analytics.ComputeEcosystemDispersion(&ecoVals)
	if stdE <= 0.0 {
		fmt.Fprintln(os.Stderr, "[selftest] FAIL: zero ecosystem dispersion")
		return 1
	}

	compat := registry.BuildRoleCompatMatrix(&roles)
	tables := pairs.BuildPairsTable(&ents, &compat)
	if !pairs.TestHoledPairTableNegativeControl(tables) {
		fmt.Fprintln(os.Stderr, "[selftest] FAIL: holed pair negative control")
		return 1
	}

	var bmp [pairs.BitmapWords]uint64
	sr0 := pairs.EvaluateScenarioPairs(tables, &bmp, 0, 0, 2, 2, 1, 1, 0)
	sr8 := pairs.EvaluateScenarioPairs(tables, &bmp, 8, 0, 2, 2, 1, 1, 8)
	if sr0.BalanceResidual != 0 || sr8.BalanceResidual != 0 || sr0.ObservedPairs != int32(registry.ExpectedDirectedPairs) || sr0.MissingPairs != 0 || sr8.PreserveRatio <= sr0.PreserveRatio {
		fmt.Fprintln(os.Stderr, "[selftest] FAIL: scenario balance or coverage")
		return 1
	}

	h1 := scenarios.HashWorkerRun(tables, 1, true)
	h4 := scenarios.HashWorkerRun(tables, 4, true)
	h8 := scenarios.HashWorkerRun(tables, 8, true)
	if h1 != h4 || h4 != h8 {
		fmt.Fprintf(os.Stderr, "[selftest] FAIL: worker parity %016x vs %016x vs %016x\n", h1, h4, h8)
		return 1
	}

	fmt.Printf("[selftest] OK | rng=%016x ent=%d role=%d pairs=%d hole_neg=true ref_pres=%.6f res=%d parity=%016x\n",
		v1, registry.NumEntities, registry.NumRoles, sr0.ObservedPairs, sr0.PreserveRatio, sr0.BalanceResidual, h8)
	return 0
}

func main() {
	cmd := "run"
	if len(os.Args) > 1 {
		cmd = os.Args[1]
	}
	outDir := "../../../outputs/day011f"
	workers := 8
	for i := 2; i < len(os.Args); i++ {
		if os.Args[i] == "--out" && i+1 < len(os.Args) {
			outDir = os.Args[i+1]
			i++
		} else if os.Args[i] == "--workers" && i+1 < len(os.Args) {
			if w, err := strconv.Atoi(os.Args[i+1]); err == nil && w > 0 {
				workers = w
			}
			i++
		}
	}

	switch cmd {
	case "selftest":
		os.Exit(runSelftest())
	case "workers":
		w := workers
		if len(os.Args) > 2 {
			if pw, err := strconv.Atoi(os.Args[2]); err == nil && pw > 0 {
				w = pw
			}
		}
		roles := registry.BuildRoles275()
		ents := registry.BuildEntities850(&roles)
		compat := registry.BuildRoleCompatMatrix(&roles)
		tables := pairs.BuildPairsTable(&ents, &compat)
		h := scenarios.HashWorkerRun(tables, w, true)
		fmt.Printf("workers=%d small=true fnv1a=%016x\n", w, h)
	case "small":
		lines := countLogicalGoLines()
		s, err := stages.RunFull138Stages(outDir, true, workers, lines, true)
		if err != nil {
			fmt.Fprintf(os.Stderr, "error: %v\n", err)
			os.Exit(1)
		}
		fmt.Printf("[kintsugi-small] stages=%d time=%.2fs rows=%d svgs=%d max_svg=%dB manifest=%d const_cols=%d det_csv=%016x det_svg=%016x flags=%d\n",
			s.StagesCompleted, s.ElapsedSec, s.ScenarioRows, s.SVGCount, s.MaxSVGBytes, s.LogicalManifest, s.ConstantColumns, s.DetCSVHash, s.DetSVGHash, s.VacuousFlags)
	case "run":
		lines := countLogicalGoLines()
		s, err := stages.RunFull138Stages(outDir, false, workers, lines, true)
		if err != nil {
			fmt.Fprintf(os.Stderr, "error: %v\n", err)
			os.Exit(1)
		}
		fmt.Printf("[kintsugi-run] stages=%d time=%.2fs rows=%d svgs=%d max_svg=%dB manifest=%d const_cols=%d det_csv=%016x det_svg=%016x flags=%d\n",
			s.StagesCompleted, s.ElapsedSec, s.ScenarioRows, s.SVGCount, s.MaxSVGBytes, s.LogicalManifest, s.ConstantColumns, s.DetCSVHash, s.DetSVGHash, s.VacuousFlags)
	case "bench":
		lines := countLogicalGoLines()
		times := make([]float64, 3)
		hashes := make([]uint64, 3)
		for r := 0; r < 3; r++ {
			bdir := filepath.Join(outDir, fmt.Sprintf("bench_%d", r+1))
			s, err := stages.RunFull138Stages(bdir, true, workers, lines, r == 0)
			if err != nil {
				fmt.Fprintf(os.Stderr, "error: %v\n", err)
				os.Exit(1)
			}
			times[r] = s.ElapsedSec
			hashes[r] = s.DetCSVHash
		}
		sorted := append([]float64(nil), times...)
		sort.Float64s(sorted)
		med := sorted[1]
		devs := []float64{math.Abs(times[0] - med), math.Abs(times[1] - med), math.Abs(times[2] - med)}
		sort.Float64s(devs)
		mad := devs[1]
		ident := hashes[0] == hashes[1] && hashes[1] == hashes[2]
		fmt.Printf("{\"runs\":[%.4f,%.4f,%.4f],\"median_sec\":%.4f,\"mad_sec\":%.4f,\"identical\":%v,\"hash\":\"%016x\"}\n",
			times[0], times[1], times[2], med, mad, ident, hashes[0])
	case "finalize":
		if err := stages.FinalizeResultsJSON(outDir); err != nil {
			fmt.Fprintf(os.Stderr, "finalize error: %v\n", err)
			os.Exit(1)
		}
		fmt.Println("[finalize] C15_ArchiveParity synced to tercapai in results.json")
	default:
		fmt.Fprintln(os.Stderr, "Usage: kintsugi [selftest|small|run|bench|workers N|finalize] [--out DIR] [--workers N]")
		os.Exit(2)
	}
}
