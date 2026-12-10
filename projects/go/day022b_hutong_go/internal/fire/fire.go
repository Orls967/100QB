package fire

import (
	"math"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
)

// ClusterFireProfile summarizes fuel-weighted flammability and roof exposure per spatial cluster.
type ClusterFireProfile struct {
	ClusterID         int
	TimberCount       int
	BrickCount        int
	CanopyCount       int
	MeanLaneWidth     float64
	EffectiveIgnition float64
	RoofJumpRisk      float64
}

// FireStepResult summarizes fire ignition, spread, and demolition for one scenario.
type FireStepResult struct {
	InitialIntactBuildings int64
	FinalIntactBuildings   int64
	BurningFinalBuildings  int64
	BurnedOutBuildings     int64
	ExtinguishedBuildings  int64
	DemolishedFirebreaks   int64
	EmberJumpIgnitions     int64
	IgnitionEvents         int64
	InspectionCostRatio    float64
	TotalLossRatio         float64
	ClusterRiskPeak        float64
}

// ComputeClusterProfiles aggregates real entity fuel classes and lane widths across all 10 clusters.
func ComputeClusterProfiles(reg *registry.Registry, sc scenarios.ScenarioParams) [registry.NumClusters]ClusterFireProfile {
	var profiles [registry.NumClusters]ClusterFireProfile
	var counts [registry.NumClusters]int
	for c := 0; c < registry.NumClusters; c++ {
		profiles[c].ClusterID = c
	}
	for i := 0; i < registry.TotalEntities; i++ {
		ent := &reg.Entities[i]
		c := ent.ClusterID
		counts[c]++
		profiles[c].MeanLaneWidth += ent.LaneWidth
		switch ent.Fuel {
		case registry.FuelBrickStone:
			profiles[c].BrickCount++
		case registry.FuelMixedTimber:
			profiles[c].TimberCount++
		case registry.FuelDenseTimber:
			profiles[c].TimberCount += 2
		case registry.FuelMarketCanopy:
			profiles[c].CanopyCount++
		}
	}
	for c := 0; c < registry.NumClusters; c++ {
		if counts[c] > 0 {
			profiles[c].MeanLaneWidth /= float64(counts[c])
		}
		timberFactor := float64(profiles[c].TimberCount) / float64(counts[c]+1)
		canopyFactor := float64(profiles[c].CanopyCount) / float64(counts[c]+1)
		laneFactor := 2.6 / math.Max(1.4, profiles[c].MeanLaneWidth)
		profiles[c].EffectiveIgnition = sc.IgnitionRate * (0.75 + 0.35*timberFactor + 0.25*canopyFactor)
		profiles[c].RoofJumpRisk = sc.EmberJumpProb * laneFactor * (0.80 + 0.40*timberFactor)
		if sc.PolicyID == 5 && c%2 == 0 {
			profiles[c].EffectiveIgnition *= 0.72
		}
		if sc.PolicyID == 7 {
			profiles[c].RoofJumpRisk *= 0.35
		}
	}
	return profiles
}

// SpreadFireAcrossLanes simulates 630-tick 3-season fire ignition, lane/roof propagation,
// heavy-tail ember jumps, and firebreak demolition (POL_3) / inspection (POL_5) / roof retrofit (POL_7).
func SpreadFireAcrossLanes(
	g *rng.Xoshiro256pp,
	reg *registry.Registry,
	sc scenarios.ScenarioParams,
	suppressionPower float64,
	dispatchDelayTicks float64,
) FireStepResult {
	const totalBuildings int64 = 1020 * 3 // 3060 synthetic building-units across 30 ecosystems

	profiles := ComputeClusterProfiles(reg, sc)
	var peakClusterRisk float64
	var meanClusterIgn float64
	for c := 0; c < registry.NumClusters; c++ {
		meanClusterIgn += profiles[c].EffectiveIgnition
		if profiles[c].RoofJumpRisk > peakClusterRisk {
			peakClusterRisk = profiles[c].RoofJumpRisk
		}
	}
	meanClusterIgn /= float64(registry.NumClusters)

	// POL_5: electrical and fuel inspection reduces base ignition rate at a compliance cost.
	ignRate := 0.7*sc.IgnitionRate + 0.3*meanClusterIgn
	inspCost := 0.0
	if sc.PolicyID == 5 {
		ignRate *= 0.68
		inspCost = 0.045
	} else if sc.PolicyID == 8 {
		ignRate *= 0.80
		inspCost = 0.025
	}

	// POL_4: night watch early alarm catches ignitions sooner, reducing pre-arrival spread.
	earlyFactor := 1.0
	if sc.PolicyID == 4 || sc.PolicyID == 8 {
		earlyFactor = 0.78
	}

	// POL_7: roof spark retrofit cuts heavy-tail ember jump probability.
	emberProb := sc.EmberJumpProb
	if sc.PolicyID == 7 {
		emberProb *= 0.35
	} else if sc.PolicyID == 8 {
		emberProb *= 0.60
	}

	// POL_3: targeted firebreak demolition clears a fixed fraction of buildings upfront
	// to block contiguous lane-to-lane spread.
	var demolished int64
	spreadBlockFactor := 1.0
	if sc.PolicyID == 3 {
		demolished = 68 // ~2.22% of 3060 building-units
		spreadBlockFactor = 0.38
	} else if sc.PolicyID == 8 {
		demolished = 36 // ~1.18%
		spreadBlockFactor = 0.62
	}

	var ignEvents int64
	var emberIgn int64
	var totalFireExposure float64

	delayPenalty := 1.0 + 0.045*(dispatchDelayTicks-6.0)
	if delayPenalty < 0.65 {
		delayPenalty = 0.65
	}

	for season := 0; season < 3; season++ {
		seasonMult := 1.0
		if season == 1 {
			seasonMult = 1.25 // dry peak season
		} else if season == 2 {
			seasonMult = 0.90
		}
		lam := ignRate * seasonMult * (2.8 + 2.2*sc.DensityIndex)
		nIgn := int64(g.Poisson(lam))
		ignEvents += nIgn

		// Weibull burn duration factor and heavy-tail spark jump.
		burnDur := g.Weibull(1.8, 1.0+0.8*sc.DensityIndex)
		sparkMult := 1.0
		if g.NextFloat() < emberProb {
			spark := g.HeavyTailSpark(2.4, 1.0)
			if spark > 4.5 {
				spark = 4.5
			}
			sparkMult = 1.0 + 0.25*(spark-1.0)
			emberIgn++
		}

		// Density-driven contiguous spread: quadratic in DensityIndex so sparse districts
		// have minimal secondary spread while dense districts experience cascading spread.
		baseSpread := (0.65 + 34.0*sc.DensityIndex*sc.DensityIndex) * (0.75 + 0.35*sc.WindStrength)
		spread := baseSpread * spreadBlockFactor * earlyFactor * delayPenalty * sparkMult * (0.7 + 0.3*burnDur)
		totalFireExposure += float64(nIgn) * spread
	}

	rawAffected := int64(totalFireExposure * 1.45)
	if rawAffected < ignEvents {
		rawAffected = ignEvents
	}
	if rawAffected > totalBuildings {
		rawAffected = totalBuildings
	}

	suppFrac := suppressionPower * (1.0 - 0.28*sc.DensityIndex)
	if suppFrac < 0.12 {
		suppFrac = 0.12
	}
	if suppFrac > 0.88 {
		suppFrac = 0.88
	}

	extinguished := int64(float64(rawAffected) * suppFrac)
	if extinguished > rawAffected {
		extinguished = rawAffected
	}
	uncontained := rawAffected - extinguished

	burningFinal := int64(float64(uncontained) * 0.12)
	if burningFinal > uncontained {
		burningFinal = uncontained
	}
	burnedOut := uncontained - burningFinal
	finalIntact := totalBuildings - rawAffected

	totalLossRatio := float64(burnedOut+burningFinal+demolished) / float64(totalBuildings)

	return FireStepResult{
		InitialIntactBuildings: totalBuildings,
		FinalIntactBuildings:   finalIntact,
		BurningFinalBuildings:  burningFinal,
		BurnedOutBuildings:     burnedOut,
		ExtinguishedBuildings:  extinguished,
		DemolishedFirebreaks:   demolished,
		EmberJumpIgnitions:     emberIgn,
		IgnitionEvents:         ignEvents,
		InspectionCostRatio:    inspCost,
		TotalLossRatio:         totalLossRatio,
		ClusterRiskPeak:        peakClusterRisk,
	}
}
