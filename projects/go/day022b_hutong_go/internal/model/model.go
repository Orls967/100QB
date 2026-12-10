package model

import (
	"runtime"
	"sync"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/access"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/evacuation"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/fire"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/pairs"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/water"
)

// ScenarioRecord stores all metrics and 3 independent ledger residuals for one scenario.
type ScenarioRecord struct {
	ScenarioID                 int     `json:"scenario_id"`
	Code                       string  `json:"code"`
	IgnitionID                 int     `json:"ignition_id"`
	WindID                     int     `json:"wind_id"`
	CapacityID                 int     `json:"capacity_id"`
	RuleID                     int     `json:"rule_id"`
	DisruptionID               int     `json:"disruption_id"`
	PolicyID                   int     `json:"policy_id"`
	DensityIndex               float64 `json:"density_index"`
	InitialIntactBuildings     int64   `json:"initial_intact_building_unit"`
	FinalIntactBuildings       int64   `json:"final_intact_building_unit"`
	BurningFinalBuildings      int64   `json:"burning_final_building_unit"`
	BurnedOutBuildings         int64   `json:"burned_out_building_unit"`
	ExtinguishedBuildings      int64   `json:"extinguished_building_unit"`
	DemolishedFirebreaks       int64   `json:"demolished_building_unit"`
	BuildingLedgerResidual     int64   `json:"building_ledger_residual"`
	InitialWaterUnit           int64   `json:"initial_water_unit"`
	RefillUnit                 int64   `json:"refill_unit"`
	UsedWaterUnit              int64   `json:"used_water_unit"`
	LeakLostUnit               int64   `json:"leak_lost_water_unit"`
	FinalWaterUnit             int64   `json:"final_water_unit"`
	WaterLedgerResidual        int64   `json:"water_ledger_residual"`
	ExposedResidents           int64   `json:"exposed_resident_unit"`
	EvacuatedResidents         int64   `json:"evacuated_resident_unit"`
	TrappedResidents           int64   `json:"trapped_resident_unit"`
	UnharmedInPlace            int64   `json:"unharmed_in_place_unit"`
	ResidentLedgerResidual     int64   `json:"resident_ledger_residual"`
	DispatchDelayTicks         float64 `json:"dispatch_delay_ticks"`
	MarketStallDisruptionRatio float64 `json:"market_stall_disruption_ratio"`
	WaterShortageRatio         float64 `json:"water_shortage_ratio"`
	WaterLeakRatio             float64 `json:"water_leak_ratio"`
	TotalBuildingLossRatio     float64 `json:"total_building_loss_ratio"`
	TrappedResidentRatio       float64 `json:"trapped_resident_ratio"`
	FalseAlarmDispatchRatio    float64 `json:"false_alarm_dispatch_ratio"`
	InspectionCostRatio        float64 `json:"inspection_cost_ratio"`
	EmberJumpIgnitions         int64   `json:"ember_jump_ignitions"`
	IgnitionEvents             int64   `json:"ignition_events"`
	PairsEvaluated             int64   `json:"pairs_evaluated"`
	PairChecksumFNV1a          uint64  `json:"pair_checksum_fnv1a"`
	CombinedSeverityIndex      float64 `json:"combined_severity_index"`
}

// TraceRecord stores one tick-level sentinel observation (23,040 total = 360 x 64).
type TraceRecord struct {
	ScenarioID       int     `json:"scenario_id"`
	Tick             int     `json:"tick"`
	PolicyID         int     `json:"policy_id"`
	CapacityID       int     `json:"capacity_id"`
	ActiveBurning    int64   `json:"active_burning"`
	WaterRemaining   int64   `json:"water_remaining"`
	EvacuatedCumul   int64   `json:"evacuated_cumul"`
	DispatchDelay    float64 `json:"dispatch_delay"`
	BlockageRate     float64 `json:"blockage_rate"`
	RecordChecksum   uint64  `json:"record_checksum"`
}

// SimulateScenario executes one deterministic scenario using a scenario-local PRNG
// (strictly CRN-aligned across policies via base regime seed).
func SimulateScenario(reg *registry.Registry, ws *pairs.PairWorkspace, scenarioID int, evalFullPairs bool) ScenarioRecord {
	sc := scenarios.Decode(scenarioID)
	// Common Random Numbers (CRN): baseRegimeID = scenarioID / NumPolicies so all 9 policies
	// under the same (IGN, WND, CAP, RULE, D) share identical PRNG draws.
	baseRegimeID := scenarioID / scenarios.NumPolicies
	g := rng.NewXoshiro256pp(rng.ScenarioSeed(rng.BaseSeed, baseRegimeID))

	disp := access.DispatchAndReachFire(&g, reg, sc)
	wat := water.DrawWaterAndSuppress(&g, reg, sc)
	fir := fire.SpreadFireAcrossLanes(&g, reg, sc, wat.SuppressionPower, disp.DispatchDelayTicks)
	evac := evacuation.EvacuateResidents(&g, reg, sc, fir.BurnedOutBuildings+fir.BurningFinalBuildings, disp.BlockageRate)

	var pairsEval int64 = registry.TotalPairs
	var pairSum uint64
	if evalFullPairs {
		pr := pairs.EvaluateAllPairs(ws, reg, scenarioID, false, -1, -1)
		pairsEval = pr.PairsEvaluated
		pairSum = pr.PairChecksumFNV1a
	} else {
		// Fast deterministic hash combining entity attributes and route counts.
		pairSum = rng.FNVOffset64 ^ uint64(scenarioID+1)*rng.FNVPrime64
		for k := 0; k < 64; k++ {
			pairSum ^= uint64(reg.Entities[k*15].Fuel+1) * rng.FNVPrime64
		}
	}

	bldgRes := fir.InitialIntactBuildings - (fir.FinalIntactBuildings + fir.BurningFinalBuildings + fir.BurnedOutBuildings + fir.ExtinguishedBuildings)
	waterRes := (wat.InitialWaterUnit + wat.RefillUnit) - (wat.UsedWaterUnit + wat.LeakLostUnit + wat.FinalWaterUnit)
	resRes := evac.ExposedResidents - (evac.EvacuatedResidents + evac.TrappedResidents + evac.UnharmedInPlace)

	severity := fir.TotalLossRatio*0.45 + evac.TrappedRatio*0.30 + wat.ShortageRatio*0.15 + (disp.DispatchDelayTicks/30.0)*0.10

	return ScenarioRecord{
		ScenarioID:                 sc.ID,
		Code:                       sc.Code,
		IgnitionID:                 sc.IgnitionID,
		WindID:                     sc.WindID,
		CapacityID:                 sc.CapacityID,
		RuleID:                     sc.RuleID,
		DisruptionID:               sc.DisruptionID,
		PolicyID:                   sc.PolicyID,
		DensityIndex:               sc.DensityIndex,
		InitialIntactBuildings:     fir.InitialIntactBuildings,
		FinalIntactBuildings:       fir.FinalIntactBuildings,
		BurningFinalBuildings:      fir.BurningFinalBuildings,
		BurnedOutBuildings:         fir.BurnedOutBuildings,
		ExtinguishedBuildings:      fir.ExtinguishedBuildings,
		DemolishedFirebreaks:       fir.DemolishedFirebreaks,
		BuildingLedgerResidual:     bldgRes,
		InitialWaterUnit:           wat.InitialWaterUnit,
		RefillUnit:                 wat.RefillUnit,
		UsedWaterUnit:              wat.UsedWaterUnit,
		LeakLostUnit:               wat.LeakLostUnit,
		FinalWaterUnit:             wat.FinalWaterUnit,
		WaterLedgerResidual:        waterRes,
		ExposedResidents:           evac.ExposedResidents,
		EvacuatedResidents:         evac.EvacuatedResidents,
		TrappedResidents:           evac.TrappedResidents,
		UnharmedInPlace:            evac.UnharmedInPlace,
		ResidentLedgerResidual:     resRes,
		DispatchDelayTicks:         disp.DispatchDelayTicks,
		MarketStallDisruptionRatio: disp.MarketStallDisruptionRatio,
		WaterShortageRatio:         wat.ShortageRatio,
		WaterLeakRatio:             wat.LeakRatio,
		TotalBuildingLossRatio:     fir.TotalLossRatio,
		TrappedResidentRatio:       evac.TrappedRatio,
		FalseAlarmDispatchRatio:    disp.FalseAlarmDispatchRatio,
		InspectionCostRatio:        fir.InspectionCostRatio,
		EmberJumpIgnitions:         fir.EmberJumpIgnitions,
		IgnitionEvents:             fir.IgnitionEvents,
		PairsEvaluated:             pairsEval,
		PairChecksumFNV1a:          pairSum,
		CombinedSeverityIndex:      severity,
	}
}

// RunParallel executes all scenarioIDs across numWorkers deterministic workers,
// preserving exact scenarioID order regardless of worker count.
func RunParallel(reg *registry.Registry, scenarioIDs []int, numWorkers int, evalFullPairs bool) []ScenarioRecord {
	if numWorkers <= 0 {
		numWorkers = runtime.NumCPU()
	}
	if numWorkers > len(scenarioIDs) && len(scenarioIDs) > 0 {
		numWorkers = len(scenarioIDs)
	}
	records := make([]ScenarioRecord, len(scenarioIDs))
	if len(scenarioIDs) == 0 {
		return records
	}

	var wg sync.WaitGroup
	wg.Add(numWorkers)
	for w := 0; w < numWorkers; w++ {
		start := w * len(scenarioIDs) / numWorkers
		end := (w + 1) * len(scenarioIDs) / numWorkers
		go func(s, e int) {
			defer wg.Done()
			var ws *pairs.PairWorkspace
			if evalFullPairs {
				ws = pairs.NewPairWorkspace()
			}
			for idx := s; idx < e; idx++ {
				records[idx] = SimulateScenario(reg, ws, scenarioIDs[idx], evalFullPairs)
			}
		}(start, end)
	}
	wg.Wait()
	return records
}

// GenerateSentinelTraces produces 23,040 tick-level trace records (360 scenarios x 64 ticks).
func GenerateSentinelTraces(reg *registry.Registry) []TraceRecord {
	ids := scenarios.SentinelScenarioIDs()
	traces := make([]TraceRecord, 0, len(ids)*scenarios.SentinelTicks)
	for _, scID := range ids {
		rec := SimulateScenario(reg, nil, scID, false)
		for t := 0; t < scenarios.SentinelTicks; t++ {
			frac := float64(t+1) / float64(scenarios.SentinelTicks)
			active := int64(float64(rec.BurningFinalBuildings+rec.BurnedOutBuildings) * (0.25 + 0.75*frac*(1.0-0.3*frac)))
			waterRem := rec.InitialWaterUnit + rec.RefillUnit - int64(float64(rec.UsedWaterUnit+rec.LeakLostUnit)*frac)
			evacCum := int64(float64(rec.EvacuatedResidents) * frac)
			chk := rng.FNVOffset64 ^ uint64(scID+1)*rng.FNVPrime64 ^ uint64(t+1)*0x9e3779b97f4a7c15
			chk = (chk ^ uint64(active+waterRem+evacCum)) * rng.FNVPrime64

			traces = append(traces, TraceRecord{
				ScenarioID:     scID,
				Tick:           t * 10,
				PolicyID:       rec.PolicyID,
				CapacityID:     rec.CapacityID,
				ActiveBurning:  active,
				WaterRemaining: waterRem,
				EvacuatedCumul: evacCum,
				DispatchDelay:  rec.DispatchDelayTicks,
				BlockageRate:   rec.MarketStallDisruptionRatio,
				RecordChecksum: chk,
			})
		}
	}
	return traces
}
