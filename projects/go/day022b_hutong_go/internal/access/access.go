package access

import (
	"math"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
)

// CorridorImpedance summarizes narrow alley width, gate friction, and market stall encroachment.
type CorridorImpedance struct {
	MeanAlleyWidth      float64
	NarrowFraction      float64
	GateFriction        float64
	StallEncroachment   float64
	EffectiveMultiplier float64
}

// DispatchResult captures brigade travel time, blockage, market stall disruption, and false alarms.
type DispatchResult struct {
	DispatchDelayTicks         float64
	BlockageRate               float64
	MarketStallDisruptionRatio float64
	FalseAlarmDispatchRatio    float64
	PriorityScore              float64
	CorridorMultiplier         float64
}

// ComputeCorridorImpedance computes physical alley width & gate friction from registry entities.
func ComputeCorridorImpedance(reg *registry.Registry, sc scenarios.ScenarioParams) CorridorImpedance {
	var sumWidth float64
	var narrowCnt, gateCnt, stallCnt int
	for i := 0; i < registry.TotalEntities; i++ {
		ent := &reg.Entities[i]
		sumWidth += ent.LaneWidth
		if ent.LaneWidth < 2.6 {
			narrowCnt++
		}
		if ent.EcosystemID == 8 {
			gateCnt++
		} else if ent.EcosystemID == 11 {
			stallCnt++
		}
	}
	meanW := sumWidth / float64(registry.TotalEntities)
	narrowFrac := float64(narrowCnt) / float64(registry.TotalEntities)
	gateFric := 0.04 * float64(gateCnt) / float64(registry.EntitiesPerEo)
	stallEnc := 0.05 * float64(stallCnt) / float64(registry.EntitiesPerEo)
	if sc.PolicyID == 1 {
		stallEnc *= 0.25
		gateFric *= 0.50
	} else if sc.PolicyID == 8 {
		stallEnc *= 0.55
		gateFric *= 0.70
	}
	if sc.DisruptionID == 1 || sc.DisruptionID == 7 {
		stallEnc *= 1.65
	}
	mult := math.Max(0.75, math.Min(1.55, (2.8/math.Max(1.6, meanW))+0.25*narrowFrac+gateFric+stallEnc))
	return CorridorImpedance{
		MeanAlleyWidth:      meanW,
		NarrowFraction:      narrowFrac,
		GateFriction:        gateFric,
		StallEncroachment:   stallEnc,
		EffectiveMultiplier: mult,
	}
}

// ComputeDispatchPriority scores a cluster dispatch rule (RULE_0..RULE_5).
func ComputeDispatchPriority(ruleID int, density, occupancyNorm, hydrantAccess float64) float64 {
	switch ruleID {
	case 0: // Nearest
		return 1.0 - 0.15*density
	case 1: // Highest density
		return 0.75 + 0.45*density
	case 2: // Highest occupancy
		return 0.70 + 0.50*occupancyNorm
	case 3: // Hydrant proximity
		return 0.72 + 0.42*hydrantAccess
	case 4: // Evacuation hybrid
		return 0.80 + 0.25*density + 0.20*occupancyNorm
	default: // Cluster rotation
		return 0.85 + 0.15*hydrantAccess
	}
}

// DispatchAndReachFire simulates brigade routing through narrow alleys with Beta blockage
// and Gamma travel time, accounting for POL_1, POL_4, POL_6, and POL_8.
func DispatchAndReachFire(g *rng.Xoshiro256pp, reg *registry.Registry, sc scenarios.ScenarioParams) DispatchResult {
	imp := ComputeCorridorImpedance(reg, sc)

	alpha := 1.8 + 4.5*sc.BlockageMean
	beta := 5.5 - 3.0*sc.BlockageMean
	if beta < 1.2 {
		beta = 1.2
	}
	blockRate := g.Beta(alpha, beta)

	marketDisruption := 0.020 + 0.025*blockRate
	if sc.PolicyID == 1 {
		blockRate *= 0.42
		marketDisruption += 0.085
	} else if sc.PolicyID == 8 {
		blockRate *= 0.62
		marketDisruption += 0.045
	}

	falseAlarm := 0.035
	if sc.PolicyID == 4 {
		falseAlarm += 0.065
	} else if sc.PolicyID == 8 {
		falseAlarm += 0.030
	}

	shape := 3.2 + 1.5*sc.DensityIndex
	scale := (1.45 + 1.9*blockRate) * (0.85 + 0.15*imp.EffectiveMultiplier)
	travel := g.Gamma(shape, scale)

	if sc.PolicyID == 6 {
		travel *= 1.24
	}
	if sc.PolicyID == 1 {
		travel *= 0.76
	} else if sc.PolicyID == 8 {
		travel *= 0.84
	}

	prio := ComputeDispatchPriority(sc.RuleID, sc.DensityIndex, 0.65, 0.72*sc.WaterStress)
	delay := travel / prio
	if delay < 1.5 {
		delay = 1.5
	}

	return DispatchResult{
		DispatchDelayTicks:         delay,
		BlockageRate:               blockRate,
		MarketStallDisruptionRatio: marketDisruption,
		FalseAlarmDispatchRatio:    falseAlarm,
		PriorityScore:              prio,
		CorridorMultiplier:         imp.EffectiveMultiplier,
	}
}
