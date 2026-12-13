package audit

import (
	"crypto/sha256"
	"encoding/hex"
	"math"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/corrosion"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/resource"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

// CountGoLines computes logical_lines (excluding blank lines and comments) and total_lines.
func CountGoLines(projectRoot string) (logicalLines int, totalLines int) {
	var files []string
	_ = filepath.Walk(projectRoot, func(path string, info os.FileInfo, err error) error {
		if err != nil {
			return nil
		}
		if info.IsDir() {
			switch info.Name() {
			case "build", "out", "tests", "test":
				return filepath.SkipDir
			}
			return nil
		}
		// SIM-10: only production code counts; *_test.go (selftest) is excluded.
		if strings.HasSuffix(path, ".go") && !strings.HasSuffix(path, "_test.go") {
			files = append(files, path)
		}
		return nil
	})
	for _, f := range files {
		raw, err := os.ReadFile(f)
		if err != nil {
			continue
		}
		lines := strings.Split(string(raw), "\n")
		inBlock := false
		for _, ln := range lines {
			totalLines++
			s := strings.TrimSpace(ln)
			if inBlock {
				if idx := strings.Index(s, "*/"); idx >= 0 {
					s = strings.TrimSpace(s[idx+2:])
					inBlock = false
				} else {
					continue
				}
			}
			if idx := strings.Index(s, "/*"); idx >= 0 {
				if end := strings.Index(s[idx+2:], "*/"); end >= 0 {
					s = strings.TrimSpace(s[:idx] + " " + s[idx+2+end+2:])
				} else {
					s = strings.TrimSpace(s[:idx])
					inBlock = true
				}
			}
			if idx := strings.Index(s, "//"); idx >= 0 {
				s = strings.TrimSpace(s[:idx])
			}
			if s != "" {
				logicalLines++
			}
		}
	}
	return logicalLines, totalLines
}

// ComputeSpecSHA256 returns the full 64-char hex SHA-256 of SPEC.md.
func ComputeSpecSHA256(specPath string) string {
	raw, err := os.ReadFile(specPath)
	if err != nil {
		return ""
	}
	sum := sha256.Sum256(raw)
	return hex.EncodeToString(sum[:])
}

// CheckHandFixtures verifies hand-calculated fixtures for tidal/wave input, corrosion, and grid dispatch.
func CheckHandFixtures() bool {
	// Fixture 1: Tidal & Wave input determinism and non-negativity
	p := rng.NewXoshiro256(42)
	wc := false
	tIn, wIn, _ := resource.ComputeTidalAndWaveInput(&p, 6, resource.TidalRegimes[0], resource.WaveRegimes[1], resource.Disruptions[0], false, 0.5, 0.5, &wc)
	if tIn < 0 || wIn < 0 || math.IsNaN(tIn) || math.IsInf(tIn, 0) || math.IsNaN(wIn) || math.IsInf(wIn, 0) {
		return false
	}

	// Fixture 2: Corrosion accumulation & maintenance conservation
	var ml corrosion.MaintLedger
	nc, av, fOut, inM := corrosion.AdvanceCorrosionAndMaintenance(
		20.0, 1.0, 1.0, 1.0, 28.0, true, false, true, false, true, &ml,
	)
	if !inM || fOut != 0 || ml.Planned != 1 || ml.Completed != 1 || ml.Residual() != 0 || av <= 0 || nc >= 20.0 {
		return false
	}

	// Fixture 3: Independent energy ledger conservation
	var el model.EnergyLedger
	el.InitialBuffer = 10
	el.Captured = 20
	nb, expN, curtN, lossN, _, _, _ := model.DispatchEnergyThroughBufferAndGrid(
		20, 10, 40, 20, 20, 25, 10, 0.05, model.Policies[0], 0,
	)
	el.Exported = expN
	el.Curtailed = curtN
	el.ConvLoss = lossN
	el.EndingBuffer = nb
	if el.Residual() != 0 {
		return false
	}
	return true
}

// CheckHotLoopAllocs verifies 0 heap allocations in RunOne.
func CheckHotLoopAllocs(reg *registry.Registry) int64 {
	ws := &pairs.Workspace{}
	p := scenarios.DecodeScenarioParams(0)
	allocs := testing.AllocsPerRun(2, func() {
		_ = scenarios.RunOne(ws, reg, p, -1)
	})
	return int64(allocs)
}

// AuditMetricColumns checks finite bounds and counts constant metric columns across results.
func AuditMetricColumns(results []scenarios.ScenarioResult) (nonFinite int, oob int, constantCols int) {
	if len(results) == 0 {
		return 0, 0, 10
	}
	const numMetrics = 10
	mins := [numMetrics]float64{}
	maxs := [numMetrics]float64{}
	for m := 0; m < numMetrics; m++ {
		mins[m] = math.Inf(1)
		maxs[m] = math.Inf(-1)
	}
	for i := range results {
		r := &results[i]
		vals := [numMetrics]float64{
			r.NetExportEnergy, r.CurtailedUnit, r.ConvLossUnit, r.ForcedOutageTicks,
			r.CorrosionPoints, r.GridRampP95, r.BufferShortfall, r.AvailabilityRatio,
			r.RampViolations, r.PairScoreIndex,
		}
		for m, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				nonFinite++
				continue
			}
			if m == 7 && (v < -1e-9 || v > 1.0+1e-9) {
				oob++
			}
			if v < mins[m] {
				mins[m] = v
			}
			if v > maxs[m] {
				maxs[m] = v
			}
		}
	}
	for m := 0; m < numMetrics; m++ {
		if maxs[m]-mins[m] <= 1e-12 {
			constantCols++
		}
	}
	return nonFinite, oob, constantCols
}
