package pairs

import (
	"math"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
)

// PairAuditResult holds all-pairs audit counts and attribute sensitivity diagnostics.
type PairAuditResult struct {
	PairsEvaluated    int64
	SelfPairs         int64
	MissingPairs      int64
	NoRoutePairs      int64
	BitmapWords       int
	HoleDetected      bool
	AttrSensitivity   float64
	PairNoiseStd      float64
	PairChecksumFNV1a uint64
}

// PairWorkspace holds pre-allocated buffers so EvaluateAllPairs executes with 0 heap allocations.
type PairWorkspace struct {
	Bitmap []uint64
}

// NewPairWorkspace allocates the bitset for 1,039,380 directed pairs (16,241 uint64 words).
func NewPairWorkspace() *PairWorkspace {
	words := (registry.TotalPairs + 63) / 64
	return &PairWorkspace{
		Bitmap: make([]uint64, words),
	}
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i != j) for a scenario.
// Pairs with RouteNone are still evaluated with no_process_route (not skipped).
// When injectHole is true, directed pair (holeI, holeJ) is skipped to verify hole detection.
func EvaluateAllPairs(
	ws *PairWorkspace,
	reg *registry.Registry,
	scenarioID int,
	injectHole bool,
	holeI int,
	holeJ int,
) PairAuditResult {
	for w := range ws.Bitmap {
		ws.Bitmap[w] = 0
	}

	n := registry.TotalEntities
	var evaluated int64
	var selfPairs int64
	var noRoute int64
	var sumAttr float64
	var sumNoise float64
	var sumNoiseSq float64
	checksum := rng.FNVOffset64

	for i := 0; i < n; i++ {
		ei := &reg.Entities[i]
		rowOff := i * n
		for j := 0; j < n; j++ {
			if i == j {
				continue
			}
			if injectHole && i == holeI && j == holeJ {
				continue
			}
			ej := &reg.Entities[j]
			route := reg.Routes[rowOff+j]
			if route == registry.RouteNone {
				noRoute++
			}

			// Directed pair index in [0, 1,039,380).
			pIdx := i*(n-1) + j
			if j > i {
				pIdx--
			}
			ws.Bitmap[pIdx>>6] |= uint64(1) << uint(pIdx&63)
			evaluated++

			// Attribute-dependent coupling + deterministic hash(i, j, scenario) noise.
			noise := rng.PairNoise(i, j, scenarioID)
			attrScore := (ei.DensityWeight*0.6 + ej.DensityWeight*0.4) * (1.0 / (1.0 + 0.25*ei.LaneWidth)) * (1.0 + 0.08*float64(route))
			if i == 0 && j < 64 {
				sumAttr += attrScore
				sumNoise += noise
				sumNoiseSq += noise * noise
			}

			q := uint64(math.Round((attrScore + 0.05*noise) * 10000.0))
			checksum ^= q ^ uint64(route)
			checksum *= rng.FNVPrime64
		}
	}

	// Verify bitmap completeness against TotalPairs.
	var missing int64
	fullWords := registry.TotalPairs / 64
	for w := 0; w < fullWords; w++ {
		if ws.Bitmap[w] != ^uint64(0) {
			word := ws.Bitmap[w]
			for b := 0; b < 64; b++ {
				if (word & (uint64(1) << uint(b))) == 0 {
					missing++
				}
			}
		}
	}
	rem := registry.TotalPairs % 64
	if rem > 0 {
		last := ws.Bitmap[fullWords]
		for b := 0; b < rem; b++ {
			if (last & (uint64(1) << uint(b))) == 0 {
				missing++
			}
		}
	}

	meanN := sumNoise / 63.0
	varN := sumNoiseSq/63.0 - meanN*meanN
	if varN < 0 {
		varN = 0
	}

	return PairAuditResult{
		PairsEvaluated:    evaluated,
		SelfPairs:         selfPairs,
		MissingPairs:      missing,
		NoRoutePairs:      noRoute,
		BitmapWords:       len(ws.Bitmap),
		HoleDetected:      missing > 0,
		AttrSensitivity:   sumAttr / 63.0,
		PairNoiseStd:      math.Sqrt(varN),
		PairChecksumFNV1a: checksum,
	}
}
