// Package pairs evaluates all 1,039,380 directed entity pairs (i,j), i != j,
// per scenario using a pre-allocated 1020x1020 bitmap (loop_allocs == 0).
package pairs

import (
	"day017c_tatara_go/internal/registry"
	"math"
	"math/bits"
)

const (
	ExpectedPairs = registry.NumEntities * (registry.NumEntities - 1) // 1,039,380
	BitmapBits    = registry.NumEntities * registry.NumEntities       // 1,040,400
	BitmapWords   = (BitmapBits + 63) / 64                            // 16,257
)

const (
	ReasonTailingsTransfer  = 0
	ReasonSeepagePath       = 1
	ReasonTreatmentCapacity = 2
	ReasonClosureDependency = 3
	ReasonAssuranceMilestone = 4
	ReasonNoProcessRoute    = 5
)

type PairBitmap struct {
	words [BitmapWords]uint64
}

func (b *PairBitmap) Clear() {
	for i := range b.words {
		b.words[i] = 0
	}
}

func (b *PairBitmap) Set(i, j int) {
	bit := i*registry.NumEntities + j
	b.words[bit>>6] |= uint64(1) << (bit & 63)
}

func (b *PairBitmap) Audit() (missing int, selfPairs int) {
	setTotal := 0
	for _, w := range b.words {
		setTotal += bits.OnesCount64(w)
	}
	for i := 0; i < registry.NumEntities; i++ {
		bit := i*registry.NumEntities + i
		if (b.words[bit>>6] & (uint64(1) << (bit & 63))) != 0 {
			selfPairs++
		}
	}
	nonDiag := setTotal - selfPairs
	if ExpectedPairs > nonDiag {
		missing = ExpectedPairs - nonDiag
	}
	return missing, selfPairs
}

type FlatOpGraph struct {
	Reason [registry.NumClusters * registry.NumClusters]uint8
	Weight [registry.NumClusters * registry.NumClusters]float64
}

func NewFlatOpGraph(clusters []registry.ClusterGraph) FlatOpGraph {
	var fg FlatOpGraph
	for ci, cl := range clusters {
		for cj := 0; cj < registry.NumClusters; cj++ {
			idx := ci*registry.NumClusters + cj
			d := float64(cl.PathDistance[cj])
			if d < 1.0 {
				d = 1.0
			}
			if cl.ProcessConnected[cj] {
				fg.Weight[idx] = 1.0 / d
			} else {
				fg.Weight[idx] = 0.04 / d
			}
			switch {
			case ci == cj:
				fg.Reason[idx] = ReasonTailingsTransfer
			case cl.DrainageConnected[cj]:
				fg.Reason[idx] = ReasonSeepagePath
			case cl.ProcessConnected[cj] && ci%2 == 0:
				fg.Reason[idx] = ReasonClosureDependency
			case cl.ProcessConnected[cj]:
				fg.Reason[idx] = ReasonAssuranceMilestone
			default:
				fg.Reason[idx] = ReasonNoProcessRoute
			}
		}
	}
	return fg
}

type PairEntityArrays struct {
	Cluster     [registry.NumEntities]uint8
	TailRatio   [registry.NumEntities]float64
	StageRatio  [registry.NumEntities]float64
	SeepRatio   [registry.NumEntities]float64
}

type PairAuditResult struct {
	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
	MeanPairFlux  float64
	ReasonCounts  [6]uint64
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i,j), i != j,
// using both entities' attributes, explicit operational graph, and deterministic hash noise.
func EvaluateAllPairs(
	pairSeed uint32,
	st *PairEntityArrays,
	fg *FlatOpGraph,
	bitmap *PairBitmap,
	holeI, holeJ int,
) PairAuditResult {
	bitmap.Clear()
	observed := 0
	fluxSum := 0.0
	var reasons [6]uint64

	const inv2Pow53 = 1.0 / 9007199254740992.0
	seedTerm := uint64(pairSeed) * 0x94d049bb133111eb
	for i := 0; i < registry.NumEntities; i++ {
		ci := int(st.Cluster[i])
		trI := st.TailRatio[i]
		srI := st.StageRatio[i]
		spI := st.SeepRatio[i]
		row := ci * registry.NumClusters
		iTerm := (uint64(i) * 0x9e3779b97f4a7c15) ^ seedTerm

		for j := 0; j < registry.NumEntities; j++ {
			if i == j {
				continue
			}
			if holeI >= 0 && i == holeI && j == holeJ {
				continue
			}

			bitmap.Set(i, j)
			observed++

			cj := int(st.Cluster[j])
			tidx := row + cj
			w := fg.Weight[tidx]
			reasons[fg.Reason[tidx]]++

			x := iTerm ^ (uint64(j) * 0xbf58476d1ce4e5b9)
			x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9
			x = (x ^ (x >> 27)) * 0x94d049bb133111eb
			h := (x ^ (x >> 31)) >> 11
			noise := float64(int64(h)-(1<<52)) * inv2Pow53

			trJ := st.TailRatio[j]
			srJ := st.StageRatio[j]
			spJ := st.SeepRatio[j]

			val := ((trI*0.38+trJ*0.24)*(srI+srJ)*0.5 - math.Abs(spI-spJ)*0.12 + 0.08*noise) * w
			fluxSum += val
		}
	}

	missing, selfPairs := bitmap.Audit()
	meanFlux := 0.0
	if observed > 0 {
		meanFlux = fluxSum / float64(observed)
	}
	return PairAuditResult{
		ObservedPairs: observed,
		MissingPairs:  missing,
		SelfPairs:     selfPairs,
		MeanPairFlux:  meanFlux,
		ReasonCounts:  reasons,
	}
}
