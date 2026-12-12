package metrics

import "day024b_jeong_fdr/internal/procedures"

// Counts holds (R, V, FDP, Power) for one procedure on a single replication.
type Counts struct {
	R     int
	V     int
	FDP   float64
	Power float64
}

// EvalTopK computes R, V, FDP, and Power when the top kSorted items of sorted are rejected.
// Indices < m0 are nulls; indices >= m0 are alternatives.
func EvalTopK(sorted []procedures.PIdx, kSorted, m, m0 int) Counts {
	if kSorted <= 0 {
		return Counts{}
	}
	v := 0
	for i := 0; i < kSorted; i++ {
		if sorted[i].Idx < m0 {
			v++
		}
	}
	altRej := kSorted - v
	fdp := float64(v) / float64(kSorted)
	pow := 0.0
	if m > m0 {
		pow = float64(altRej) / float64(m-m0)
	}
	return Counts{R: kSorted, V: v, FDP: fdp, Power: pow}
}
