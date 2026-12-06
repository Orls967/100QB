package cooling

import (
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
)

// CoolingResult summarizes one tick of RemoveHeatThroughCooling across 10 clusters.
type CoolingResult struct {
	GeneratedHeat     int64
	RemovedHeat       int64
	DissipatedHeat    int64
	CoolingEnergyUnit float64
	ThrottleTicks     int64
	PeakHallTemp      float64
	ReusedHeatUnit    float64
}

// RemoveHeatThroughCooling simulates heat generation, chiller/cold-aisle removal, thermal storage, and throttling.
func RemoveHeatThroughCooling(
	prng *rng.Xoshiro256PP,
	tick int,
	tariffRegime uint8,
	disruption uint8,
	pol tariff.PolicyConfig,
	baseCoolCap [registry.NumClusters]int64,
	tankCap int64,
	completedPerCluster [registry.NumClusters]int64,
	thermalStore *[registry.NumClusters]int64,
	tankStored *[registry.NumClusters]int64,
	hallTemp *[registry.NumClusters]float64,
	throttleFrac *[registry.NumClusters]float64,
) CoolingResult {
	var res CoolingResult
	res.PeakHallTemp = 20.0

	for c := 0; c < registry.NumClusters; c++ {
		// Ambient heat + compute heat generation (integer heat-units)
		ambient := int64(8 + int(math.Round(3.0*math.Sin(float64(tick+c*11)*0.03))))
		if (disruption == 1 || disruption == 9) && tick >= 150 && tick < 180 && c <= 3 {
			// D1_HeatWaveCluster or D9_CompoundHeatTariffOutage
			ambient += 14
		}
		noiseHeat := int64(prng.Intn(3))
		genHeat := completedPerCluster[c] + ambient + noiseHeat
		thermalStore[c] += genHeat
		res.GeneratedHeat += genHeat

		// Chiller capacity with disruptions
		coolCap := baseCoolCap[c]
		if (disruption == 2 || disruption == 9) && tick >= 240 && tick < 280 {
			coolCap = (coolCap * 62) / 100
		}
		if pol.HeatReuseLoop {
			// POL_7 recovers waste heat but couples/constrains cooling flow by ~6%
			coolCap = (coolCap * 94) / 100
		}

		// Setpoint target & sensor drift
		setpoint := 62.0
		if pol.RaiseSetpoint {
			// POL_2 raises setpoint -> saves cooling energy at lower loads, risks throttling at high load/heat
			setpoint = 73.0
		}
		sensedTemp := hallTemp[c]
		if disruption == 7 && c >= 4 && c <= 7 { // D7_SensorDrift
			if c%2 == 0 {
				sensedTemp -= 6.0
			} else {
				sensedTemp += 6.0
			}
		}

		// POL_4 ThermalPreCooling: charge tank during cheap window, discharge during expensive window
		tankAssist := int64(0)
		tankCharge := int64(0)
		if pol.ThermalPreCool {
			if tariff.IsCheapWindow(tariffRegime, disruption, tick, c) {
				room := tankCap - tankStored[c]
				charge := coolCap / 4
				if charge > room {
					charge = room
				}
				if charge > 0 {
					tankStored[c] += charge
					tankCharge = charge
				}
			} else if tankStored[c] > 0 {
				discharge := coolCap / 3
				if discharge > tankStored[c] {
					discharge = tankStored[c]
				}
				tankStored[c] -= discharge
				tankAssist = discharge
			}
		}

		// Active chiller draw
		activeCool := coolCap + tankAssist
		if pol.RaiseSetpoint && sensedTemp < setpoint {
			// Reduced chiller duty when below raised setpoint
			activeCool = (activeCool * 68) / 100
		} else if pol.PredictiveHorizon && sensedTemp > setpoint-6.0 {
			// POL_6 pre-emptively ramps cooling slightly before threshold
			activeCool = (activeCool * 106) / 100
		}

		if activeCool > thermalStore[c] {
			activeCool = thermalStore[c]
		}
		thermalStore[c] -= activeCool
		res.RemovedHeat += activeCool

		// Passive ambient dissipation (integer heat-unit)
		passive := thermalStore[c] / 12
		if passive > thermalStore[c] {
			passive = thermalStore[c]
		}
		thermalStore[c] -= passive
		res.DissipatedHeat += passive

		if pol.HeatReuseLoop {
			res.ReusedHeatUnit += float64(activeCool) * 0.22
		}

		// Cooling energy consumption (chiller work + tank charging)
		chillerEnergy := float64(activeCool-tankAssist+tankCharge) * (0.42 + 0.004*float64(ambient))
		if chillerEnergy < 0 {
			chillerEnergy = 0
		}
		res.CoolingEnergyUnit += chillerEnergy

		// Update synthetic hall temperature
		hallTemp[c] = 28.0 + float64(thermalStore[c])*0.26 + float64(ambient)*0.45
		if hallTemp[c] > res.PeakHallTemp {
			res.PeakHallTemp = hallTemp[c]
		}

		// Throttling above thermal threshold (70.0 temp-unit)
		throttleThresh := 70.0
		if hallTemp[c] > throttleThresh {
			over := hallTemp[c] - throttleThresh
			tf := math.Min(0.65, over*0.032)
			throttleFrac[c] = tf
			res.ThrottleTicks++
		} else {
			throttleFrac[c] = 0.0
		}
	}

	return res
}
