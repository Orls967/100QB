package audit

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strings"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
)

// RegistryAudit summarizes structural checks on roles, ecosystems, and entities.
type RegistryAudit struct {
	Entities        int
	Roles           int
	Ecosystems      int
	EntitiesPerEco  int
	UnusedRoles     int
	MinRoleUsage    int
	InvalidEntities int
	OK              bool
}

// CheckRegistry verifies exact 11e15 registry dimensions and coverage constraints.
func CheckRegistry(reg *registry.Registry) RegistryAudit {
	a := RegistryAudit{
		Entities:       registry.NumEntities,
		Roles:          registry.NumRoles,
		Ecosystems:     registry.NumEcosystems,
		EntitiesPerEco: registry.EntitiesPerEco,
		MinRoleUsage:   registry.NumEntities,
	}
	for r := 0; r < registry.NumRoles; r++ {
		c := reg.RoleCounts[r]
		if c == 0 {
			a.UnusedRoles++
		}
		if c < a.MinRoleUsage {
			a.MinRoleUsage = c
		}
	}
	for e := 0; e < registry.NumEcosystems; e++ {
		if reg.EcoCounts[e] != registry.EntitiesPerEco {
			a.InvalidEntities++
		}
	}
	for i := 0; i < registry.NumEntities; i++ {
		ent := reg.Entities[i]
		if ent.RoleID < 0 || ent.RoleID >= registry.NumRoles || ent.EcosystemID < 0 || ent.EcosystemID >= registry.NumEcosystems {
			a.InvalidEntities++
		}
	}
	a.OK = a.UnusedRoles == 0 && a.MinRoleUsage >= 3 && a.InvalidEntities == 0
	return a
}

// CheckLedgers counts scenarios where any of the 3 independent ledgers has non-zero residual.
func CheckLedgers(results []model.ScenarioResult) int {
	fail := 0
	for i := range results {
		r := &results[i]
		if r.ApprenticeLedgerResidual != 0 || r.SkillLedgerResidual != 0 || r.MentorLedgerResidual != 0 {
			fail++
		}
	}
	return fail
}

// CheckAllPairs counts scenarios failing observed==1039380, missing==0, or self==0.
func CheckAllPairs(results []model.ScenarioResult) (pairFail int, selfSum int) {
	for i := range results {
		r := &results[i]
		if r.ObservedPairs != registry.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			pairFail++
		}
		selfSum += r.SelfPairs
	}
	return pairFail, selfSum
}

// CheckFiniteAndBounds verifies all metric columns are finite and within locked model bounds.
func CheckFiniteAndBounds(results []model.ScenarioResult) (nonFinite int, oob int) {
	for i := range results {
		r := &results[i]
		vals := [7]float64{
			r.MentorLoadPeakUnit,
			r.PlacementWaitTick,
			r.UnderqualifiedWaitTick,
			r.FarmWaitTick,
			r.ReferralWaitTick,
			r.TrainingAccessGapRatio,
			r.PairInteractionScore,
		}
		for _, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				nonFinite++
			}
		}
		if r.PlacedApprenticeUnit < 0 || r.DroppedApprenticeUnit < 0 ||
			r.CertifiedSkillUnit < 0 || r.TurnoverLostSkillUnit < 0 ||
			r.MentorLoadPeakUnit < 0 || r.TrainingAccessGapRatio < 0 || r.TrainingAccessGapRatio > 1.0001 ||
			r.MedianRecoveryTick < 0 {
			oob++
		}
	}
	return nonFinite, oob
}

// CheckConstantColumns verifies none of the 14 metric columns are constant across scenarios.
// Metadata and audit-proof columns (observed_pairs, missing_pairs, self_pairs, residuals) are excluded.
func CheckConstantColumns(results []model.ScenarioResult) int {
	if len(results) < 2 {
		return 0
	}
	f0 := &results[0]
	var varied [14]bool
	for i := 1; i < len(results); i++ {
		r := &results[i]
		if r.PlacedApprenticeUnit != f0.PlacedApprenticeUnit {
			varied[0] = true
		}
		if r.DroppedApprenticeUnit != f0.DroppedApprenticeUnit {
			varied[1] = true
		}
		if r.CertifiedSkillUnit != f0.CertifiedSkillUnit {
			varied[2] = true
		}
		if r.TurnoverLostSkillUnit != f0.TurnoverLostSkillUnit {
			varied[3] = true
		}
		if r.MentorLoadPeakUnit != f0.MentorLoadPeakUnit {
			varied[4] = true
		}
		if r.PlacementWaitTick != f0.PlacementWaitTick {
			varied[5] = true
		}
		if r.UnderqualifiedWaitTick != f0.UnderqualifiedWaitTick {
			varied[6] = true
		}
		if r.FarmWaitTick != f0.FarmWaitTick {
			varied[7] = true
		}
		if r.ReferralWaitTick != f0.ReferralWaitTick {
			varied[8] = true
		}
		if r.NoShowIdleMentorHourUnit != f0.NoShowIdleMentorHourUnit {
			varied[9] = true
		}
		if r.OffseasonIdleMentorHour != f0.OffseasonIdleMentorHour {
			varied[10] = true
		}
		if r.TrainingAccessGapRatio != f0.TrainingAccessGapRatio {
			varied[11] = true
		}
		if r.MedianRecoveryTick != f0.MedianRecoveryTick {
			varied[12] = true
		}
		if r.PairInteractionScore != f0.PairInteractionScore {
			varied[13] = true
		}
	}
	constCols := 0
	for _, v := range varied {
		if !v {
			constCols++
		}
	}
	return constCols
}

// VerifyReferenceTrace checks trace ordering and non-empty event labels.
func VerifyReferenceTrace(records []model.TraceRecord) error {
	if len(records) == 0 {
		return fmt.Errorf("empty trace records")
	}
	prevSc := -1
	prevTick := -1
	for i, rec := range records {
		if rec.ScenarioID != prevSc {
			prevSc = rec.ScenarioID
			prevTick = -1
		}
		if rec.Tick < prevTick || rec.Tick < 0 || rec.Tick >= registry.NumTimeSteps {
			return fmt.Errorf("invalid tick at %d (sc=%d): %d", i, rec.ScenarioID, rec.Tick)
		}
		if rec.Event == "" {
			return fmt.Errorf("empty event at %d", i)
		}
		prevTick = rec.Tick
	}
	return nil
}

// LineCounts holds separated Go code line counts (catalog vs non-catalog).
type LineCounts struct {
	TotalLines           int
	LogicLinesTotal      int
	LogicLinesCatalog    int
	LogicLinesNonCatalog int
}

// CountGoLines counts Go lines in cmd/ and internal/, separating static catalog literals from logic lines.
func CountGoLines(projectRoot string) (LineCounts, error) {
	var lc LineCounts
	for _, dir := range []string{"cmd", "internal"} {
		root := filepath.Join(projectRoot, dir)
		err := filepath.WalkDir(root, func(path string, d os.DirEntry, err error) error {
			if err != nil {
				return err
			}
			if d.IsDir() || !strings.HasSuffix(d.Name(), ".go") || strings.HasSuffix(d.Name(), "_test.go") {
				return nil
			}
			raw, readErr := os.ReadFile(path)
			if readErr != nil {
				return readErr
			}
			lines := strings.Split(string(raw), "\n")
			inBlock := false
			inCatalogSlice := false
			for _, ln := range lines {
				lc.TotalLines++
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
				if s == "" {
					continue
				}
				lc.LogicLinesTotal++
				if strings.HasPrefix(s, "var ") && (strings.Contains(s, "Names = [") || strings.Contains(s, "ecoClusters = [") || strings.Contains(s, "ecoCategories = [") || strings.Contains(s, "familyNames = [") || strings.Contains(s, "roleVerbs = [")) {
					inCatalogSlice = true
					lc.LogicLinesCatalog++
					continue
				}
				if inCatalogSlice {
					lc.LogicLinesCatalog++
					if s == "}" {
						inCatalogSlice = false
					}
					continue
				}
				lc.LogicLinesNonCatalog++
			}
			return nil
		})
		if err != nil {
			return lc, err
		}
	}
	return lc, nil
}
