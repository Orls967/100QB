package depend

import (
	"day024b_jeong_fdr/internal/normal"
	"day024b_jeong_fdr/internal/rng"
	"math"
)

// Kind enumerates dependence structures across hypotheses.
type Kind string

const (
	Indep Kind = "indep"
	Pos   Kind = "pos"
	Pos8  Kind = "pos8"
	Neg   Kind = "neg"
)

// GeneratePValues fills zDst[:m] and pDst[:m] for m hypotheses (first m0 are nulls, rest have mean mu).
func GeneratePValues(r *rng.Xoshiro256PP, m, m0 int, mu float64, dep Kind, zDst, pDst []float64) {
	switch dep {
	case Indep:
		for i := 0; i < m; i++ {
			zDst[i] = r.NormFloat64()
		}
	case Pos, Pos8:
		rho := 0.5
		if dep == Pos8 {
			rho = 0.8
		}
		sr := math.Sqrt(rho)
		s1r := math.Sqrt(1.0 - rho)
		g := r.NormFloat64()
		for i := 0; i < m; i++ {
			zDst[i] = sr*g + s1r*r.NormFloat64()
		}
	case Neg:
		const rho = -0.9
		s1r := math.Sqrt(1.0 - rho*rho)
		for i := 0; i+1 < m; i += 2 {
			e1 := r.NormFloat64()
			e2 := r.NormFloat64()
			zDst[i] = e1
			zDst[i+1] = rho*e1 + s1r*e2
		}
		if m%2 == 1 {
			zDst[m-1] = r.NormFloat64()
		}
	}
	for i := m0; i < m; i++ {
		zDst[i] += mu
	}
	for i := 0; i < m; i++ {
		pDst[i] = normal.OneSidedP(zDst[i])
	}
}
