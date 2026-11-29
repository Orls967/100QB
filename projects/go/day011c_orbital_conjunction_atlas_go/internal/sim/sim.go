package sim

import (
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/maneuver"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

type ScenarioParams struct {
	ScNum       int
	ScenarioID  string
	EncProfile  int // 0..7
	WeatherReg  int // 0..4
	UncertLevel int // 0..3
	FuelBudget  int // 0..3
	CoordPolicy int // 0..3
	TrafficMix  int // 0..15
	Seed        uint64
}

type ScenarioResult struct {
	ScNum       int
	ScenarioID  string
	EncProfile  int
	WeatherReg  int
	UncertLevel int
	FuelBudget  int
	CoordPolicy int
	TrafficMix  int

	// General metrics (FP_SCALE = 10000)
	EncountersAboveThresh int
	MeanMissDistKmFp      int64
	AccumulatedRiskFp     int64
	ManeuversDone         int
	ManeuversDenied       int
	FuelUsedFp            int64
	ServiceConflicts      int
	PostCamRiskFp         int64
	CoordTimeFp           int64

	// 12 Ecosystem-specific metrics
	E0DecayPenaltyFp    int64
	E1EqEncounterFp     int64
	E2PolarCrossRiskFp  int64
	E3SsoManeuverRateFp int64
	E4PlaneCrossFreqFp  int64
	E5TransferRiskFp    int64
	E6MeoCoordCostFp    int64
	E7NavServiceAvailFp int64
	E8GeoSlotConflictFp int64
	E9DisposalCompFp    int64
	E10HeoRepeatEncFp   int64
	E11ServicingEffFp   int64

	// All-pairs audit
	ExpectedPairs     int
	ObservedPairs     int
	MissingPairs      int
	SelfPairs         int
	InteractionDigest uint64
}

type SimScratch struct {
	States [config.NumEntities]interaction.EntityState
	Bitmap interaction.PairBitmap
}

func SimulateScenario(
	params ScenarioParams,
	reg *registry.Registry,
	scratch *SimScratch,
	traceOut *[]interaction.InteractionEvent,
) ScenarioResult {

	if scratch == nil {
		scratch = &SimScratch{}
	}
	scratch.Bitmap.Reset()

	ep := &config.EncProfiles[params.EncProfile]
	zeroCtrl := ep.ZeroControl
	prng := rng.NewSplitMix64(params.Seed ^ (uint64(params.ScNum+1) * 0x9e3779b97f4a7c15))

	weatherUncert := [config.NumWeatherReg]int64{8000, 10000, 12500, 15500, 19000}
	weatherDrag := [config.NumWeatherReg]int64{7000, 10000, 14000, 19000, 25000}
	uncertLevels := [config.NumUncertLevels]int64{7000, 10000, 13500, 17500}
	fuelMults := [config.NumFuelBudgets]int64{5500, 9000, 12500, 16500}

	uncertMultFp := rng.FpMul(weatherUncert[params.WeatherReg], uncertLevels[params.UncertLevel])
	dragMultFp := weatherDrag[params.WeatherReg]
	fuelMult := fuelMults[params.FuelBudget]

	for i := 0; i < config.NumEntities; i++ {
		es := &reg.Entities[i]
		scratch.States[i] = interaction.EntityState{
			AltDriftFp:     0,
			UncertFp:       rng.FpMul(es.UncertFp, uncertMultFp),
			FuelRemFp:      rng.FpMul(es.FuelCapFp, fuelMult),
			RiskAccumFp:    0,
			ServiceAvailFp: config.FpScale,
			CoordScoreFp:   6000,
			ManeuversDone:  0,
			ManeuversDen:   0,
			TxCount:        0,
			RxCount:        0,
			StateDigest:    rng.FnvOffset ^ uint64(i),
		}
	}

	var eventID uint64 = 1
	digest := rng.FnvOffset

	encountersAbove := 0
	maneuversDone := 0
	maneuversDenied := 0
	serviceConflicts := 0
	var fuelUsedTotal int64
	var postCamRiskTotal int64
	var missDistSum int64
	var missSamples int64

	// 256-step orbital conjunction & CAM simulation; all 186,192 directed pairs partitioned across 0..255
	for t := 0; t < config.NumSteps; t++ {
		for pairIdx := t; pairIdx < config.DirectedPairs; pairIdx += config.NumSteps {
			from := pairIdx / (config.NumEntities - 1)
			rem := pairIdx % (config.NumEntities - 1)
			to := rem
			if rem >= from {
				to = rem + 1
			}
			interaction.ApplyScreening(
				eventID, params.ScenarioID, t, from, to,
				params.CoordPolicy, uncertMultFp, zeroCtrl,
				reg, &scratch.States, &scratch.Bitmap, &digest, traceOut,
			)
			eventID++
		}

		if zeroCtrl {
			continue
		}

		// Per-step encounter screening & CAM execution across sampled active orbital conjunctions
		activeChecks := 4 + (params.TrafficMix % 5)
		for k := 0; k < activeChecks; k++ {
			entIdx := (t*17 + k*37 + params.TrafficMix*13) % config.NumEntities
			st := &scratch.States[entIdx]
			es := &reg.Entities[entIdx]

			missKmFp := rng.FpClamp(25000-ep.BaseRiskFp*2+prng.NextFpRange(-3500, 3500), 500, 60000)
			missDistSum += missKmFp
			missSamples++

			threshFp := int64(12000 + params.UncertLevel*2000)
			if missKmFp < threshFp {
				encountersAbove++
				dvCost := int64(320 + (es.AltKm%400)/2)
				dec := maneuver.EvaluateManeuver(st.FuelRemFp, dvCost, es.PriorityFp, params.CoordPolicy, zeroCtrl)
				if dec.Executed {
					st.FuelRemFp -= dec.FuelUsedFp
					st.ManeuversDone++
					maneuversDone++
					fuelUsedTotal += dec.FuelUsedFp
					postCamRiskTotal += dec.PostCamRiskFp
					st.ServiceAvailFp = rng.FpClamp(st.ServiceAvailFp-dec.ServicePenaltyFp/8, 2000, config.FpScale)
					if dec.ServicePenaltyFp > 400 {
						serviceConflicts++
					}
				} else if dec.Denied {
					st.ManeuversDen++
					maneuversDenied++
					st.RiskAccumFp += 850
					postCamRiskTotal += dec.PostCamRiskFp
				}
			}
			// VLEO drag altitude decay
			if es.EcosystemID == 0 {
				st.AltDriftFp += rng.FpMul(dragMultFp, 45)
			}
		}
	}

	audit := scratch.Bitmap.FastAudit()

	var ecoRisk [config.NumEcosystems]int64
	var ecoMan [config.NumEcosystems]int
	var ecoAvail [config.NumEcosystems]int64
	var ecoFuel [config.NumEcosystems]int64
	var ecoDrift [config.NumEcosystems]int64
	var totalRisk int64
	for i := 0; i < config.NumEntities; i++ {
		e := reg.Entities[i].EcosystemID
		st := &scratch.States[i]
		ecoRisk[e] += st.RiskAccumFp
		ecoMan[e] += st.ManeuversDone
		ecoAvail[e] += st.ServiceAvailFp
		ecoFuel[e] += st.FuelRemFp
		ecoDrift[e] += st.AltDriftFp
		totalRisk += st.RiskAccumFp
	}

	meanMiss := int64(35000)
	if missSamples > 0 {
		meanMiss = missDistSum / missSamples
	}
	coordTimeFp := rng.FpClamp(int64(180000-params.CoordPolicy*28000+params.TrafficMix*2500), 20000, 300000)
	if zeroCtrl {
		meanMiss = 50000
		coordTimeFp = 0
	}

	// 12 Distinct Ecosystem-Specific Benchmarks
	e0Decay := rng.FpClamp(ecoDrift[0]/int64(config.EntitiesPerEco), 0, 50000)
	e1EqLoad := rng.FpClamp(ecoRisk[1]/int64(config.EntitiesPerEco)+int64(ecoMan[1]*150), 0, 50000)
	e2Polar := rng.FpClamp(ecoRisk[2]/int64(config.EntitiesPerEco)+int64(params.UncertLevel*400), 0, 50000)
	if zeroCtrl {
		e2Polar = 0
	}
	e3SsoRate := rng.FpDiv(int64(ecoMan[3])*config.FpScale, int64(config.EntitiesPerEco)*config.FpScale)
	e4PlaneCross := rng.FpClamp(ecoRisk[4]/int64(config.EntitiesPerEco)+int64(params.TrafficMix*120), 0, 50000)
	if zeroCtrl {
		e4PlaneCross = 0
	}
	e5Transfer := rng.FpClamp(ecoRisk[5]/int64(config.EntitiesPerEco)+int64(ep.RelVelScale/10), 0, 50000)
	if zeroCtrl {
		e5Transfer = 0
	}
	e6MeoCost := rng.FpClamp(coordTimeFp/20+int64(ecoMan[6]*250), 0, 50000)
	e7NavAvail := ecoAvail[7] / int64(config.EntitiesPerEco)
	e8GeoConflict := rng.FpClamp(ecoRisk[8]/int64(config.EntitiesPerEco)+int64((3-params.CoordPolicy)*350), 0, 50000)
	if zeroCtrl {
		e8GeoConflict = 0
	}
	e9Disposal := rng.FpClamp(7200+int64(params.FuelBudget*650)+int64(params.CoordPolicy*250)-ecoRisk[9]/400, 0, config.FpScale)
	e10HeoRepeat := rng.FpClamp(ecoRisk[10]/int64(config.EntitiesPerEco)+int64(params.WeatherReg*320), 0, 50000)
	if zeroCtrl {
		e10HeoRepeat = 0
	}
	e11Servicing := rng.FpClamp(ecoFuel[11]/int64(config.EntitiesPerEco)+int64(params.CoordPolicy*400), 0, 30000)

	return ScenarioResult{
		ScNum:                 params.ScNum,
		ScenarioID:            params.ScenarioID,
		EncProfile:            params.EncProfile,
		WeatherReg:            params.WeatherReg,
		UncertLevel:           params.UncertLevel,
		FuelBudget:            params.FuelBudget,
		CoordPolicy:           params.CoordPolicy,
		TrafficMix:            params.TrafficMix,
		EncountersAboveThresh: encountersAbove,
		MeanMissDistKmFp:      meanMiss,
		AccumulatedRiskFp:     totalRisk,
		ManeuversDone:         maneuversDone,
		ManeuversDenied:       maneuversDenied,
		FuelUsedFp:            fuelUsedTotal,
		ServiceConflicts:      serviceConflicts,
		PostCamRiskFp:         postCamRiskTotal,
		CoordTimeFp:           coordTimeFp,
		E0DecayPenaltyFp:      e0Decay,
		E1EqEncounterFp:       e1EqLoad,
		E2PolarCrossRiskFp:    e2Polar,
		E3SsoManeuverRateFp:   e3SsoRate,
		E4PlaneCrossFreqFp:    e4PlaneCross,
		E5TransferRiskFp:      e5Transfer,
		E6MeoCoordCostFp:      e6MeoCost,
		E7NavServiceAvailFp:   e7NavAvail,
		E8GeoSlotConflictFp:   e8GeoConflict,
		E9DisposalCompFp:      e9Disposal,
		E10HeoRepeatEncFp:     e10HeoRepeat,
		E11ServicingEffFp:     e11Servicing,
		ExpectedPairs:         audit.ExpectedPairs,
		ObservedPairs:         audit.ObservedPairs,
		MissingPairs:          audit.MissingPairs,
		SelfPairs:             audit.SelfPairs,
		InteractionDigest:     digest,
	}
}
