package lmsr

import (
	"forum/internal/rng"
	"math"
)

// PriorKind enumerates the four locked prior families in SPEC.md.
type PriorKind string

const (
	PriorUniform   PriorKind = "uniform"
	PriorLinear    PriorKind = "linear"
	PriorGeometric PriorKind = "geometric"
	PriorSpike     PriorKind = "spike"
)

// AllPriors lists the 4 prior families in canonical order.
var AllPriors = []PriorKind{PriorUniform, PriorLinear, PriorGeometric, PriorSpike}

// BuildPrior writes the normalized initial probability vector p0 (sum=1) into dst[:n].
func BuildPrior(kind PriorKind, n int, dst []float64) {
	switch kind {
	case PriorUniform:
		v := 1.0 / float64(n)
		for i := 0; i < n; i++ {
			dst[i] = v
		}
	case PriorLinear:
		sum := float64(n*(n+1)) * 0.5
		inv := 1.0 / sum
		for i := 0; i < n; i++ {
			dst[i] = float64(i+1) * inv
		}
	case PriorGeometric:
		w := 1.0
		sum := 0.0
		for i := 0; i < n; i++ {
			dst[i] = w
			sum += w
			w *= 0.5
		}
		inv := 1.0 / sum
		for i := 0; i < n; i++ {
			dst[i] *= inv
		}
	case PriorSpike:
		dst[0] = 0.5
		rem := 0.5 / float64(n-1)
		for i := 1; i < n; i++ {
			dst[i] = rem
		}
	}
}

// InitQuantities computes q0_i = b * ln(p0_i) so C(q0) = 0 and p(q0) = p0.
func InitQuantities(p0 []float64, b float64, q0 []float64) {
	for i := range p0 {
		q0[i] = b * math.Log(p0[i])
	}
}

// Cost evaluates the stable LMSR cost function C(q) = m + b * ln(sum_j exp((q_j - m)/b)).
func Cost(q []float64, b float64) float64 {
	n := len(q)
	m := q[0]
	for i := 1; i < n; i++ {
		if q[i] > m {
			m = q[i]
		}
	}
	invB := 1.0 / b
	sum := 0.0
	for i := 0; i < n; i++ {
		sum += math.Exp((q[i] - m) * invB)
	}
	return rng.MulNoFMA(b, math.Log(sum), m)
}

// Prices writes the LMSR price vector p_i(q) = exp((q_i-m)/b) / sum_j exp((q_j-m)/b) into dst.
// Also returns C(q) in the same pass for zero redundant exponentials.
func Prices(q []float64, b float64, dst []float64) float64 {
	n := len(q)
	m := q[0]
	for i := 1; i < n; i++ {
		if q[i] > m {
			m = q[i]
		}
	}
	invB := 1.0 / b
	sum := 0.0
	for i := 0; i < n; i++ {
		w := math.Exp((q[i] - m) * invB)
		dst[i] = w
		sum += w
	}
	invSum := 1.0 / sum
	for i := 0; i < n; i++ {
		dst[i] *= invSum
	}
	return rng.MulNoFMA(b, math.Log(sum), m)
}

// TradeToBelief updates q in-place by buying bundle delta_i = b * ln(pTarget_i / pCur_i),
// returns the incremental payment C(q_new) - C(q_old), and writes new prices into pCur.
func TradeToBelief(q, pCur, pTarget []float64, b, cOld float64) (payment, cNew float64) {
	for i := range q {
		q[i] += b * math.Log(pTarget[i]/pCur[i])
	}
	cNew = Prices(q, b, pCur)
	return cNew - cOld, cNew
}

// Losses computes market-maker realized loss per outcome from cash flows:
// loss_i = (q_i - q0_i) - (C(q) - C(q0)).
func Losses(q, q0 []float64, cQ, cQ0 float64, dst []float64) {
	netRev := cQ - cQ0
	for i := range q {
		dst[i] = (q[i] - q0[i]) - netRev
	}
}

// LossesAnalytic computes the closed-form identity loss_i = b * ln(p_i / p0_i).
func LossesAnalytic(p, p0 []float64, b float64, dst []float64) {
	for i := range p {
		dst[i] = b * math.Log(p[i]/p0[i])
	}
}

// WorstBound returns the closed-form worst-case loss bound b * ln(1 / min_i p0_i)
// and the index argmin_i p0_i.
func WorstBound(p0 []float64, b float64) (bound float64, minIdx int) {
	minP := p0[0]
	minIdx = 0
	for i := 1; i < len(p0); i++ {
		if p0[i] < minP {
			minP = p0[i]
			minIdx = i
		}
	}
	return b * math.Log(1.0/minP), minIdx
}
