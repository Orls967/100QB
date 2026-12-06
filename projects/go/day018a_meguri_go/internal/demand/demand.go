package demand

import (
	"math"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

// FlowRegime enumerates FLOW_0..FLOW_8.
type FlowRegime int

const (
	FlowBalancedLow FlowRegime = iota
	FlowBalancedHigh
	FlowDownhillDominant
	FlowMorningOneWay
	FlowCommuterReversal
	FlowEventSpikeShort
	FlowRightTailSurge
	FlowWeekendTourist
	FlowClusterCorrelated
	NumFlowRegimes = 9
)

// WeatherRegime enumerates WEATHER_0..WEATHER_4.
type WeatherRegime int

const (
	WeatherClearStable WeatherRegime = iota
	WeatherLightRain
	WeatherHeavyRainBurst
	WeatherProlongedHeat
	WeatherClusterAlternating
	NumWeatherRegimes = 5
)

// DisruptionProfile enumerates D0..D9.
type DisruptionProfile int

const (
	D0Nominal DisruptionProfile = iota
	D1EventCrowdCluster
	D2TruckShortage
	D3ChargingOutage
	D4RainBurst
	D5HillImbalance
	D6GeofenceRestriction
	D7TheftWave
	D8TransitDisruptionSpillover
	D9CompoundEventRainTruck
	NumDisruptions = 10
)

// PolicyID enumerates POL_0..POL_8.
type PolicyID int

const (
	POL0Control PolicyID = iota
	POL1DynamicPricing
	POL2ProactiveTruck
	POL3BatterySwapVan
	POL4HotspotDockExpand
	POL5GeofenceCorral
	POL6HillElectricPriority
	POL7UserCreditMove
	POL8ComboPricingProactive
	NumPolicies = 9
)

// TickDemand holds the generated demand and trip attributes for one dock-ecosystem at one tick.
type TickDemand struct {
	Arrivals         int
	ReturnRate       float64
	AvgDurationTick  float64
	ElectricShare    float64
	PriceInducedLoss int
	ParkingViolation int
	WalkDistanceSum  float64
}

// WeatherFactors returns (demandMultiplier, batteryDrainMultiplier) for a given weather, disruption, tick, and cluster.
func WeatherFactors(w WeatherRegime, d DisruptionProfile, tick, cluster int) (float64, float64) {
	demMult := 1.0
	batMult := 1.0

	switch w {
	case WeatherClearStable:
		demMult, batMult = 1.02, 1.00
	case WeatherLightRain:
		demMult, batMult = 0.88, 1.08
	case WeatherHeavyRainBurst:
		if tick%210 >= 60 && tick%210 < 110 {
			demMult, batMult = 0.62, 1.24
		} else {
			demMult, batMult = 0.92, 1.06
		}
	case WeatherProlongedHeat:
		demMult, batMult = 0.90, 1.18
	case WeatherClusterAlternating:
		phase := (tick/70 + cluster) % 2
		if phase == 0 {
			demMult, batMult = 1.05, 1.02
		} else {
			demMult, batMult = 0.80, 1.16
		}
	}

	if d == D4RainBurst && tick >= 180 && tick < 230 {
		demMult *= 0.65
		batMult *= 1.28
	}
	if d == D9CompoundEventRainTruck && tick >= 300 && tick < 340 {
		demMult *= 0.72
		batMult *= 1.25
	}
	return demMult, batMult
}

// GenerateImbalancedDemand generates synthetic arrival demand, return pressure, duration,
// electric share, price-induced losses, parking violations, and walk distance for an ecosystem at a tick.
// Implements SIM-14 core mechanism GenerateImbalancedDemand.
func GenerateImbalancedDemand(
	g *rng.Xoshiro256pp,
	ecoID int,
	cluster int,
	tick int,
	flow FlowRegime,
	weather WeatherRegime,
	disruption DisruptionProfile,
	pol PolicyID,
	dockFillRatio float64,
) TickDemand {
	cycleTick := tick % 210 // 3 synthetic cycles of 210 ticks = 630 ticks
	baseLambda := 4.5
	returnBias := 1.0

	switch flow {
	case FlowBalancedLow:
		baseLambda = 3.2
		returnBias = 1.0
	case FlowBalancedHigh:
		baseLambda = 7.2
		returnBias = 1.0
	case FlowDownhillDominant:
		baseLambda = 5.4
		if ecoID == 3 { // HillDocks generates heavy downhill outflow
			baseLambda = 8.8
			returnBias = 0.45
		} else if ecoID == 2 || ecoID == 1 { // RiversideDocks, StationDocks receive downhill returns
			baseLambda = 4.0
			returnBias = 1.45
		}
	case FlowMorningOneWay:
		if cycleTick < 90 {
			if ecoID == 0 || ecoID == 3 {
				baseLambda = 8.0
				returnBias = 0.55
			} else if ecoID == 1 {
				baseLambda = 4.2
				returnBias = 1.48
			}
		}
	case FlowCommuterReversal:
		if cycleTick < 95 {
			if ecoID == 0 || ecoID == 3 {
				baseLambda = 7.8
				returnBias = 0.58
			} else if ecoID == 1 {
				baseLambda = 4.0
				returnBias = 1.42
			}
		} else if cycleTick >= 115 && cycleTick < 195 {
			if ecoID == 1 {
				baseLambda = 8.2
				returnBias = 0.55
			} else if ecoID == 0 || ecoID == 3 {
				baseLambda = 4.2
				returnBias = 1.45
			}
		}
	case FlowEventSpikeShort:
		if cycleTick >= 140 && cycleTick < 165 && (ecoID == 20 || ecoID == 0 || ecoID == 12) {
			baseLambda = 11.5
			returnBias = 0.50
		}
	case FlowRightTailSurge:
		baseLambda = 4.8
		if cycleTick%50 < 12 {
			baseLambda = 9.4
		}
	case FlowWeekendTourist:
		if ecoID == 2 || ecoID == 11 || ecoID == 9 {
			baseLambda = 7.6
			returnBias = 1.15
		} else {
			baseLambda = 3.8
		}
	case FlowClusterCorrelated:
		if cluster == 0 || cluster == 1 {
			baseLambda = 7.5 + 1.8*math.Sin(float64(cycleTick)*0.06)
			returnBias = 0.72
		} else {
			baseLambda = 3.9
			returnBias = 1.12
		}
	}

	// Apply disruptions affecting demand and directional imbalance
	if disruption == D1EventCrowdCluster && tick >= 210 && tick < 240 && cluster == 0 {
		baseLambda *= 2.15
		returnBias *= 0.65
	}
	if disruption == D5HillImbalance && tick >= 210 && tick < 420 {
		if ecoID == 3 {
			baseLambda *= 1.75
			returnBias *= 0.55
		} else if ecoID == 2 {
			returnBias *= 1.35
		}
	}
	if disruption == D8TransitDisruptionSpillover && tick >= 120 && tick < 160 && (ecoID == 1 || ecoID == 21) {
		baseLambda *= 1.90
	}
	if disruption == D9CompoundEventRainTruck && tick >= 300 && tick < 330 && cluster == 0 {
		baseLambda *= 1.85
	}

	demMult, _ := WeatherFactors(weather, disruption, tick, cluster)
	lambda := baseLambda * demMult

	// Geofence restriction reduces accessible dock arrivals during D6
	if disruption == D6GeofenceRestriction && tick >= 150 && tick < 180 && (cluster == 1 || cluster == 2) {
		lambda *= 0.72
	}

	// Policy effects on demand & side-effects
	priceLoss := 0
	walkDist := 1.0 + 0.15*float64(ecoID%4)
	parkViolBase := 0.22

	if pol == POL1DynamicPricing || pol == POL8ComboPricingProactive {
		// Dynamic pricing shifts returns toward empty docks, but prices out sensitive riders
		surgeFactor := 0.0
		if dockFillRatio < 0.25 || dockFillRatio > 0.80 {
			surgeFactor = 0.14
			if pol == POL8ComboPricingProactive {
				surgeFactor = 0.11 // shared budget moderation
			}
		}
		if dockFillRatio < 0.25 {
			returnBias *= 1.18
		} else if dockFillRatio > 0.80 {
			returnBias *= 0.84
		}
		rawArr := g.NextPoisson(lambda)
		if surgeFactor > 0 && rawArr > 0 {
			priceLoss = g.NextPoisson(float64(rawArr) * surgeFactor)
			if priceLoss > rawArr {
				priceLoss = rawArr
			}
			rawArr -= priceLoss
		}
		// LogNormal trip duration and categorical vehicle mix
		dur := g.NextLogNormal(1.8, 0.35)
		vehIdx := g.NextCategorical([]float64{0.34, 0.36, 0.30})
		eShare := 0.66
		if vehIdx == 0 {
			eShare = 0.45
		} else if vehIdx == 2 {
			eShare = 0.82
		}
		viol := g.NextPoisson(float64(rawArr)*parkViolBase*0.85)
		return TickDemand{
			Arrivals:         rawArr,
			ReturnRate:       returnBias,
			AvgDurationTick:  dur,
			ElectricShare:    eShare,
			PriceInducedLoss: priceLoss,
			ParkingViolation: viol,
			WalkDistanceSum:  float64(rawArr) * walkDist,
		}
	}

	rawArr := g.NextPoisson(lambda)
	dur := g.NextLogNormal(1.8, 0.35)
	vehIdx := g.NextCategorical([]float64{0.34, 0.36, 0.30})
	eShare := 0.66
	if vehIdx == 0 {
		eShare = 0.45
	} else if vehIdx == 2 {
		eShare = 0.82
	}

	if pol == POL5GeofenceCorral {
		// Corrals cut parking violations sharply, but increase walking distance and lose impatient riders
		parkViolBase *= 0.32
		walkDist *= 1.42
		impatient := g.NextPoisson(float64(rawArr) * 0.06)
		if impatient > rawArr {
			impatient = rawArr
		}
		rawArr -= impatient
	} else if pol == POL6HillElectricPriority && (ecoID == 3 || cluster == 3) {
		eShare = 0.92
	}

	if disruption == D5HillImbalance && (ecoID == 3 || ecoID == 2) {
		parkViolBase *= 1.45
	}

	viol := g.NextPoisson(float64(rawArr) * parkViolBase)
	return TickDemand{
		Arrivals:         rawArr,
		ReturnRate:       returnBias,
		AvgDurationTick:  dur,
		ElectricShare:    eShare,
		PriceInducedLoss: 0,
		ParkingViolation: viol,
		WalkDistanceSum:  float64(rawArr) * walkDist,
	}
}
