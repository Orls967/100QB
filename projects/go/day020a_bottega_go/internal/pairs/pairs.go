package pairs

import (
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/mentoring"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/skills"
)

const bitmapWords = (registry.NumEntities*registry.NumEntities + 63) / 64

// WorkerScratch holds all preallocated buffers per worker so hot-loop allocations == 0.
type WorkerScratch struct {
	Visited     []uint64
	EcoID       []int
	SkillInit   []float64
	SeatCap     []float64
	MentorCap   []float64
	WageSignal  []float64
	ReferralW   []float64
	EcoGraph    [registry.NumEcosystems * registry.NumEcosystems]uint8
	Profiles    [registry.NumEcosystems]ecosystems.EcoProfile
	SeatStates  []seats.EcoSeatState
	MentorState []mentoring.MentorPoolState
	SkillStates []skills.SkillCohortState
	MentorAvail []float64
	UsedHours   []int
	CertNow     []int
}

// NewWorkerScratch allocates all per-worker buffers once before scenario execution.
func NewWorkerScratch(reg *registry.Registry) *WorkerScratch {
	ws := &WorkerScratch{
		Visited:     make([]uint64, bitmapWords),
		EcoID:       make([]int, registry.NumEntities),
		SkillInit:   make([]float64, registry.NumEntities),
		SeatCap:     make([]float64, registry.NumEntities),
		MentorCap:   make([]float64, registry.NumEntities),
		WageSignal:  make([]float64, registry.NumEntities),
		ReferralW:   make([]float64, registry.NumEntities),
		Profiles:    ecosystems.Profiles(reg),
		SeatStates:  make([]seats.EcoSeatState, registry.NumEcosystems),
		MentorState: make([]mentoring.MentorPoolState, registry.NumEcosystems),
		SkillStates: make([]skills.SkillCohortState, registry.NumEcosystems),
		MentorAvail: make([]float64, registry.NumEcosystems),
		UsedHours:   make([]int, registry.NumEcosystems),
		CertNow:     make([]int, registry.NumEcosystems),
	}
	for i := 0; i < registry.NumEntities; i++ {
		e := reg.Entities[i]
		ws.EcoID[i] = e.EcosystemID
		ws.SkillInit[i] = e.SkillInit
		ws.SeatCap[i] = e.SeatCap
		ws.MentorCap[i] = e.MentorCap
		ws.WageSignal[i] = e.WageSignal
		ws.ReferralW[i] = e.ReferralW
	}
	for k := 0; k < len(reg.EcoGraph); k++ {
		ws.EcoGraph[k] = uint8(reg.EcoGraph[k])
	}
	return ws
}

// PairAuditResult summarizes directed all-pairs evaluation and bitmap audit.
type PairAuditResult struct {
	ExpectedPairs int
	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
	RouteCounts   [6]int
	ScoreSum      float64
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i, j), i != j, with zero heap allocations.
// Pass holeI >= 0, holeJ >= 0 only for the negative-control hole selftest.
func EvaluateAllPairs(ws *WorkerScratch, scenarioID int, holeI, holeJ int) PairAuditResult {
	clear(ws.Visited)

	var res PairAuditResult
	res.ExpectedPairs = registry.DirectedPairs

	n := registry.NumEntities
	scU := uint64(scenarioID)
	ecoID := ws.EcoID
	skill := ws.SkillInit
	seatCap := ws.SeatCap
	mentorCap := ws.MentorCap
	wage := ws.WageSignal
	refW := ws.ReferralW
	graph := &ws.EcoGraph
	visited := ws.Visited

	edgeWeights := [6]float64{0.05, 1.00, 0.85, 0.90, 0.80, 0.40}

	var scoreSum float64
	var routeCounts [6]int
	observed := 0

	for i := 0; i < n; i++ {
		ei := ecoID[i]
		si := skill[i]
		wi := wage[i]
		mi := mentorCap[i]
		ri := refW[i]
		rowBase := i * n
		graphRow := ei * registry.NumEcosystems

		for j := 0; j < n; j++ {
			if i == j {
				continue
			}
			if i == holeI && j == holeJ {
				continue
			}
			idx := rowBase + j
			visited[idx>>6] |= 1 << (uint(idx) & 63)
			observed++

			ej := ecoID[j]
			kind := graph[graphRow+ej]
			routeCounts[kind]++

			noise := rng.PairNoise(uint64(i), uint64(j), scU)
			attrTerm := (si*wage[j] + wi*skill[j]) * 0.5 + (seatCap[j]/(mi+1.0))*0.15 + (ri-refW[j])*0.10
			scoreSum += edgeWeights[kind]*attrTerm + 0.02*noise
		}
	}

	// Bitmap verification: count missing off-diagonal pairs and self-pairs
	missing := 0
	selfPairs := 0
	for i := 0; i < n; i++ {
		rowBase := i * n
		diagIdx := rowBase + i
		if (visited[diagIdx>>6] & (1 << (uint(diagIdx) & 63))) != 0 {
			selfPairs++
		}
		for j := 0; j < n; j++ {
			if i == j {
				continue
			}
			idx := rowBase + j
			if (visited[idx>>6] & (1 << (uint(idx) & 63))) == 0 {
				missing++
			}
		}
	}

	res.ObservedPairs = observed
	res.MissingPairs = missing
	res.SelfPairs = selfPairs
	res.RouteCounts = routeCounts
	res.ScoreSum = scoreSum
	return res
}
