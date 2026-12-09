package heating

import (
	"math"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
)

// ClusterState holds per-cluster thermal state across the 630-tick simulation.
type ClusterState struct {
	OldInsulationGap [registry.NumClusters]float64
	NewInsulationGap [registry.NumClusters]float64
	OldHeatDeficit   [registry.NumClusters]float64
	NewHeatDeficit   [registry.NumClusters]float64
	ColdStreakTick   [registry.NumClusters]int
}

// HeatStepInput carries scenario parameters and policy flags for one tick of DispatchDistrictHeat.
type HeatStepInput struct {
	Tick            int
	Disruption      uint8
	HeatRegime      uint8
	ClimRegime      uint8
	Capacity        uint8
	Policy          uint8
	PlaceboZeroPath bool
	BufferLevel     int64
	BufferCap       int64
	Pol1Active      bool
	Pol3Active      bool
	Pol4Active      bool
	Pol7Active      bool
	Pol8Active      bool
	NoiseU          float64
	WeatherShock    float64
	LeakShock       int
}

// HeatStepOutput reports exact integer heat ledger increments and peak/unmet metrics for one tick.
type HeatStepOutput struct {
	GeneratedHeat    int64
	PipeLossHeat     int64
	DeliveredHeat    int64
	UnmetHeat        int64
	InternalTransfer int64
	PeakDemand       int64
	NewBufferLevel   int64
	OutdoorTemp      float64
	IsWinter         bool
	ColdClusters     int
}

// CapacityParams returns (plantCap, bufferCap, depotStock, baseCrewSlots) for CAP_0..CAP_3.
func CapacityParams(capLevel uint8) (int64, int64, int64, int64) {
	switch capLevel {
	case 0:
		return 420, 320, 48, 22
	case 1:
		return 540, 460, 64, 30
	case 2:
		return 680, 620, 82, 38
	default:
		return 840, 800, 104, 48
	}
}

// EffectiveBufferCap returns the thermal buffer capacity adjusted for POL_3 and POL_8.
func EffectiveBufferCap(capLevel uint8, policy uint8, placeboZero bool) int64 {
	_, baseBuf, _, _ := CapacityParams(capLevel)
	if placeboZero {
		return baseBuf
	}
	switch policy {
	case 3:
		return (baseBuf * 145) / 100
	case 8:
		return (baseBuf * 135) / 100
	default:
		return baseBuf
	}
}

// ComputeOutdoorTemp computes synthetic outdoor temperature for tick t and CLIM_0..CLIM_4.
func ComputeOutdoorTemp(tick int, clim uint8, weatherShock float64) (float64, bool) {
	cycTick := tick % scenarios.CycleTicks
	isWinter := cycTick < scenarios.WinterTicks
	phase := float64(cycTick) / float64(scenarios.CycleTicks)
	seasonalWave := math.Cos(2.0 * math.Pi * phase) // +1 at peak winter (t=0), -1 at summer

	var base float64
	switch clim {
	case 0: // CLIM_0_MildStable
		base = 8.0 - 2.0*seasonalWave + 1.2*weatherShock
	case 1: // CLIM_1_ModerateCold
		base = 2.0 - 4.5*seasonalWave + 2.0*weatherShock
	case 2: // CLIM_2_PeriodicSeasonal
		base = 1.5 - 9.5*seasonalWave + 2.2*weatherShock
	case 3: // CLIM_3_LongTailFreeze
		tail := 0.0
		if weatherShock < -1.1 {
			tail = (weatherShock + 1.1) * 4.5
		}
		base = 0.0 - 9.0*seasonalWave + 2.4*weatherShock + tail
	default: // CLIM_4_NorthCorrelatedFreeze
		base = -1.5 - 10.0*seasonalWave + 2.5*weatherShock
	}
	return base, isWinter
}

// isDisruptionActive checks if a disruption is active at tick t.
func isDisruptionActive(disr uint8, tick int) bool {
	cyc := tick % scenarios.CycleTicks
	switch disr {
	case 1: // D1_ColdSnap: 50 ticks per cycle [40..90)
		return cyc >= 40 && cyc < 90
	case 2: // D2_BoilerOutage: 40 ticks per cycle [50..90)
		return cyc >= 50 && cyc < 90
	case 3: // D3_PipeLeakCluster: 40 ticks in cycles 0 and 1 [60..100)
		return tick < 420 && cyc >= 60 && cyc < 100
	case 4: // D4_InsulationShortage: winter 0 [10..120)
		return tick >= 10 && tick < 120
	case 5: // D5_PowerTariffSpike: winter 1 [220..330)
		return tick >= 220 && tick < 330
	case 6: // D6_HeatPumpIcing: 30 ticks in cycles 0 and 1 [30..60)
		return tick < 420 && cyc >= 30 && cyc < 60
	case 7: // D7_MildWinterDrop: [420..450)
		return tick >= 420 && tick < 450
	case 8: // D8_CrewStrike: summer 0 [120..210)
		return tick >= 120 && tick < 210
	case 9: // D9_CompoundColdOutage
		return (cyc >= 40 && cyc < 90) || (tick < 420 && cyc >= 60 && cyc < 100)
	default:
		return false
	}
}

// DispatchDistrictHeat executes one tick of heat generation, pipe loss, buffer storage, and delivery.
func DispatchDistrictHeat(in HeatStepInput, st *ClusterState) HeatStepOutput {
	tOut, isWinter := ComputeOutdoorTemp(in.Tick, in.ClimRegime, in.WeatherShock)
	disrActive := isDisruptionActive(in.Disruption, in.Tick)

	if disrActive && (in.Disruption == 1 || in.Disruption == 9) {
		tOut -= 5.5 // D1_ColdSnap / D9_CompoundColdOutage drops outdoor temp
	}
	if disrActive && in.Disruption == 7 {
		tOut += 7.5 // D7_MildWinterDrop warms winter
	}

	plantCap, _, _, _ := CapacityParams(in.Capacity)
	effPlant := float64(plantCap)

	// Policy effects on generation capacity (unless placebo zero-label path)
	if !in.PlaceboZeroPath {
		if in.Pol4Active {
			effPlant *= 1.28 // POL_4 expands HeatPumps + PeakBoilers
		}
		if in.Pol7Active {
			effPlant *= 1.04 // POL_7 subsidy supports cooperative peak supply
		}
	}

	// Disruption effects on generation capacity
	if disrActive {
		switch in.Disruption {
		case 2: // D2_BoilerOutage
			effPlant *= 0.62
		case 5: // D5_PowerTariffSpike
			effPlant *= 0.82
		case 6: // D6_HeatPumpIcing
			effPlant *= 0.78
		case 9: // D9_CompoundColdOutage
			effPlant *= 0.68
		}
	}

	// Compute total cluster heat demand across 10 clusters
	cycTick := in.Tick % scenarios.CycleTicks
	if in.HeatRegime == 7 { // HEAT_7_SeasonalShift
		cycTick = (in.Tick + 15) % scenarios.CycleTicks
	}
	winterFactor := 0.28
	if cycTick < scenarios.WinterTicks {
		winterFactor = 1.0 + math.Max(0.0, (4.0-tOut)*0.045)
	}

	regimeScale := 1.0
	switch in.HeatRegime {
	case 0: // HEAT_0_LowSteady
		regimeScale = 0.72
	case 1: // HEAT_1_MedSteady
		regimeScale = 0.94
	case 2: // HEAT_2_MorningEveningPeak
		if cycTick%6 == 1 || cycTick%6 == 4 {
			regimeScale = 1.26
		}
	case 3: // HEAT_3_WinterPeak
		if cycTick < scenarios.WinterTicks {
			regimeScale = 1.32
		}
	case 4: // HEAT_4_ShortColdBurst
		if cycTick >= 35 && cycTick < 50 {
			regimeScale = 1.38
		}
	case 5: // HEAT_5_RightTailSpike
		if in.NoiseU > 0.78 {
			regimeScale = 1.45
		}
	case 6: // HEAT_6_WeekendPattern
		if cycTick%7 >= 5 {
			regimeScale = 1.18
		} else {
			regimeScale = 0.92
		}
	case 7: // HEAT_7_SeasonalShift
		regimeScale = 1.05
	case 8: // HEAT_8_OldClusterCorrelated
		regimeScale = 1.12
	}

	var totalDemand float64
	var totalLossCoeff float64
	coldClusters := 0
	for c := 0; c < registry.NumClusters; c++ {
		cScale := regimeScale
		if in.HeatRegime == 8 && c < 2 {
			cScale *= 1.38 // OldClusterCorrelated
		}
		if in.ClimRegime == 4 && c >= 8 {
			cScale *= 1.28 // NorthCorrelatedFreeze
		}
		// Insulation gap drives heat demand directly: retrofits lower future heat demand!
		oldNeed := 24.0 * (0.55 + 0.95*st.OldInsulationGap[c]) * winterFactor * cScale
		newNeed := 14.0 * (0.45 + 0.65*st.NewInsulationGap[c]) * winterFactor * cScale
		if !in.PlaceboZeroPath && (in.Policy == 2 || in.Policy == 8) {
			// POL_2 centralized old-block retrofit scheduling & pre-winter sealing trims OldBlocks peak demand
			scale := 0.91
			if in.Policy == 8 {
				scale = 0.93 // shared budget 0.78x
			}
			oldNeed *= scale
		}
		if !in.PlaceboZeroPath && in.Pol1Active && in.BufferLevel < (in.BufferCap*40)/100 {
			// POL_1 dynamic peak tariff dampens elastic demand when buffer is low,
			// but shifts deferred unmet heat to low-income blocks.
			oldNeed *= 0.86
			newNeed *= 0.90
		}
		// Stochastic daily fluctuation
		fluct := rng.MulNoFMA(0.14, in.NoiseU-0.5, 1.0)
		cDemand := (oldNeed + newNeed) * fluct
		totalDemand += cDemand

		// Pipe loss depends on outdoor temp and cluster pipe condition
		pipeCond := 0.065 + float64(c%4)*0.012
		if disrActive && (in.Disruption == 3 || in.Disruption == 9) && (c == 0 || c == 2) {
			pipeCond *= 2.15 // D3_PipeLeakCluster
		}
		if in.LeakShock > 0 && c == in.LeakShock%registry.NumClusters {
			pipeCond *= 1.35
		}
		totalLossCoeff += pipeCond / float64(registry.NumClusters)

		if st.OldHeatDeficit[c] > 4.0 {
			coldClusters++
		}
	}

	demandInt := int64(math.Round(totalDemand))
	if demandInt < 0 {
		demandInt = 0
	}

	// Pipe loss based on available heat and temperature gradient
	tempGrad := math.Max(0.2, (16.0-tOut)/24.0)
	maxGen := int64(math.Round(effPlant))
	availBeforeMod := in.BufferLevel + maxGen
	lossEst := int64(math.Round(float64(availBeforeMod) * totalLossCoeff * tempGrad * 0.45))
	if lossEst > availBeforeMod {
		lossEst = availBeforeMod
	}
	if lossEst < 0 {
		lossEst = 0
	}

	// Modulate generation so buffer never overflows bufferCap (exact conservation)
	neededTotal := demandInt + lossEst + (in.BufferCap - in.BufferLevel)
	genInt := maxGen
	if neededTotal < genInt {
		genInt = neededTotal
	}
	if genInt < 0 {
		genInt = 0
	}

	// Recompute available after modulated generation
	avail := in.BufferLevel + genInt
	if lossEst > avail {
		lossEst = avail
	}
	afterLoss := avail - lossEst

	delivered := demandInt
	if delivered > afterLoss {
		delivered = afterLoss
	}
	unmet := demandInt - delivered
	if !in.PlaceboZeroPath && in.Pol1Active && in.BufferLevel < (in.BufferCap*40)/100 {
		// Low-income blocks priced out by dynamic tariff count toward unmet/deferred heat
		unmet += demandInt / 14
	}

	newBuf := avail - lossEst - delivered
	// Internal substation/loop transfer (tracked separately, never added to gen/delivered)
	internalXfer := delivered / 5
	// Net peak load on district plant after buffer peak-shaving
	bufShave := in.BufferLevel / 4
	if bufShave > demandInt/6 {
		bufShave = demandInt / 6
	}
	netPeakDemand := demandInt - bufShave

	// Update per-cluster deficit state for next tick's allocation & cold wait tracking
	deficitRatio := 0.0
	if demandInt > 0 {
		deficitRatio = float64(demandInt-delivered) / float64(demandInt)
	}
	for c := 0; c < registry.NumClusters; c++ {
		if deficitRatio > 0.02 {
			st.OldHeatDeficit[c] = st.OldHeatDeficit[c]*0.6 + deficitRatio*40.0
			st.NewHeatDeficit[c] = st.NewHeatDeficit[c]*0.6 + deficitRatio*22.0
			st.ColdStreakTick[c]++
		} else {
			st.OldHeatDeficit[c] *= 0.45
			st.NewHeatDeficit[c] *= 0.45
			if st.ColdStreakTick[c] > 0 {
				st.ColdStreakTick[c]--
			}
		}
	}

	return HeatStepOutput{
		GeneratedHeat:    genInt,
		PipeLossHeat:     lossEst,
		DeliveredHeat:    delivered,
		UnmetHeat:        unmet,
		InternalTransfer: internalXfer,
		PeakDemand:       netPeakDemand,
		NewBufferLevel:   newBuf,
		OutdoorTemp:      tOut,
		IsWinter:         isWinter,
		ColdClusters:     coldClusters,
	}
}
