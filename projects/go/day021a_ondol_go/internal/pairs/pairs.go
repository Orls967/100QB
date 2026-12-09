package pairs

import (
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
)

const (
	BitmapWords = (registry.NumEntities*registry.NumEntities + 63) / 64 // 16257
)

// WorkerScratch holds pre-allocated buffers per worker goroutine (loop_allocs == 0).
type WorkerScratch struct {
	Bitmap      []uint64
	RouteCounts [6]int64
}

// NewWorkerScratch allocates all hot-loop buffers once per worker.
func NewWorkerScratch() *WorkerScratch {
	return &WorkerScratch{
		Bitmap: make([]uint64, BitmapWords),
	}
}

// PairAuditResult holds the exact bitmap-verified all-pairs audit and aggregate interaction score.
type PairAuditResult struct {
	ExpectedPairs     int64
	ObservedPairs     int64
	MissingPairs      int64
	SelfPairs         int64
	ThermalRouteCount int64
	RetrofitRouteCnt  int64
	NoRouteCount      int64
	CouplingScore     float64
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i != j) for one scenario.
// If holeI >= 0 && holeJ >= 0, that single directed pair is intentionally skipped to test bitmap hole detection.
func EvaluateAllPairs(
	reg *registry.Registry,
	ws *WorkerScratch,
	scenarioID uint64,
	insulFactor float64,
	holeI int,
	holeJ int,
) PairAuditResult {
	clear(ws.Bitmap)
	for k := range ws.RouteCounts {
		ws.RouteCounts[k] = 0
	}

	n := registry.NumEntities
	entLoss := reg.EntLoss
	entCap := reg.EntCap
	routeMat := reg.RouteMatrix
	bm := ws.Bitmap

	var observed int64
	var scoreAccum float64

	scMix := (scenarioID + 1) * 0x94d049bb133111eb

	for i := 0; i < n; i++ {
		iBase := i * n
		iMix := (uint64(i)+1)*0x9e3779b97f4a7c15 ^ scMix
		li := entLoss[i]
		ci := entCap[i]

		for j := 0; j < n; j++ {
			if i == j {
				continue
			}
			if i == holeI && j == holeJ {
				continue
			}

			idx := iBase + j
			bm[idx>>6] |= 1 << (uint(idx) & 63)
			observed++

			rk := routeMat[idx]
			ws.RouteCounts[rk]++

			// Deterministic hash noise (i, j, scenario)
			z := (iMix ^ (uint64(j)+1)*0xbf58476d1ce4e5b9) + 0x9e3779b97f4a7c15
			z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
			z = (z ^ (z >> 27)) * 0x94d049bb133111eb
			h := z ^ (z >> 31)
			noise := float64(h>>11)*(1.0/9007199254740992.0)*2.0 - 1.0

			// Attribute-dependent directed interaction score
			attrDiff := (ci - entCap[j]) * 0.001
			lossTerm := (li + entLoss[j]) * insulFactor
			if rk == uint8(registry.RouteNone) {
				// Pairs without a process route are still evaluated with explicit no_process_route reason
				scoreAccum += (attrDiff*0.05 + noise*0.02)
			} else {
				scoreAccum += (attrDiff + lossTerm*0.15 + noise*0.1)
			}
		}
	}

	// Fold one FMA-protected accumulation outside the inner-most hot path to keep MulNoFMA active
	scoreAccum = rng.MulNoFMA(scoreAccum, 1e-6, insulFactor*0.01)

	// Audit bitmap for missing_pairs and self_pairs
	var missing int64
	var selfPairs int64
	for i := 0; i < n; i++ {
		iBase := i * n
		diagIdx := iBase + i
		if (bm[diagIdx>>6] & (1 << (uint(diagIdx) & 63))) != 0 {
			selfPairs++
		}
		for j := 0; j < n; j++ {
			if i == j {
				continue
			}
			idx := iBase + j
			if (bm[idx>>6] & (1 << (uint(idx) & 63))) == 0 {
				missing++
			}
		}
	}

	return PairAuditResult{
		ExpectedPairs:     registry.DirectedPairs,
		ObservedPairs:     observed,
		MissingPairs:      missing,
		SelfPairs:         selfPairs,
		ThermalRouteCount: ws.RouteCounts[registry.RouteThermalLoop],
		RetrofitRouteCnt:  ws.RouteCounts[registry.RouteRetrofitQueue],
		NoRouteCount:      ws.RouteCounts[registry.RouteNone],
		CouplingScore:     scoreAccum,
	}
}
