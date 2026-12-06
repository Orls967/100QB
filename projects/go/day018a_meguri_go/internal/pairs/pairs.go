package pairs

import (
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/registry"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

const (
	BitmapWords = (registry.NumEntities*registry.NumEntities + 63) / 64
)

// WorkerScratch holds pre-allocated per-worker buffers for zero-allocation all-pairs evaluation.
type WorkerScratch struct {
	Visited     [BitmapWords]uint64
	Elev        [registry.NumEntities]float64
	Sens        [registry.NumEntities]float64
	EcoID       [registry.NumEntities]int
	StockRatio  [registry.NumEntities]float64
}

// PairSummary holds the aggregate audit and interaction metrics for one scenario.
type PairSummary struct {
	ExpectedPairs int
	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
	ScoreSum      float64
	RouteCounts   [6]int
}

// NewWorkerScratch allocates a WorkerScratch once per worker.
func NewWorkerScratch(reg *registry.Registry) *WorkerScratch {
	ws := &WorkerScratch{}
	for i := 0; i < registry.NumEntities; i++ {
		ws.Elev[i] = reg.Entities[i].Elevation
		ws.Sens[i] = reg.Entities[i].Sensitivity
		ws.EcoID[i] = reg.Entities[i].EcosystemID
		if reg.Entities[i].BaseCapacity > 0 {
			ws.StockRatio[i] = float64(reg.Entities[i].InitialStock) / float64(reg.Entities[i].BaseCapacity)
		}
	}
	return ws
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i, j), i != j, for a scenario
// using pre-allocated worker scratch buffers (0 heap allocations).
// Implements SIM-14 core mechanism EvaluateAllPairs.
func EvaluateAllPairs(
	reg *registry.Registry,
	ws *WorkerScratch,
	scenarioID uint64,
	holeI int,
	holeJ int,
) PairSummary {
	clear(ws.Visited[:])

	var res PairSummary
	res.ExpectedPairs = registry.DirectedPairs
	scSalt := (scenarioID + 1) * 0x94d049bb133111eb

	for i := 0; i < registry.NumEntities; i++ {
		eiElev := ws.Elev[i]
		eiSens := ws.Sens[i]
		eiEco := ws.EcoID[i]
		eiStock := ws.StockRatio[i]
		ecoRow := &reg.EcoGraph[eiEco]
		iSalt := uint64(i+1) * 0x9e3779b97f4a7c15
		rowBase := i * registry.NumEntities

		for j := 0; j < registry.NumEntities; j++ {
			if i == j {
				continue
			}
			if i == holeI && j == holeJ {
				continue
			}

			idx := rowBase + j
			ws.Visited[idx>>6] |= uint64(1) << uint(idx&63)
			res.ObservedPairs++

			rel := ecoRow[ws.EcoID[j]]
			res.RouteCounts[rel]++

			// Deterministic hash (i, j, scenario)
			z := iSalt ^ (uint64(j+1) * 0xbf58476d1ce4e5b9) ^ scSalt
			z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
			z = (z ^ (z >> 27)) * 0x94d049bb133111eb
			z ^= z >> 31
			noise := float64(int64(z>>11)-4503599627370496) * (1.0 / 4503599627370496.0)

			// Attribute-dependent directional interaction
			slope := (eiElev - ws.Elev[j]) * 0.025
			stockDiff := eiStock - ws.StockRatio[j]
			relWeight := 0.15 + float64(rel)*0.12
			score := rng.MulNoFMA(eiSens*ws.Sens[j], relWeight+slope+stockDiff*0.2, noise*0.05)
			res.ScoreSum += score
		}
	}

	// Bitmap audit: verify zero missing_pairs and zero self_pairs
	for i := 0; i < registry.NumEntities; i++ {
		diagIdx := i*registry.NumEntities + i
		if (ws.Visited[diagIdx>>6] & (uint64(1) << uint(diagIdx&63))) != 0 {
			res.SelfPairs++
		}
		rowBase := i * registry.NumEntities
		for j := 0; j < registry.NumEntities; j++ {
			if i == j {
				continue
			}
			idx := rowBase + j
			if (ws.Visited[idx>>6] & (uint64(1) << uint(idx&63))) == 0 {
				res.MissingPairs++
			}
		}
	}

	return res
}
