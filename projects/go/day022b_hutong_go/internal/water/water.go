package water

import (
	"math"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
)

// HydraulicNodeProfile captures hydrant, communal tank, and canal intake capacity.
type HydraulicNodeProfile struct {
	HydrantHeadBar float64
	TankReserve    int64
	CanalIntakeCap int64
	PressureFactor float64
}

// WaterStepResult tracks the exact integer water-unit ledger and shortage/leak ratios.
type WaterStepResult struct {
	InitialWaterUnit int64
	RefillUnit       int64
	UsedWaterUnit    int64
	LeakLostUnit     int64
	FinalWaterUnit   int64
	ShortageRatio    float64
	LeakRatio        float64
	SuppressionPower float64
	HydrantHeadBar   float64
}

// ComputeHydraulicProfile computes hydraulic head and reserve capacity from registry water ecosystems.
func ComputeHydraulicProfile(reg *registry.Registry, sc scenarios.ScenarioParams) HydraulicNodeProfile {
	var sumHyd float64
	var cnt int
	for i := 0; i < registry.TotalEntities; i++ {
		ent := &reg.Entities[i]
		if ent.EcosystemID == 5 || ent.EcosystemID == 6 || ent.EcosystemID == 15 {
			sumHyd += ent.HydrantAccess
			cnt++
		}
	}
	meanHyd := 0.80
	if cnt > 0 {
		meanHyd = sumHyd / float64(cnt)
	}
	head := 3.6 * meanHyd * sc.WaterStress
	if sc.PolicyID == 2 {
		head *= 1.28
	} else if sc.PolicyID == 8 {
		head *= 1.14
	}
	if sc.DisruptionID == 2 {
		head *= 0.65
	}
	pressureFactor := math.Min(1.25, math.Max(0.45, head/3.4))
	return HydraulicNodeProfile{
		HydrantHeadBar: head,
		TankReserve:    reg.Ecosystems[6].WaterQuota * 6,
		CanalIntakeCap: reg.Ecosystems[15].WaterQuota * 4,
		PressureFactor: pressureFactor,
	}
}

// DrawWaterAndSuppress simulates hydrant, tank, and canal water draw with lognormal demand.
// Guarantees exact integer conservation:
// initial_water_unit + refill_unit = used_water_unit + leak_lost_water_unit + final_water_unit.
func DrawWaterAndSuppress(g *rng.Xoshiro256pp, reg *registry.Registry, sc scenarios.ScenarioParams) WaterStepResult {
	hyd := ComputeHydraulicProfile(reg, sc)
	initialWater := int64(4200 + 220*(3-sc.CapacityID))
	refill := int64(float64(1800) * sc.WaterStress)

	leakRate := 0.045
	if sc.DisruptionID == 8 || sc.DisruptionID == 9 {
		leakRate += 0.035
	}
	if sc.PolicyID == 2 {
		initialWater += 1650
		refill += 850
		leakRate += 0.055
	} else if sc.PolicyID == 8 {
		initialWater += 900
		refill += 450
		leakRate += 0.025
	}

	totalAvailable := initialWater + refill
	leakLost := int64(float64(totalAvailable) * leakRate)
	if leakLost > totalAvailable {
		leakLost = totalAvailable
	}
	netSupply := totalAvailable - leakLost

	demandDraw := g.LogNormal(0.0, 0.22)
	targetDemand := int64((3400.0 + 1650.0*sc.DensityIndex + 380.0*sc.IgnitionRate) * demandDraw)
	if targetDemand < 500 {
		targetDemand = 500
	}

	used := targetDemand
	var unmet int64
	if used > netSupply {
		unmet = used - netSupply
		used = netSupply
	}
	finalWater := netSupply - used

	shortageRatio := float64(unmet) / float64(targetDemand)
	leakRatio := float64(leakLost) / float64(totalAvailable)
	suppPower := (float64(used) / float64(targetDemand)) * (0.64 + 0.14*sc.WaterStress + 0.04*hyd.PressureFactor)
	if suppPower > 0.92 {
		suppPower = 0.92
	}

	return WaterStepResult{
		InitialWaterUnit: initialWater,
		RefillUnit:       refill,
		UsedWaterUnit:    used,
		LeakLostUnit:     leakLost,
		FinalWaterUnit:   finalWater,
		ShortageRatio:    shortageRatio,
		LeakRatio:        leakRatio,
		SuppressionPower: suppPower,
		HydrantHeadBar:   hyd.HydrantHeadBar,
	}
}
