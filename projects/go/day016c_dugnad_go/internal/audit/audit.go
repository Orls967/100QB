package audit

import (
	"crypto/sha256"
	"encoding/hex"
	"math"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/fatigue"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
)

// CountGoLines computes logical_lines (excluding blank lines and comments) and total_lines across project Go files.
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

// CheckHandFixtures verifies hand-calculated fixtures for shift schedule, fatigue/recovery, and simultaneous dispatch.
func CheckHandFixtures() bool {
	// Fixture 1: Fatigue accumulation vs recovery
	reg := fatigue.Regimes[4] // LoadRate=0.030, RecRate=0.032, RestStep=0.009
	f1 := fatigue.UpdateFatigueAndRecovery(0.20, true, true, reg, 1.0, 0.5, 1.0)
	// Expected: 0.20 + 0.030*(1 + 0.14) = 0.2342
	if math.Abs(f1-0.2342) > 1e-9 {
		return false
	}
	f2 := fatigue.UpdateFatigueAndRecovery(0.50, false, false, reg, 1.0, 0.0, 1.0)
	// Expected: 0.50*(1 - 0.032*1.15) - 0.009*1.15 = 0.50*0.9632 - 0.01035 = 0.47125
	if math.Abs(f2-0.47125) > 1e-9 {
		return false
	}
	// Fixture 2: Effective availability
	avail, capVal := fatigue.ComputeEffectiveAvailability(0.40, 0.82, true, 4, 1.0)
	if !avail || capVal != 3 { // 4 * (1 - 0.20) = 3.2 -> 3
		return false
	}
	availOff, capOff := fatigue.ComputeEffectiveAvailability(0.20, 0.82, false, 4, 1.0)
	if availOff || capOff != 0 {
		return false
	}
	// Fixture 3: Simultaneous dispatch tier waterfall
	pol := dispatch.Policies[0]
	dis := dispatch.Disruptions[0]
	sLoc, sCoord, sInter, rej, can, _ := dispatch.ResolveSimultaneousDispatch(10, 4, 3, 2, pol, 0, dis, false, 3.0)
	if sLoc != 4 || sCoord != 3 || sInter != 2 || rej != 0 || can != 0 {
		return false
	}
	return true
}

// CheckHotLoopAllocs verifies 0 heap allocations in EvaluateAllPairs and RunOne hot paths.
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
		return 0, 0, 12
	}
	const numMetrics = 12
	mins := [numMetrics]float64{}
	maxs := [numMetrics]float64{}
	for m := 0; m < numMetrics; m++ {
		mins[m] = math.Inf(1)
		maxs[m] = math.Inf(-1)
	}
	for i := range results {
		r := &results[i]
		vals := [numMetrics]float64{
			r.CompletionRatio, r.QueuedRatio, r.RejectedRatio, r.CancelledRatio,
			r.FatigueUnavailRat, r.AssignedMinRatio, r.RestMinRatio, r.ActivationMedTick,
			r.InterClusterShare, r.MultiTeamRatio, r.MeanFatigue, r.PairScoreIndex,
		}
		for m, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				nonFinite++
				continue
			}
			if m <= 6 || m == 8 || m == 9 || m == 10 {
				if v < -1e-9 || v > 1.0+1e-9 {
					oob++
				}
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
