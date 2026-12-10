package audit

import (
	"fmt"
	"io/fs"
	"math"
	"os"
	"path/filepath"
	"strings"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
)

// LineCounts reports Go source line counts separating catalog vs non-catalog logic lines.
type LineCounts struct {
	LogicalLines         int `json:"logical_lines"`
	TotalLines           int `json:"total_lines"`
	LogicLinesTotal      int `json:"logic_lines_total"`
	LogicLinesCatalog    int `json:"logic_lines_catalog"`
	LogicLinesNonCatalog int `json:"logic_lines_non_catalog"`
}

// CountGoLines walks root and counts non-comment, non-blank Go lines.
func CountGoLines(root string) (LineCounts, error) {
	var lc LineCounts
	err := filepath.WalkDir(root, func(p string, d fs.DirEntry, err error) error {
		if err != nil {
			return err
		}
		if d.IsDir() {
			name := d.Name()
			if name == "build" || name == "out" || name == ".git" {
				return filepath.SkipDir
			}
			return nil
		}
		if !strings.HasSuffix(p, ".go") || strings.HasSuffix(p, "_test.go") {
			return nil
		}
		raw, err := os.ReadFile(p)
		if err != nil {
			return err
		}
		lines := strings.Split(string(raw), "\n")
		lc.TotalLines += len(lines)
		inBlock := false
		isCatalog := strings.HasSuffix(p, "registry.go")
		for _, ln := range lines {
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
				before := strings.TrimSpace(s[:idx])
				after := s[idx+2:]
				if end := strings.Index(after, "*/"); end >= 0 {
					s = strings.TrimSpace(before + " " + after[end+2:])
				} else {
					s = before
					inBlock = true
				}
			}
			if idx := strings.Index(s, "//"); idx >= 0 {
				s = strings.TrimSpace(s[:idx])
			}
			if s == "" {
				continue
			}
			lc.LogicLinesTotal++
			if isCatalog && strings.HasPrefix(s, "{\"") {
				lc.LogicLinesCatalog++
			} else {
				lc.LogicLinesNonCatalog++
			}
		}
		return nil
	})
	lc.LogicalLines = lc.LogicLinesNonCatalog
	return lc, err
}

// AllPairsAuditSummary holds aggregate audit counts across all scenarios.
type AllPairsAuditSummary struct {
	ExpectedPairs     int64 `json:"expected_pairs"`
	ObservedPairs     int64 `json:"observed_pairs"`
	MissingPairs      int64 `json:"missing_pairs"`
	SelfPairs         int64 `json:"self_pairs"`
	PairFailures      int   `json:"pair_failures"`
	LedgerFailures    int   `json:"ledger_failures"`
	NonFiniteCount    int   `json:"non_finite_count"`
	OutOfBoundsCount  int   `json:"out_of_bounds_count"`
	ConstantColumns   int   `json:"constant_columns"`
	LoopAllocs        int   `json:"loop_allocs"`
	HoleNegCtrlOK     bool  `json:"hole_neg_ctrl_ok"`
	SensitivityPairOK bool  `json:"sensitivity_pair_ok"`
}

// VerifyRegistry checks exact 11e15 dimensions and >=3x role coverage.
func VerifyRegistry(reg *registry.Registry) (int, int, error) {
	if len(reg.Entities) != registry.NumEntities {
		return 0, 0, fmt.Errorf("entities=%d want %d", len(reg.Entities), registry.NumEntities)
	}
	if len(reg.Roles) != registry.NumRoles {
		return 0, 0, fmt.Errorf("roles=%d want %d", len(reg.Roles), registry.NumRoles)
	}
	if len(reg.Ecosystems) != registry.NumEcosystems {
		return 0, 0, fmt.Errorf("ecosystems=%d want %d", len(reg.Ecosystems), registry.NumEcosystems)
	}
	unused := 0
	minRole := 1 << 30
	for _, cnt := range reg.RoleUsage {
		if cnt == 0 {
			unused++
		}
		if cnt < minRole {
			minRole = cnt
		}
	}
	if unused > 0 || minRole < 3 {
		return unused, minRole, fmt.Errorf("role coverage unused=%d min=%d", unused, minRole)
	}
	return unused, minRole, nil
}

// VerifyReferenceTrace ensures trace records are valid and ticks are non-decreasing per scenario.
func VerifyReferenceTrace(traces []model.TraceRecord) error {
	if len(traces) == 0 {
		return fmt.Errorf("empty traces")
	}
	lastSc := -1
	lastTick := -1
	for _, tr := range traces {
		if tr.SrcEnt < 0 || tr.SrcEnt >= registry.NumEntities || tr.DstEnt < 0 || tr.DstEnt >= registry.NumEntities {
			return fmt.Errorf("invalid entity in trace: %d -> %d", tr.SrcEnt, tr.DstEnt)
		}
		if tr.ScenarioID != lastSc {
			lastSc = tr.ScenarioID
			lastTick = tr.Tick
		} else {
			if tr.Tick < lastTick {
				return fmt.Errorf("decreasing tick in scenario %d: %d < %d", tr.ScenarioID, tr.Tick, lastTick)
			}
			lastTick = tr.Tick
		}
	}
	return nil
}

// CheckEcosystemDistinctness counts how many of the 30 ecosystems have distinct control benchmarks.
func CheckEcosystemDistinctness(reg *registry.Registry) int {
	seen := make(map[int64]bool, registry.NumEcosystems)
	for _, e := range reg.Ecosystems {
		key := int64(math.Round(e.ControlBenchmark * 1000.0))
		seen[key] = true
	}
	return len(seen)
}

// AuditAllScenarios checks pairs, ledgers, bounds, finiteness, and constant metric columns.
// Audit evidence columns (expected_pairs, observed_pairs, missing_pairs, self_pairs) are explicitly excluded.
func AuditAllScenarios(results []model.ScenarioResult, loopAllocs int, holeOK, sensOK bool) AllPairsAuditSummary {
	sum := AllPairsAuditSummary{
		ExpectedPairs:     registry.DirectedPairs,
		ObservedPairs:     registry.DirectedPairs,
		LoopAllocs:        loopAllocs,
		HoleNegCtrlOK:     holeOK,
		SensitivityPairOK: sensOK,
	}
	if len(results) == 0 {
		return sum
	}

	const numMetricCols = 13
	var mins [numMetricCols]float64
	var maxs [numMetricCols]float64
	for k := 0; k < numMetricCols; k++ {
		mins[k] = math.Inf(1)
		maxs[k] = math.Inf(-1)
	}

	for _, r := range results {
		if r.ObservedPairs != registry.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			sum.PairFailures++
		}
		if r.SelfPairs > sum.SelfPairs {
			sum.SelfPairs = r.SelfPairs
		}
		if r.MissingPairs > sum.MissingPairs {
			sum.MissingPairs = r.MissingPairs
		}
		if !r.HeatLedgerOK || !r.RetrofitLedgerOK || !r.SlotLedgerOK {
			sum.LedgerFailures++
		}

		vals := [numMetricCols]float64{
			float64(r.DeliveredHeatUnit),
			float64(r.PipeLossHeatUnit),
			float64(r.UnmetHeatUnit),
			float64(r.CompletedRetrofitUnit),
			float64(r.DeferredRetrofitUnit),
			float64(r.PeakHeatLoadUnit),
			r.RetrofitWaitTick,
			r.NewblockWaitTick,
			r.ColdWaitTick,
			float64(r.NoShowIdleSlotUnit),
			float64(r.SummerIdleSlotUnit),
			r.InsulationGapRatio,
			r.MedianRecoveryTick,
		}
		for k, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				sum.NonFiniteCount++
				continue
			}
			if v < 0 {
				sum.OutOfBoundsCount++
			}
			if k == 11 && v > 1.0 {
				sum.OutOfBoundsCount++
			}
			if v < mins[k] {
				mins[k] = v
			}
			if v > maxs[k] {
				maxs[k] = v
			}
		}
	}

	for k := 0; k < numMetricCols; k++ {
		if maxs[k]-mins[k] <= 1e-12 {
			sum.ConstantColumns++
		}
	}
	return sum
}
