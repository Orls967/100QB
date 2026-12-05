package audit

import (
	"math"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

// FederationEnergySummary aggregates independent energy and maintenance ledgers across scenarios.
type FederationEnergySummary struct {
	TotalCaptured     int64
	TotalInitialBuf   int64
	TotalExported     int64
	TotalCurtailed    int64
	TotalConvLoss     int64
	TotalEndingBuf    int64
	EnergyResidual    int64
	TotalPlannedMaint int64
	TotalCompMaint    int64
	TotalDefMaint     int64
	TotalAbortMaint   int64
	MaintResidual     int64
	MeanAvailability  float64
	MeanRampP95       float64
	Balanced          bool
}

// SummarizeFederationEnergy computes aggregate energy and maintenance conservation across scenarios.
func SummarizeFederationEnergy(results []scenarios.ScenarioResult) FederationEnergySummary {
	var s FederationEnergySummary
	if len(results) == 0 {
		s.Balanced = true
		return s
	}
	var avSum, rampSum float64
	for i := range results {
		r := &results[i]
		s.TotalCaptured += r.CapturedEnergy
		s.TotalInitialBuf += r.InitialBuffer
		s.TotalExported += r.ExportedEnergy
		s.TotalCurtailed += r.CurtailedEnergy
		s.TotalConvLoss += r.ConvLossEnergy
		s.TotalEndingBuf += r.EndingBuffer
		s.TotalPlannedMaint += r.PlannedMaint
		s.TotalCompMaint += r.CompletedMaint
		s.TotalDefMaint += r.DeferredMaint
		s.TotalAbortMaint += r.AbortedMaint
		avSum += r.AvailabilityRatio
		rampSum += r.GridRampP95
	}
	s.EnergyResidual = (s.TotalCaptured + s.TotalInitialBuf) - (s.TotalExported + s.TotalCurtailed + s.TotalConvLoss + s.TotalEndingBuf)
	s.MaintResidual = s.TotalPlannedMaint - (s.TotalCompMaint + s.TotalDefMaint + s.TotalAbortMaint)
	n := float64(len(results))
	s.MeanAvailability = avSum / n
	s.MeanRampP95 = rampSum / n
	s.Balanced = s.EnergyResidual == 0 && s.MaintResidual == 0 && !math.IsNaN(s.MeanAvailability) && !math.IsNaN(s.MeanRampP95)
	return s
}

// VerifyAllScenarioInvariants checks every scenario for zero ledger residuals, zero missing/self pairs, and valid bounds.
func VerifyAllScenarioInvariants(results []scenarios.ScenarioResult) (bool, int) {
	bad := 0
	for i := range results {
		r := &results[i]
		if r.EnergyResidual != 0 || r.MaintResidual != 0 {
			bad++
		}
		if r.MissingPairs != 0 || r.SelfPairs != 0 {
			bad++
		}
		if r.AvailabilityRatio < 0 || r.AvailabilityRatio > 1.0+1e-9 {
			bad++
		}
		if math.IsNaN(r.NetExportEnergy) || math.IsInf(r.NetExportEnergy, 0) {
			bad++
		}
	}
	return bad == 0, bad
}
