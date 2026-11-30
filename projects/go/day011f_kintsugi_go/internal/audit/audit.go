package audit

import (
	"math"
	"strings"

	"day011f_kintsugi_go/internal/pairs"
	"day011f_kintsugi_go/internal/registry"
)

type ScenarioAuditSummary struct {
	CheckedScenarios int
	NonFinite        int
	OutOfBounds      int
	Unbalanced       int
	PairMismatch     int
	ConstantColumns  int
	ConstantColNames string
	VacuousFlags     []string
	AllOK            bool
}

func AuditAllScenarios(
	results []pairs.ScenarioResult,
	ecoPreserve *[registry.NumEcosystems]float64,
	polPreserve *[registry.NumPolicy]float64,
) ScenarioAuditSummary {
	var s ScenarioAuditSummary
	n := len(results)
	s.CheckedScenarios = n
	if n == 0 {
		s.VacuousFlags = append(s.VacuousFlags, "VACUOUS_EMPTY_RESULTS")
		return s
	}

	r0 := &results[0]
	minIn, maxIn := r0.ObjectsIn, r0.ObjectsIn
	minSalv, maxSalv := r0.Salvaged, r0.Salvaged
	minMig, maxMig := r0.Migrated, r0.Migrated
	minRej, maxRej := r0.Rejected, r0.Rejected
	minLost, maxLost := r0.RuleLost, r0.RuleLost
	minSt, maxSt := r0.Stored, r0.Stored
	minPR, maxPR := r0.PreserveRatio, r0.PreserveRatio
	minRR, maxRR := r0.RejectRatio, r0.RejectRatio
	minQL, maxQL := r0.QualityLossRatio, r0.QualityLossRatio
	minTC, maxTC := r0.TotalCostK, r0.TotalCostK
	minCU, maxCU := r0.CapUtilRatio, r0.CapUtilRatio
	minRI, maxRI := r0.SynthRiskImpact, r0.SynthRiskImpact
	minAS, maxAS := r0.AvgSalvageSteps, r0.AvgSalvageSteps
	minEG, maxEG := r0.EquityGini, r0.EquityGini
	minAP, maxAP := r0.AcceptedPairs, r0.AcceptedPairs
	minRP, maxRP := r0.RejectedPairs, r0.RejectedPairs
	minSP, maxSP := r0.StoredPairs, r0.StoredPairs

	for i := 0; i < n; i++ {
		r := &results[i]
		if math.IsNaN(r.PreserveRatio) || math.IsInf(r.PreserveRatio, 0) ||
			math.IsNaN(r.RejectRatio) || math.IsInf(r.RejectRatio, 0) ||
			math.IsNaN(r.TotalCostK) || math.IsInf(r.TotalCostK, 0) ||
			math.IsNaN(r.CapUtilRatio) || math.IsInf(r.CapUtilRatio, 0) ||
			math.IsNaN(r.EquityGini) || math.IsInf(r.EquityGini, 0) {
			s.NonFinite++
		}
		if r.PreserveRatio < 0.0 || r.PreserveRatio > 1.0 || r.RejectRatio < 0.0 || r.RejectRatio > 1.0 ||
			r.CapUtilRatio < 0.0 || r.CapUtilRatio > 1.0 {
			s.OutOfBounds++
		}
		if r.BalanceResidual != 0 {
			s.Unbalanced++
		}
		if r.ExpectedPairs != int32(registry.ExpectedDirectedPairs) ||
			r.ObservedPairs != int32(registry.ExpectedDirectedPairs) ||
			r.MissingPairs != 0 || r.SelfPairs != 0 {
			s.PairMismatch++
		}

		if r.ObjectsIn < minIn {
			minIn = r.ObjectsIn
		}
		if r.ObjectsIn > maxIn {
			maxIn = r.ObjectsIn
		}
		if r.Salvaged < minSalv {
			minSalv = r.Salvaged
		}
		if r.Salvaged > maxSalv {
			maxSalv = r.Salvaged
		}
		if r.Migrated < minMig {
			minMig = r.Migrated
		}
		if r.Migrated > maxMig {
			maxMig = r.Migrated
		}
		if r.Rejected < minRej {
			minRej = r.Rejected
		}
		if r.Rejected > maxRej {
			maxRej = r.Rejected
		}
		if r.RuleLost < minLost {
			minLost = r.RuleLost
		}
		if r.RuleLost > maxLost {
			maxLost = r.RuleLost
		}
		if r.Stored < minSt {
			minSt = r.Stored
		}
		if r.Stored > maxSt {
			maxSt = r.Stored
		}
		if r.PreserveRatio < minPR {
			minPR = r.PreserveRatio
		}
		if r.PreserveRatio > maxPR {
			maxPR = r.PreserveRatio
		}
		if r.RejectRatio < minRR {
			minRR = r.RejectRatio
		}
		if r.RejectRatio > maxRR {
			maxRR = r.RejectRatio
		}
		if r.QualityLossRatio < minQL {
			minQL = r.QualityLossRatio
		}
		if r.QualityLossRatio > maxQL {
			maxQL = r.QualityLossRatio
		}
		if r.TotalCostK < minTC {
			minTC = r.TotalCostK
		}
		if r.TotalCostK > maxTC {
			maxTC = r.TotalCostK
		}
		if r.CapUtilRatio < minCU {
			minCU = r.CapUtilRatio
		}
		if r.CapUtilRatio > maxCU {
			maxCU = r.CapUtilRatio
		}
		if r.SynthRiskImpact < minRI {
			minRI = r.SynthRiskImpact
		}
		if r.SynthRiskImpact > maxRI {
			maxRI = r.SynthRiskImpact
		}
		if r.AvgSalvageSteps < minAS {
			minAS = r.AvgSalvageSteps
		}
		if r.AvgSalvageSteps > maxAS {
			maxAS = r.AvgSalvageSteps
		}
		if r.EquityGini < minEG {
			minEG = r.EquityGini
		}
		if r.EquityGini > maxEG {
			maxEG = r.EquityGini
		}
		if r.AcceptedPairs < minAP {
			minAP = r.AcceptedPairs
		}
		if r.AcceptedPairs > maxAP {
			maxAP = r.AcceptedPairs
		}
		if r.RejectedPairs < minRP {
			minRP = r.RejectedPairs
		}
		if r.RejectedPairs > maxRP {
			maxRP = r.RejectedPairs
		}
		if r.StoredPairs < minSP {
			minSP = r.StoredPairs
		}
		if r.StoredPairs > maxSP {
			maxSP = r.StoredPairs
		}
	}

	var constCols []string
	if minIn == maxIn {
		constCols = append(constCols, "objects_in")
	}
	if minSalv == maxSalv {
		constCols = append(constCols, "salvaged")
	}
	if minMig == maxMig {
		constCols = append(constCols, "migrated")
	}
	if minRej == maxRej {
		constCols = append(constCols, "rejected")
	}
	if minLost == maxLost {
		constCols = append(constCols, "rule_lost")
	}
	if minSt == maxSt {
		constCols = append(constCols, "stored")
	}
	if math.Abs(maxPR-minPR) < 1e-12 {
		constCols = append(constCols, "preserve_ratio")
	}
	if math.Abs(maxRR-minRR) < 1e-12 {
		constCols = append(constCols, "reject_ratio")
	}
	if math.Abs(maxQL-minQL) < 1e-12 {
		constCols = append(constCols, "quality_loss_ratio")
	}
	if math.Abs(maxTC-minTC) < 1e-12 {
		constCols = append(constCols, "total_cost_k")
	}
	if math.Abs(maxCU-minCU) < 1e-12 {
		constCols = append(constCols, "cap_util_ratio")
	}
	if math.Abs(maxRI-minRI) < 1e-12 {
		constCols = append(constCols, "synth_risk_impact")
	}
	if math.Abs(maxAS-minAS) < 1e-12 {
		constCols = append(constCols, "avg_salvage_steps")
	}
	if math.Abs(maxEG-minEG) < 1e-12 {
		constCols = append(constCols, "equity_gini")
	}
	if minAP == maxAP {
		constCols = append(constCols, "accepted_pairs")
	}
	if minRP == maxRP {
		constCols = append(constCols, "rejected_pairs")
	}
	if minSP == maxSP {
		constCols = append(constCols, "stored_pairs")
	}

	s.ConstantColumns = len(constCols)
	s.ConstantColNames = strings.Join(constCols, ",")

	if n > 1 && math.Abs(maxPR-minPR) < 1e-12 {
		s.VacuousFlags = append(s.VacuousFlags, "VACUOUS_CONSTANT_PRESERVE")
	}
	distinctEco := 0
	for e := 0; e < registry.NumEcosystems; e++ {
		seen := false
		for k := 0; k < e; k++ {
			if math.Abs(ecoPreserve[e]-ecoPreserve[k]) < 1e-4 {
				seen = true
				break
			}
		}
		if !seen {
			distinctEco++
		}
	}
	if distinctEco < 8 {
		s.VacuousFlags = append(s.VacuousFlags, "VACUOUS_ECOSYSTEM_COLLAPSE")
	}
	distinctPol := 0
	for p := 0; p < registry.NumPolicy; p++ {
		seen := false
		for k := 0; k < p; k++ {
			if math.Abs(polPreserve[p]-polPreserve[k]) < 1e-4 {
				seen = true
				break
			}
		}
		if !seen {
			distinctPol++
		}
	}
	if distinctPol < 3 {
		s.VacuousFlags = append(s.VacuousFlags, "VACUOUS_POLICY_INDIFFERENCE")
	}

	s.AllOK = s.NonFinite == 0 && s.OutOfBounds == 0 && s.Unbalanced == 0 && s.PairMismatch == 0
	return s
}
