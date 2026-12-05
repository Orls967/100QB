// Package tailings models tailings generation across 9 regimes (TAIL_0..TAIL_8),
// internal wash-plant-to-dam routing, secured removal, and uncontrolled release.
package tailings

import (
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/scenarios"
	"math"
)

func SampleClusterTailingsGen(r *rng.Xoshiro256Pp, tailIdx, distIdx, tick, clusterID int) float64 {
	tickInCycle := tick % scenarios.TicksPerCycle
	var base float64
	switch tailIdx {
	case 0: // LowStable
		base = 8.0 * r.NextLognormal(0.0, 0.16)
	case 1: // HighStable
		base = 18.0 * r.NextLognormal(0.0, 0.18)
	case 2: // ShortBatch
		if tickInCycle >= 30 && tickInCycle < 85 {
			base = 24.0 * r.NextGamma(2.5, 1.0)
		} else {
			base = 4.0
		}
	case 3: // RightTailBatch
		base = 11.0 * r.NextLognormal(0.0, 0.55)
	case 4: // MixedSize
		if r.NextFloat64() < 0.5 {
			base = 10.0 * r.NextGamma(3.0, 1.0)
		} else {
			base = 16.0 * r.NextLognormal(0.0, 0.35)
		}
	case 5: // FastSettling
		base = 13.0 * r.NextGamma(3.5, 1.0)
	case 6: // SlowSettling
		base = 14.0 * r.NextGamma(2.2, 1.0)
	case 7: // DelayedPulse
		if tickInCycle >= 110 && tickInCycle < 165 {
			base = 22.0 * r.NextLognormal(0.0, 0.30)
		} else {
			base = 5.0
		}
	default: // Reclaimable
		base = 12.0 * r.NextBeta(3.2, 2.0) * 1.4
	}

	if distIdx == 5 && tick >= 180 && tick < 230 { // D5_TailingsGenerationSurge
		base *= 1.65
	}
	if clusterID%3 == 0 {
		base *= 1.08
	}
	if base < 1.0 {
		return 1.0
	}
	return base
}

type RouteParams struct {
	StockUnit         int64
	GeneratedUnit     int64
	ClosureStage      int
	CapFactor         float64
	PriorityAccel     float64
	ScheduledReclaim  float64
	ContainMult       float64
	StorageLossActive bool
}

type RouteOutcome struct {
	SecuredRemoved    int64
	UncontrolledRel   int64
	InternalTransfer  int64
}

func RouteTailings(p RouteParams) RouteOutcome {
	avail := p.StockUnit + p.GeneratedUnit
	effCap := p.CapFactor
	if p.StorageLossActive {
		effCap *= 0.72
	}

	// Scheduled reclamation (POL_7) and priority closure (POL_1) increase secured removal
	remRate := 0.018 + 0.032*p.ScheduledReclaim + 0.018*p.PriorityAccel
	if p.ClosureStage >= 2 {
		remRate *= 1.25
	}
	if remRate > 0.25 {
		remRate = 0.25
	}
	secured := int64(math.Round(float64(avail) * remRate))
	if secured > avail {
		secured = avail
	}
	if secured < 0 {
		secured = 0
	}

	rem := avail - secured
	relRate := (0.006 / (0.6 + 0.4*effCap*p.ContainMult))
	if p.ClosureStage >= 3 {
		relRate *= 0.25
	}
	if relRate > 0.12 {
		relRate = 0.12
	}
	uncontrolled := int64(math.Round(float64(rem) * relRate))
	if uncontrolled > rem {
		uncontrolled = rem
	}
	if uncontrolled < 0 {
		uncontrolled = 0
	}

	internal := int64(math.Round(float64(p.GeneratedUnit) * 0.45))
	return RouteOutcome{
		SecuredRemoved:   secured,
		UncontrolledRel:  uncontrolled,
		InternalTransfer: internal,
	}
}

func VerifyTailingsFixture() bool {
	out := RouteTailings(RouteParams{
		StockUnit:        1000,
		GeneratedUnit:    100,
		ClosureStage:     1,
		CapFactor:        1.0,
		PriorityAccel:    0.0,
		ScheduledReclaim: 0.38,
		ContainMult:      1.0,
	})
	finalStock := 1000 + 100 - out.SecuredRemoved - out.UncontrolledRel
	return out.SecuredRemoved > 0 && out.UncontrolledRel >= 0 && finalStock >= 0
}
