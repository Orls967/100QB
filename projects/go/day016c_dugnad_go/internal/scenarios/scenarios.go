package scenarios

import (
	"math"
	"sync"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/fatigue"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
)

const (
	MasterSeed    uint64 = 0x4455474E41443136 // "DUGNAD16"
	TotalScenarios       = 10 * 9 * 5 * 4 * 6 * 9 // 97,200
	SmallScenarios       = 540                    // 10 disruptions * 6 rules * 9 policies
)

// ScenarioParams unpacks one scenario ID in the 97,200 factorial grid.
type ScenarioParams struct {
	ScID       uint32
	DisIdx     uint8
	FatIdx     uint8
	ArrIdx     uint8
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
	arrIdx := uint8(x % 5)
	x /= 5
	fatIdx := uint8(x % 9)
	x /= 9
	disIdx := uint8(x % 10)
	return ScenarioParams{
		ScID:    scID,
		DisIdx:  disIdx,
		FatIdx:  fatIdx,
		ArrIdx:  arrIdx,
		CapIdx:  capIdx,
		RuleIdx: ruleIdx,
		PolIdx:  polIdx,
	}
}

// TaskLedger tracks synthetic emergency call tasks independently.
type TaskLedger struct {
	Opened         int64
	Completed      int64
	Rejected       int64
	Cancelled      int64
	QueuedEnd      int64
	MultiTeamTasks int64
}

// Residual returns Opened - (Completed + Rejected + Cancelled + QueuedEnd).
func (t TaskLedger) Residual() int64 {
	return t.Opened - (t.Completed + t.Rejected + t.Cancelled + t.QueuedEnd)
}

// ScenarioResult holds all audited outputs and metrics for one scenario.
type ScenarioResult struct {
	ScID               uint32
	DisCode            string
	FatCode            string
	ArrCode            string
	CapLevel           float64
	RuleCode           string
	PolCode            string
	ObservedPairs      int64
	MissingPairs       int64
	SelfPairs          int64
	TasksOpened        int64
	TasksCompleted     int64
	TasksRejected      int64
	TasksCancelled     int64
	TasksQueuedEnd     int64
	TaskResidual       int64
	MultiTeamTasks     int64
	VolMinTotal        int64
	VolMinAssigned     int64
	VolMinRest         int64
	VolMinIdle         int64
	VolMinUnavail      int64
	VolResidual        int64
	CompletionRatio    float64
	QueuedRatio        float64
	RejectedRatio      float64
	CancelledRatio     float64
	FatigueUnavailRat  float64
	AssignedMinRatio   float64
	RestMinRatio       float64
	ActivationMedTick  float64
	InterClusterShare  float64
	MultiTeamRatio     float64
	MeanFatigue        float64
	PairScoreIndex     float64
}

// RunOne executes a single scenario deterministically using a pre-allocated Workspace.
func RunOne(w *pairs.Workspace, reg *registry.Registry, p ScenarioParams, injectHoleIdx int) ScenarioResult {
	dis := dispatch.Disruptions[p.DisIdx]
	fatReg := fatigue.Regimes[p.FatIdx]
	arrReg := dispatch.ArrivalRegimes[p.ArrIdx]
	capScale := dispatch.CapacityLevels[p.CapIdx]
	pol := dispatch.Policies[p.PolIdx]
	polCode := pol.Code
	if p.IsPlacebo {
		pol = dispatch.Policies[0] // Identical parameters, PRNG stream & consumption order as POL_0
	}

	// CRN seed: shared across policies for the same environmental cell (Dis, Fat, Arr, Cap, Rule)
	envCellID := uint32(p.ScID / 9)
	seed := rng.DeriveScenarioSeed(MasterSeed^p.SeedOffset, envCellID)
	prng := rng.NewXoshiro256(seed)

	// Initialize entity fatigue & ecosystem state
	for i := 0; i < registry.NumEntities; i++ {
		w.EntFatigue[i] = dis.InitFatigue + 0.02*float64(i%5)
	}
	for e := 0; e < registry.NumEcosystems; e++ {
		w.EcoMarkov[e] = 0
		w.EcoQueued[e] = 0
	}

	var tLedger TaskLedger
	var vLedger fatigue.VolunteerLedger
	var totalLocalServed, totalCoordServed, totalInterServed int64
	var activationWeightedSum float64
	var activationSamples int64

	// 630-step simulation
	for step := 0; step < registry.NumSteps; step++ {
		inDis := dis.Duration > 0 && step >= dis.StartStep && step < dis.StartStep+dis.Duration

		for e := 0; e < registry.NumEcosystems; e++ {
			w.EcoLocalCap[e] = 0
			w.EcoCoordCap[e] = 0
			w.EcoInterCap[e] = 0
		}

		// 1. Evaluate shift & effective availability per entity
		for i := 0; i < registry.NumEntities; i++ {
			ent := &reg.Entities[i]
			onShift := fatigue.IsOnShift(step, ent.ShiftGroup, pol.StaggeredShift, pol.HandoverGapMult, inDis && dis.HandoverAbs)
			if onShift {
				w.EntOnShift[i] = 1
			} else {
				w.EntOnShift[i] = 0
			}
			effScale := capScale
			if inDis {
				effScale *= dis.EquipMult
				if ent.EcoID == 1 || ent.EcoID == 2 {
					effScale *= dis.WaterMult
				}
				if dis.HandoverAbs {
					effScale *= (1.0 - dis.ShiftCapDrop*pol.HandoverGapMult)
				}
			}
			avail, effCap := fatigue.ComputeEffectiveAvailability(w.EntFatigue[i], pol.FatigueCap, onShift, ent.BaseCap, effScale)
			if avail {
				w.EntEffCap[i] = int16(effCap)
				switch ent.Tier {
				case 0:
					w.EcoLocalCap[ent.EcoID] += int32(effCap)
				case 1:
					w.EcoCoordCap[ent.EcoID] += int32(effCap)
				default:
					w.EcoInterCap[ent.EcoID] += int32(effCap)
				}
			} else {
				w.EntEffCap[i] = 0
			}
		}

		// 2. Ecosystem arrivals & simultaneous dispatch
		var ecoAssignedFrac [registry.NumEcosystems]float64
		for e := 0; e < registry.NumEcosystems; e++ {
			eco := reg.Ecosystems[e]
			newCalls, baseAct, _, multiCalls := dispatch.ComputeCallArrivals(&prng, eco, arrReg, dis, step, &w.EcoMarkov[e])
			tLedger.Opened += int64(newCalls)
			tLedger.MultiTeamTasks += int64(multiCalls)

			callsDue := int(w.EcoQueued[e]) + newCalls
			sLoc, sCoord, sInter, rej, can, avgAct := dispatch.ResolveSimultaneousDispatch(
				callsDue,
				int(w.EcoLocalCap[e]),
				int(w.EcoCoordCap[e]),
				int(w.EcoInterCap[e]),
				pol,
				p.RuleIdx,
				dis,
				inDis,
				baseAct,
			)
			served := sLoc + sCoord + sInter
			tLedger.Completed += int64(served)
			tLedger.Rejected += int64(rej)
			tLedger.Cancelled += int64(can)
			totalLocalServed += int64(sLoc)
			totalCoordServed += int64(sCoord)
			totalInterServed += int64(sInter)
			if served > 0 {
				activationWeightedSum += avgAct * float64(served)
				activationSamples += int64(served)
			}

			remQueue := callsDue - served - rej - can
			if remQueue < 0 {
				remQueue = 0
			}
			w.EcoQueued[e] = int32(remQueue)

			totCap := w.EcoLocalCap[e] + w.EcoCoordCap[e] + w.EcoInterCap[e]
			if totCap > 0 {
				frac := float64(served) / float64(totCap)
				if frac > 1.0 {
					frac = 1.0
				}
				ecoAssignedFrac[e] = frac
			}
		}

		// 3. Independent volunteer-minute ledger & fatigue update
		for i := 0; i < registry.NumEntities; i++ {
			ent := &reg.Entities[i]
			vLedger.Total++
			onShift := w.EntOnShift[i] == 1
			avail := w.EntEffCap[i] > 0
			assigned := false

			if !onShift {
				vLedger.Rest++
			} else if !avail {
				vLedger.Unavailable++
			} else {
				loadFrac := ecoAssignedFrac[ent.EcoID]
				// Deterministic assignment check based on entity slot and load fraction
				slotThresh := float64((i%7)+1) / 8.0
				if loadFrac >= slotThresh*0.65 {
					vLedger.Assigned++
					assigned = true
				} else {
					vLedger.Idle++
				}
			}

			w.EntFatigue[i] = fatigue.UpdateFatigueAndRecovery(
				w.EntFatigue[i],
				assigned,
				onShift,
				fatReg,
				reg.Ecosystems[ent.EcoID].FatigueSens,
				ecoAssignedFrac[ent.EcoID],
				pol.RestBonusMult,
			)
		}
	}

	for e := 0; e < registry.NumEcosystems; e++ {
		tLedger.QueuedEnd += int64(w.EcoQueued[e])
	}

	// All-pairs bitmap evaluation (1,039,380 directed pairs)
	pairRes := pairs.EvaluateAllPairs(w, reg, p.ScID, pol, dis, injectHoleIdx)

	var fatSum float64
	for i := 0; i < registry.NumEntities; i++ {
		fatSum += w.EntFatigue[i]
	}

	totTasks := float64(tLedger.Opened)
	if totTasks < 1.0 {
		totTasks = 1.0
	}
	totVolMin := float64(vLedger.Total)
	totServed := float64(totalLocalServed + totalCoordServed + totalInterServed)
	if totServed < 1.0 {
		totServed = 1.0
	}
	actMed := 4.5
	if activationSamples > 0 {
		actMed = activationWeightedSum / float64(activationSamples)
	}

	return ScenarioResult{
		ScID:              p.ScID,
		DisCode:           dis.Code,
		FatCode:           fatReg.Code,
		ArrCode:           arrReg.Code,
		CapLevel:          capScale,
		RuleCode:          dispatch.RuleNames[p.RuleIdx],
		PolCode:           polCode,
		ObservedPairs:     pairRes.ObservedPairs,
		MissingPairs:      pairRes.MissingPairs,
		SelfPairs:         pairRes.SelfPairs,
		TasksOpened:       tLedger.Opened,
		TasksCompleted:    tLedger.Completed,
		TasksRejected:     tLedger.Rejected,
		TasksCancelled:    tLedger.Cancelled,
		TasksQueuedEnd:    tLedger.QueuedEnd,
		TaskResidual:      tLedger.Residual(),
		MultiTeamTasks:    tLedger.MultiTeamTasks,
		VolMinTotal:       vLedger.Total,
		VolMinAssigned:    vLedger.Assigned,
		VolMinRest:        vLedger.Rest,
		VolMinIdle:        vLedger.Idle,
		VolMinUnavail:     vLedger.Unavailable,
		VolResidual:       vLedger.Residual(),
		CompletionRatio:   float64(tLedger.Completed) / totTasks,
		QueuedRatio:       float64(tLedger.QueuedEnd) / totTasks,
		RejectedRatio:     float64(tLedger.Rejected) / totTasks,
		CancelledRatio:    float64(tLedger.Cancelled) / totTasks,
		FatigueUnavailRat: float64(vLedger.Unavailable) / totVolMin,
		AssignedMinRatio:  float64(vLedger.Assigned) / totVolMin,
		RestMinRatio:      float64(vLedger.Rest) / totVolMin,
		ActivationMedTick: actMed,
		InterClusterShare: float64(totalInterServed) / totServed,
		MultiTeamRatio:    float64(tLedger.MultiTeamTasks) / totTasks,
		MeanFatigue:       fatSum / float64(registry.NumEntities),
		PairScoreIndex:    pairRes.ScoreSum / float64(registry.DirectedPairs),
	}
}

// RunBatch executes a slice of scenarios across numWorkers goroutines with static partitioning
// and ordered merge by scenario index.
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
				fat := uint8((int(d) + int(r)) % 9)
				arr := uint8((int(d) + 2) % 5)
				capIdx := uint8((int(r) + 1) % 4)
				scID := (((((uint32(d)*9+uint32(fat))*5+uint32(arr))*4+uint32(capIdx))*6+uint32(r))*9 + uint32(p))
				out = append(out, ScenarioParams{
					ScID:    scID,
					DisIdx:  d,
					FatIdx:  fat,
					ArrIdx:  arr,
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
	EcoID           uint8
	EcoName         string
	MeanCallsOpened float64
	CompletionRatio float64
	MeanActivation  float64
	MeanFatigue     float64
}

// RunEcosystemBenchmarks computes distinct control benchmarks for all 30 ecosystems.
func RunEcosystemBenchmarks(reg *registry.Registry) [registry.NumEcosystems]EcoBenchmark {
	var out [registry.NumEcosystems]EcoBenchmark
	dis := dispatch.Disruptions[3] // CrossClusterBurst for rich signal
	arr := dispatch.ArrivalRegimes[2]
	fatReg := fatigue.Regimes[4]
	pol := dispatch.Policies[0]

	for e := 0; e < registry.NumEcosystems; e++ {
		eco := reg.Ecosystems[e]
		seed := rng.DeriveEntitySeed(MasterSeed, uint32(e))
		prng := rng.NewXoshiro256(seed)
		var markov uint8
		var opened, completed int64
		var actSum, fatSum float64
		f := dis.InitFatigue
		for step := 0; step < registry.NumSteps; step++ {
			calls, act, _, _ := dispatch.ComputeCallArrivals(&prng, eco, arr, dis, step, &markov)
			opened += int64(calls)
			capEco := int(float64(eco.EquipCapacity) * (1.0 - 0.3*f) * 2.5)
			if capEco < 1 {
				capEco = 1
			}
			served := calls
			if served > capEco {
				served = capEco
			}
			completed += int64(served)
			actSum += act
			assigned := served > 0
			f = fatigue.UpdateFatigueAndRecovery(f, assigned, step%3 != 0, fatReg, eco.FatigueSens, float64(served)/float64(capEco), pol.RestBonusMult)
			fatSum += f
		}
		comp := 0.0
		if opened > 0 {
			comp = float64(completed) / float64(opened)
		}
		out[e] = EcoBenchmark{
			EcoID:           eco.ID,
			EcoName:         eco.Name,
			MeanCallsOpened: float64(opened) / float64(registry.NumSteps),
			CompletionRatio: math.Round(comp*10000) / 10000,
			MeanActivation:  math.Round((actSum/float64(registry.NumSteps))*1000) / 1000,
			MeanFatigue:     math.Round((fatSum/float64(registry.NumSteps))*10000) / 10000,
		}
	}
	return out
}
