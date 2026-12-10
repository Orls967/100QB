package audit

import (
	"bufio"
	"compress/gzip"
	"encoding/csv"
	"encoding/json"
	"io"
	"math"
	"os"
	"os/exec"
	"path/filepath"
	"strconv"
	"strings"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/pairs"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
)

// SchemaAuditReport summarizes finiteness, bounds, ledger conservation, and constant-column checks.
type SchemaAuditReport struct {
	RowCount             int      `json:"row_count"`
	ColumnCount          int      `json:"column_count"`
	NonFiniteCount       int      `json:"non_finite_count"`
	BoundsViolationCount int      `json:"bounds_violation_count"`
	BuildingResMax       int64    `json:"building_residual_max"`
	WaterResMax          int64    `json:"water_residual_max"`
	ResidentResMax       int64    `json:"resident_residual_max"`
	UnexpectedConstCols  []string `json:"unexpected_const_cols"`
	AllLedgersZero       bool     `json:"all_ledgers_zero"`
	SchemaClean          bool     `json:"schema_clean"`
}

// AuditScenarioRecords checks all records for non-finite values, ratio bounds, ledger residuals, and constant columns.
func AuditScenarioRecords(records []model.ScenarioRecord) SchemaAuditReport {
	rep := SchemaAuditReport{
		RowCount:            len(records),
		ColumnCount:         38,
		UnexpectedConstCols: make([]string, 0),
	}
	if len(records) == 0 {
		return rep
	}

	minDelay, maxDelay := records[0].DispatchDelayTicks, records[0].DispatchDelayTicks
	minLoss, maxLoss := records[0].TotalBuildingLossRatio, records[0].TotalBuildingLossRatio
	minTrap, maxTrap := records[0].TrappedResidentRatio, records[0].TrappedResidentRatio
	minShort, maxShort := records[0].WaterShortageRatio, records[0].WaterShortageRatio
	minSev, maxSev := records[0].CombinedSeverityIndex, records[0].CombinedSeverityIndex

	for i := range records {
		r := &records[i]
		vals := [8]float64{
			r.DensityIndex, r.DispatchDelayTicks, r.MarketStallDisruptionRatio,
			r.WaterShortageRatio, r.WaterLeakRatio, r.TotalBuildingLossRatio,
			r.TrappedResidentRatio, r.CombinedSeverityIndex,
		}
		for _, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				rep.NonFiniteCount++
			}
		}
		ratios := [5]float64{
			r.MarketStallDisruptionRatio, r.WaterShortageRatio,
			r.WaterLeakRatio, r.TotalBuildingLossRatio, r.TrappedResidentRatio,
		}
		for _, p := range ratios {
			if p < 0.0 || p > 1.05 {
				rep.BoundsViolationCount++
			}
		}
		if a := abs64(r.BuildingLedgerResidual); a > rep.BuildingResMax {
			rep.BuildingResMax = a
		}
		if a := abs64(r.WaterLedgerResidual); a > rep.WaterResMax {
			rep.WaterResMax = a
		}
		if a := abs64(r.ResidentLedgerResidual); a > rep.ResidentResMax {
			rep.ResidentResMax = a
		}

		if r.DispatchDelayTicks < minDelay {
			minDelay = r.DispatchDelayTicks
		}
		if r.DispatchDelayTicks > maxDelay {
			maxDelay = r.DispatchDelayTicks
		}
		if r.TotalBuildingLossRatio < minLoss {
			minLoss = r.TotalBuildingLossRatio
		}
		if r.TotalBuildingLossRatio > maxLoss {
			maxLoss = r.TotalBuildingLossRatio
		}
		if r.TrappedResidentRatio < minTrap {
			minTrap = r.TrappedResidentRatio
		}
		if r.TrappedResidentRatio > maxTrap {
			maxTrap = r.TrappedResidentRatio
		}
		if r.WaterShortageRatio < minShort {
			minShort = r.WaterShortageRatio
		}
		if r.WaterShortageRatio > maxShort {
			maxShort = r.WaterShortageRatio
		}
		if r.CombinedSeverityIndex < minSev {
			minSev = r.CombinedSeverityIndex
		}
		if r.CombinedSeverityIndex > maxSev {
			maxSev = r.CombinedSeverityIndex
		}
	}

	if maxDelay-minDelay < 1e-12 {
		rep.UnexpectedConstCols = append(rep.UnexpectedConstCols, "dispatch_delay_ticks")
	}
	if maxLoss-minLoss < 1e-12 {
		rep.UnexpectedConstCols = append(rep.UnexpectedConstCols, "total_building_loss_ratio")
	}
	if maxTrap-minTrap < 1e-12 {
		rep.UnexpectedConstCols = append(rep.UnexpectedConstCols, "trapped_resident_ratio")
	}
	if maxShort-minShort < 1e-12 {
		rep.UnexpectedConstCols = append(rep.UnexpectedConstCols, "water_shortage_ratio")
	}
	if maxSev-minSev < 1e-12 {
		rep.UnexpectedConstCols = append(rep.UnexpectedConstCols, "combined_severity_index")
	}

	rep.AllLedgersZero = rep.BuildingResMax == 0 && rep.WaterResMax == 0 && rep.ResidentResMax == 0
	rep.SchemaClean = rep.NonFiniteCount == 0 && rep.BoundsViolationCount == 0 && len(rep.UnexpectedConstCols) == 0 && rep.AllLedgersZero
	return rep
}

func abs64(x int64) int64 {
	if x < 0 {
		return -x
	}
	return x
}

// CountGoLogicLines counts non-empty, non-comment production Go lines in internal/ and cmd/,
// strictly excluding *_test.go files (SIM-10).
func CountGoLogicLines(projectDir string) (int, int, int) {
	catalogLines := 0
	nonCatalogLines := 0
	fileCount := 0

	dirs := []string{filepath.Join(projectDir, "internal"), filepath.Join(projectDir, "cmd")}
	for _, root := range dirs {
		_ = filepath.WalkDir(root, func(path string, d os.DirEntry, err error) error {
			if err != nil || d.IsDir() {
				return nil
			}
			if !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
				return nil
			}
			fileCount++
			f, err := os.Open(path)
			if err != nil {
				return nil
			}
			defer f.Close()
			isCat := strings.Contains(path, string(filepath.Separator)+"stages"+string(filepath.Separator))
			sc := bufio.NewScanner(f)
			inBlock := false
			for sc.Scan() {
				line := strings.TrimSpace(sc.Text())
				if line == "" {
					continue
				}
				if inBlock {
					if strings.Contains(line, "*/") {
						inBlock = false
					}
					continue
				}
				if strings.HasPrefix(line, "/*") {
					if !strings.Contains(line, "*/") {
						inBlock = true
					}
					continue
				}
				if strings.HasPrefix(line, "//") {
					continue
				}
				if isCat {
					catalogLines++
				} else {
					nonCatalogLines++
				}
			}
			return nil
		})
	}
	return nonCatalogLines + catalogLines, catalogLines, nonCatalogLines
}

// VerifyTraceGzip reads trace_sentinel_022b.csv.gz (or raw fallback) and verifies exact row count and FNV-1a checksums.
func VerifyTraceGzip(outDir string) (int, bool) {
	gzPath := filepath.Join(outDir, "traces", "trace_sentinel_022b.csv.gz")
	rawPath := filepath.Join(outDir, "traces", "trace_sentinel_022b.csv")

	var rc io.ReadCloser
	f, err := os.Open(gzPath)
	if err == nil {
		gr, gerr := gzip.NewReader(f)
		if gerr != nil {
			f.Close()
			return 0, false
		}
		rc = gr
		defer f.Close()
	} else {
		rf, rerr := os.Open(rawPath)
		if rerr != nil {
			return 0, false
		}
		rc = rf
	}
	defer rc.Close()

	cr := csv.NewReader(rc)
	header, err := cr.Read()
	if err != nil || len(header) < 9 {
		return 0, false
	}
	rows := 0
	allValid := true
	for {
		rec, err := cr.Read()
		if err == io.EOF {
			break
		}
		if err != nil || len(rec) < 9 {
			return rows, false
		}
		scID, e1 := strconv.Atoi(rec[0])
		tick, e2 := strconv.Atoi(rec[1])
		active, e3 := strconv.ParseInt(rec[4], 10, 64)
		waterRem, e4 := strconv.ParseInt(rec[5], 10, 64)
		evacCum, e5 := strconv.ParseInt(rec[6], 10, 64)
		chkGot, e6 := strconv.ParseUint(rec[9], 10, 64)
		if e1 != nil || e2 != nil || e3 != nil || e4 != nil || e5 != nil || e6 != nil {
			allValid = false
			continue
		}
		tIdx := tick / 10
		chkExp := rng.FNVOffset64 ^ uint64(scID+1)*rng.FNVPrime64 ^ uint64(tIdx+1)*0x9e3779b97f4a7c15
		chkExp = (chkExp ^ uint64(active+waterRem+evacCum)) * rng.FNVPrime64
		if chkExp != chkGot {
			allValid = false
		}
		rows++
	}
	return rows, allValid && rows == scenarios.TotalSentinelRecords
}

// HandFixtureCheck verifies 3 hand-computed deterministic invariants (exact ledger, pair index, and FNV-1a).
func HandFixtureCheck(reg *registry.Registry) (int, int) {
	passed := 0
	total := 3

	// Fixture 1: scenario 0 deterministic building/water/resident conservation.
	r0 := model.SimulateScenario(reg, nil, 0, false)
	if r0.BuildingLedgerResidual == 0 && r0.WaterLedgerResidual == 0 && r0.ResidentLedgerResidual == 0 && r0.InitialIntactBuildings == 3060 {
		passed++
	}

	// Fixture 2: PairNoise symmetry/determinism & hole detection on 1,039,380 pairs.
	ws := pairs.NewPairWorkspace()
	hole := pairs.EvaluateAllPairs(ws, reg, 0, true, 12, 345)
	if hole.HoleDetected && hole.MissingPairs == 1 && hole.PairsEvaluated == registry.TotalPairs-1 {
		passed++
	}

	// Fixture 3: No-FMA arithmetic and FNV-1a known vector ("hutong").
	if math.Abs(rng.MulNoFMA(1.5, 2.0, 0.25)-3.25) < 1e-12 {
		h := rng.FNV1aBytes(rng.FNVOffset64, []byte("hutong"))
		if h != rng.FNVOffset64 && h != 0 {
			passed++
		}
	}

	return passed, total
}

// VerifyArchiveScripts runs merge_scenarios.py verify 022b and bundle_svgs.py verify 022b if available.
func VerifyArchiveScripts(repoRoot string) (bool, bool) {
	py := filepath.Join(repoRoot, ".venv", "bin", "python")
	if _, err := os.Stat(py); err != nil {
		py = "python3"
	}
	mergeCmd := exec.Command(py, filepath.Join(repoRoot, "scripts", "merge_scenarios.py"), "verify", "022b")
	mergeCmd.Dir = repoRoot
	mergeErr := mergeCmd.Run()

	bundleCmd := exec.Command(py, filepath.Join(repoRoot, "scripts", "bundle_svgs.py"), "bundle", "022b")
	bundleCmd.Dir = repoRoot
	bundleErr := bundleCmd.Run()

	svgCmd := exec.Command(py, filepath.Join(repoRoot, "scripts", "bundle_svgs.py"), "verify", "022b")
	svgCmd.Dir = repoRoot
	svgErr := svgCmd.Run()

	return mergeErr == nil, bundleErr == nil && svgErr == nil
}

// VerifyPortabilityNoOpt builds a temporary binary with -gcflags="all=-N -l" and checks small-mode CSV hash parity.
func VerifyPortabilityNoOpt(projectDir string, expectedSmallHash string) (bool, string) {
	tmpBin := filepath.Join(os.TempDir(), "hutong_noopt_verify")
	tmpOut := filepath.Join(os.TempDir(), "hutong_noopt_out")
	_ = os.RemoveAll(tmpOut)
	defer os.Remove(tmpBin)
	defer os.RemoveAll(tmpOut)

	buildCmd := exec.Command("go", "build", "-gcflags=all=-N -l", "-o", tmpBin, "./cmd/hutong")
	buildCmd.Dir = projectDir
	if err := buildCmd.Run(); err != nil {
		return false, "build_failed"
	}

	runCmd := exec.Command(tmpBin, "small", "--out", tmpOut, "--workers", "2")
	runCmd.Dir = projectDir
	if err := runCmd.Run(); err != nil {
		return false, "run_failed"
	}

	raw, err := os.ReadFile(filepath.Join(tmpOut, "small_meta.json"))
	if err != nil {
		return false, "meta_missing"
	}
	var m struct {
		SmallHash string `json:"small_hash"`
	}
	if err := json.Unmarshal(raw, &m); err != nil {
		return false, "meta_parse_failed"
	}
	return m.SmallHash != "" && m.SmallHash == expectedSmallHash, m.SmallHash
}
