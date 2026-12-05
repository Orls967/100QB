package scenarios

import (
	"math"
	"sort"
	"sync"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/corrosion"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/resource"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
)

const (
	MasterSeed     uint64 = 0x4859445249413136 // "HYDRIA16"
	TotalScenarios        = 10 * 9 * 5 * 4 * 6 * 9 // 97,200
	SmallScenarios        = 540                    // 10 disruptions * 6 rules * 9 policies
)

// ScenarioParams unpacks one scenario ID in the 97,200 factorial grid.
type ScenarioParams struct {
	ScID       uint32
	DisIdx     uint8
	TidIdx     uint8
	WavIdx     uint8
	CapIdx     uint8
	RuleIdx    uint8
	PolIdx     uint8
	SeedOffset uint64
	IsPlacebo  bool
}

// DecodeScenarioParams decodes a scenario index 0..97199 into factorial levels.
func DecodeScenarioParams(scID uint32) ScenarioParams {
	x := scID
	polIdx := uint8(x % 9)
	x /= 9
	ruleIdx := uint8(x % 6)
	x /= 6
	capIdx := uint8(x % 4)
	x /= 4
	wavIdx := uint8(x % 5)
	x /= 5
	tidIdx := uint8(x % 9)
	x /= 9
	disIdx := uint8(x % 10)
	return ScenarioParams{
		ScID:    scID,
		DisIdx:  disIdx,
		TidIdx:  tidIdx,
		WavIdx:  wavIdx,
		CapIdx:  capIdx,
		RuleIdx: ruleIdx,
		PolIdx:  polIdx,
	}
}

// ScenarioResult holds all audited outputs and metrics for one scenario.
type ScenarioResult struct {
	ScID               uint32
	DisCode            string
	TidCode            string
	WavCode            string
	CapLevel           float64
	RuleCode           string
	PolCode            string
	ObservedPairs      int64
	MissingPairs       int64
	SelfPairs          int64
	CapturedEnergy     int64
	InitialBuffer      int64
	ExportedEnergy     int64
	CurtailedEnergy    int64
	ConvLossEnergy     int64
	EndingBuffer       int64
	EnergyResidual     int64
	PlannedMaint       int64
	CompletedMaint     int64
	DeferredMaint      int64
	AbortedMaint       int64
	MaintResidual      int64
	NetExportEnergy    float64
	CurtailedUnit      float64
	ConvLossUnit       float64
	ForcedOutageTicks  float64
	CorrosionPoints    float64
	GridRampP95        float64
	BufferShortfall    float64
	AvailabilityRatio  float64
	RampViolations     float64
	PairScoreIndex     float64
}

// RunOne executes a single scenario deterministically using a pre-allocated Workspace.
func RunOne(w *pairs.Workspace, reg *registry.Registry, p ScenarioParams, injectHoleIdx int) ScenarioResult {
	dis := resource.Disruptions[p.DisIdx]
	tid := resource.TidalRegimes[p.TidIdx]
	wav := resource.WaveRegimes[p.WavIdx]
	capMult := model.CapacityLevels[p.CapIdx]
	pol := model.Policies[p.PolIdx]
	polCode := pol.Code
	if p.IsPlacebo {
		pol = model.Policies[0]
	}

	envCellID := uint32(p.ScID / 9)
	seed := rng.DeriveScenarioSeed(MasterSeed^p.SeedOffset, envCellID)
	prng := rng.NewXoshiro256(seed)

	var eLedger model.EnergyLedger
	var mLedger corrosion.MaintLedger

	initBufPerEco := int64(10)
	for e := 0; e < registry.NumEcosystems; e++ {
		w.EcoCorr[e] = 8.0 + 0.8*float64(e%5)
		w.EcoAvail[e] = 0.96
		w.EcoBufSoC[e] = initBufPerEco
		w.EcoPrevExp[e] = 12
		w.EcoWaveClust[e] = false
		w.EcoInMaint[e] = 0
		eLedger.InitialBuffer += initBufPerEco
	}

	var forcedOutageTotal, availSum, shortfallTotal, rampViolTotal float64
	var rampHistory [registry.NumSteps]float64
	corrThresh := 28.0

	for step := 0; step < registry.NumSteps; step++ {
		inDis := dis.Duration > 0 && step >= dis.StartStep && step < dis.StartStep+dis.Duration
		corrAccel := 1.0
		gateMult := 1.0
		cableMult := 1.0
		exportMult := 1.0
		if inDis {
			corrAccel = dis.CorrAccelMult
			gateMult = 1.0 - dis.GateJamFrac
			cableMult = dis.CableCapMult
			exportMult = dis.ExportCapMult
		}

		var stepRampMax float64
		var stepAvailSum float64
		maintBudget := int(math.Round(10.0 * pol.MaintCapLimitFrac))
		maintUsed := 0

		for e := 0; e < registry.NumEcosystems; e++ {
			eco := reg.Ecosystems[e]
			tidalIn, waveIn, isLowTide := resource.ComputeTidalAndWaveInput(
				&prng, step, tid, wav, dis, inDis, eco.TidalWeight, eco.WaveWeight, &w.EcoWaveClust[e],
			)

			newC, av, fOut, inM := corrosion.AdvanceCorrosionAndMaintenance(
				w.EcoCorr[e], eco.CorrosionRate, corrAccel, waveIn/12.0, corrThresh, isLowTide,
				pol.LowTideMaint, pol.TargetedInspect, pol.AdaptivePredict, maintUsed < maintBudget, &mLedger,
			)
			if inM {
				maintUsed++
				w.EcoInMaint[e] = 1
			} else {
				w.EcoInMaint[e] = 0
			}
			w.EcoCorr[e] = newC
			w.EcoAvail[e] = av
			forcedOutageTotal += float64(fOut)
			stepAvailSum += av

			rawEnergy := int64(math.Round((tidalIn*gateMult + waveIn) * av))
			eLedger.Captured += rawEnergy

			convCap := int64(math.Round(float64(eco.ConverterCap) * capMult))
			cabCap := int64(math.Round(float64(eco.CableCap) * capMult * cableMult))
			bufCap := int64(math.Round(float64(eco.BufferCap) * capMult))
			expCap := int64(math.Round(24.0 * capMult * exportMult))

			newBuf, expNow, curtNow, lossNow, shortNow, rDelta, rViol := model.DispatchEnergyThroughBufferAndGrid(
				rawEnergy, w.EcoBufSoC[e], bufCap, convCap, cabCap, expCap, w.EcoPrevExp[e], eco.LossRate, pol, p.RuleIdx,
			)
			w.EcoBufSoC[e] = newBuf
			w.EcoPrevExp[e] = expNow
			eLedger.Exported += expNow
			eLedger.Curtailed += curtNow
			eLedger.ConvLoss += lossNow
			shortfallTotal += float64(shortNow)
			rampViolTotal += float64(rViol)
			if rDelta > stepRampMax {
				stepRampMax = rDelta
			}
		}
		availSum += stepAvailSum / float64(registry.NumEcosystems)
		rampHistory[step] = stepRampMax
	}

	var corrFinalSum float64
	for e := 0; e < registry.NumEcosystems; e++ {
		eLedger.EndingBuffer += w.EcoBufSoC[e]
		corrFinalSum += w.EcoCorr[e]
	}

	for i := 0; i < registry.NumEntities; i++ {
		eID := reg.Entities[i].EcoID
		w.EntCorr[i] = w.EcoCorr[eID] * reg.Entities[i].CorrSens
		w.EntAvail[i] = w.EcoAvail[eID]
		w.EntInMaint[i] = w.EcoInMaint[eID]
	}
	pairRes := pairs.EvaluateAllPairs(w, reg, p.ScID, pol, dis, injectHoleIdx)

	sort.Float64s(rampHistory[:])
	p95Idx := (95 * (registry.NumSteps - 1)) / 100

	return ScenarioResult{
		ScID:              p.ScID,
		DisCode:           dis.Code,
		TidCode:           tid.Code,
		WavCode:           wav.Code,
		CapLevel:          capMult,
		RuleCode:          model.RuleNames[p.RuleIdx],
		PolCode:           polCode,
		ObservedPairs:     pairRes.ObservedPairs,
		MissingPairs:      pairRes.MissingPairs,
		SelfPairs:         pairRes.SelfPairs,
		CapturedEnergy:    eLedger.Captured,
		InitialBuffer:     eLedger.InitialBuffer,
		ExportedEnergy:    eLedger.Exported,
		CurtailedEnergy:   eLedger.Curtailed,
		ConvLossEnergy:    eLedger.ConvLoss,
		EndingBuffer:      eLedger.EndingBuffer,
		EnergyResidual:    eLedger.Residual(),
		PlannedMaint:      mLedger.Planned,
		CompletedMaint:    mLedger.Completed,
		DeferredMaint:     mLedger.Deferred,
		AbortedMaint:      mLedger.Aborted,
		MaintResidual:     mLedger.Residual(),
		NetExportEnergy:   float64(eLedger.Exported),
		CurtailedUnit:     float64(eLedger.Curtailed),
		ConvLossUnit:      float64(eLedger.ConvLoss),
		ForcedOutageTicks: forcedOutageTotal / float64(registry.NumEcosystems),
		CorrosionPoints:   corrFinalSum / float64(registry.NumEcosystems),
		GridRampP95:       rampHistory[p95Idx],
		BufferShortfall:   shortfallTotal,
		AvailabilityRatio: availSum / float64(registry.NumSteps),
		RampViolations:    rampViolTotal,
		PairScoreIndex:    pairRes.ScoreSum / float64(registry.DirectedPairs),
	}
}

// RunBatch executes scenarios across numWorkers goroutines with static partitioning and ordered merge.
func RunBatch(reg *registry.Registry, params []ScenarioParams, numWorkers int) []ScenarioResult {
	if numWorkers < 1 {
		numWorkers = 1
	}
	n := len(params)
	results := make([]ScenarioResult, n)
	if n == 0 {
		return results
	}
	if numWorkers > n {
		numWorkers = n
	}
	var wg sync.WaitGroup
	chunk := (n + numWorkers - 1) / numWorkers
	for wID := 0; wID < numWorkers; wID++ {
		start := wID * chunk
		end := start + chunk
		if end > n {
			end = n
		}
		if start >= end {
			continue
		}
		wg.Add(1)
		go func(s, e int) {
			defer wg.Done()
			ws := &pairs.Workspace{}
			for idx := s; idx < e; idx++ {
				results[idx] = RunOne(ws, reg, params[idx], -1)
			}
		}(start, end)
	}
	wg.Wait()
	return results
}

// BuildFullGrid returns all 97,200 ScenarioParams in canonical order.
func BuildFullGrid() []ScenarioParams {
	out := make([]ScenarioParams, TotalScenarios)
	for i := 0; i < TotalScenarios; i++ {
		out[i] = DecodeScenarioParams(uint32(i))
	}
	return out
}

// BuildSmallGrid returns 540 representative ScenarioParams (10 disruptions * 6 rules * 9 policies).
func BuildSmallGrid() []ScenarioParams {
	out := make([]ScenarioParams, 0, SmallScenarios)
	for d := uint8(0); d < 10; d++ {
		for r := uint8(0); r < 6; r++ {
			for p := uint8(0); p < 9; p++ {
				tid := uint8((int(d) + int(r)) % 9)
				wav := uint8((int(d) + 2) % 5)
				capIdx := uint8((int(r) + 1) % 4)
				scID := (((((uint32(d)*9+uint32(tid))*5+uint32(wav))*4+uint32(capIdx))*6+uint32(r))*9 + uint32(p))
				out = append(out, ScenarioParams{
					ScID:    scID,
					DisIdx:  d,
					TidIdx:  tid,
					WavIdx:  wav,
					CapIdx:  capIdx,
					RuleIdx: r,
					PolIdx:  p,
				})
			}
		}
	}
	return out
}

// EcoBenchmark holds control benchmark results for one of the 30 ecosystems.
type EcoBenchmark struct {
	EcoID          uint8
	EcoName        string
	ExportedEnergy int64
	MeanAvail      float64
	FinalCorrosion float64
}

// RunEcosystemBenchmarks computes distinct control benchmarks for all 30 ecosystems.
func RunEcosystemBenchmarks(reg *registry.Registry) [registry.NumEcosystems]EcoBenchmark {
	var out [registry.NumEcosystems]EcoBenchmark
	dis := resource.Disruptions[7]
	tid := resource.TidalRegimes[0]
	wav := resource.WaveRegimes[2]
	pol := model.Policies[0]

	for e := 0; e < registry.NumEcosystems; e++ {
		eco := reg.Ecosystems[e]
		seed := rng.DeriveEntitySeed(MasterSeed, uint32(e))
		prng := rng.NewXoshiro256(seed)
		var waveClust bool
		var mL corrosion.MaintLedger
		corr := 8.0 + float64(e%5)
		buf := int64(10)
		prevExp := int64(12)
		var expTot int64
		var avSum float64
		for step := 0; step < registry.NumSteps; step++ {
			tIn, wIn, lowT := resource.ComputeTidalAndWaveInput(&prng, step, tid, wav, dis, 60 <= step && step < 340, eco.TidalWeight, eco.WaveWeight, &waveClust)
			newC, av, _, _ := corrosion.AdvanceCorrosionAndMaintenance(corr, eco.CorrosionRate, 1.4, wIn/12.0, 28.0, lowT, false, false, false, true, &mL)
			corr = newC
			avSum += av
			raw := int64(math.Round((tIn + wIn) * av))
			nb, expN, _, _, _, _, _ := model.DispatchEnergyThroughBufferAndGrid(raw, buf, int64(eco.BufferCap), int64(eco.ConverterCap), int64(eco.CableCap), 24, prevExp, eco.LossRate, pol, 0)
			buf = nb
			prevExp = expN
			expTot += expN
		}
		out[e] = EcoBenchmark{
			EcoID:          eco.ID,
			EcoName:        eco.Name,
			ExportedEnergy: expTot,
			MeanAvail:      math.Round((avSum/float64(registry.NumSteps))*10000) / 10000,
			FinalCorrosion: math.Round(corr*1000) / 1000,
		}
	}
	return out
}
