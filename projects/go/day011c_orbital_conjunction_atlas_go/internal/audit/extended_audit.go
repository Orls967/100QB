package audit

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rolematrix"
)

// StructuralAuditReport verifies cross-matrix invariants across roles,
// ecosystems, and family escalation rules.
type StructuralAuditReport struct {
	FamilyRulesCount     int
	RoleEcoCellsCount    int
	TransferCellsCount   int
	AllMatricesValid     bool
	CrossEcoSymmetryMax  int64
	FirstViolationReason string
}

// RunStructuralAudit checks 17x17 family rules, 17x12 role-ecosystem
// authority weights, and 12x12 transfer coupling bounds.
func RunStructuralAudit() StructuralAuditReport {
	rep := StructuralAuditReport{
		FamilyRulesCount:   config.NumRoleFamilies * config.NumRoleFamilies,
		RoleEcoCellsCount:  config.NumRoleFamilies * config.NumEcosystems,
		TransferCellsCount: config.NumEcosystems * config.NumEcosystems,
		AllMatricesValid:   true,
	}
	if err := rolematrix.ValidateMatrix(); err != nil {
		rep.AllMatricesValid = false
		rep.FirstViolationReason = err.Error()
		return rep
	}
	for i := 0; i < config.NumRoleFamilies; i++ {
		for j := 0; j < config.NumRoleFamilies; j++ {
			rule := interaction.FamilyRulesTable[i][j]
			if rule.WeightBoostFp <= 0 || rule.WeightBoostFp > 2*config.FpScale {
				rep.AllMatricesValid = false
				rep.FirstViolationReason = fmt.Sprintf("invalid family rule weight (%d,%d): %d", i, j, rule.WeightBoostFp)
				return rep
			}
		}
	}
	for a := 0; a < config.NumEcosystems; a++ {
		for b := 0; b < config.NumEcosystems; b++ {
			ab := ecosystems.GetTransferCouplingFp(a, b)
			ba := ecosystems.GetTransferCouplingFp(b, a)
			diff := ab - ba
			if diff < 0 {
				diff = -diff
			}
			if diff > rep.CrossEcoSymmetryMax {
				rep.CrossEcoSymmetryMax = diff
			}
			if ab <= 0 || ab > config.FpScale {
				rep.AllMatricesValid = false
				rep.FirstViolationReason = fmt.Sprintf("invalid transfer coupling (%d,%d): %d", a, b, ab)
				return rep
			}
		}
	}
	return rep
}

// FormatStructuralAuditCSV renders the structural audit summary as CSV.
func FormatStructuralAuditCSV(rep StructuralAuditReport) string {
	var sb strings.Builder
	sb.WriteString("family_rules_count,role_eco_cells,transfer_cells,all_matrices_valid,cross_eco_symmetry_max,first_violation\n")
	v := rep.FirstViolationReason
	if v == "" {
		v = "none"
	}
	sb.WriteString(fmt.Sprintf("%d,%d,%d,%t,%d,%q\n",
		rep.FamilyRulesCount, rep.RoleEcoCellsCount, rep.TransferCellsCount,
		rep.AllMatricesValid, rep.CrossEcoSymmetryMax, v))
	return sb.String()
}
