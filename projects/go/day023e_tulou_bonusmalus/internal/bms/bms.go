package bms

import "math"

// MaxPoissonFold is the claim count cap where n > 40 is folded into n = 40.
const MaxPoissonFold = 40

// Scratch holds reusable buffers for Poisson probabilities and transition matrix P.
type Scratch struct {
	MaxS int
	Pois [MaxPoissonFold + 1]float64
	P    [][]float64
}

// NewScratch allocates transition matrix buffers up to maxS.
func NewScratch(maxS int) *Scratch {
	p := make([][]float64, maxS+1)
	for i := range p {
		p[i] = make([]float64, maxS+1)
	}
	return &Scratch{MaxS: maxS, P: p}
}

// FillPoissonPMF computes Poisson(lambda) probabilities for n = 0..39 and folds n >= 40 into Pois[40].
func FillPoissonPMF(lambda float64, pois *[MaxPoissonFold + 1]float64) {
	p0 := math.Exp(-lambda)
	pois[0] = p0
	sum := p0
	cur := p0
	for n := 1; n < MaxPoissonFold; n++ {
		cur *= lambda / float64(n)
		pois[n] = cur
		sum += cur
	}
	tail := 1.0 - sum
	if tail < 0.0 {
		tail = 0.0
	}
	pois[MaxPoissonFold] = tail
}

// BuildTransitionMatrix fills sc.P[0..S][0..S] for claim rate lambda, max class S, and penalty k.
// N=0 moves c -> max(c-1, 0); N=n>=1 moves c -> min(c + k*n, S).
func BuildTransitionMatrix(lambda float64, S, k int, sc *Scratch) {
	FillPoissonPMF(lambda, &sc.Pois)
	dim := S + 1
	for c := 0; c < dim; c++ {
		row := sc.P[c][:dim]
		for j := 0; j < dim; j++ {
			row[j] = 0.0
		}
		down := c - 1
		if down < 0 {
			down = 0
		}
		row[down] += sc.Pois[0]
		for n := 1; n <= MaxPoissonFold; n++ {
			up := c + k*n
			if up > S {
				up = S
			}
			row[up] += sc.Pois[n]
		}
	}
}

// CheckRowStochastic returns (maxRowSumErr, hasNegOrNaN) over P[0..S][0..S].
func CheckRowStochastic(P [][]float64, S int) (float64, bool) {
	dim := S + 1
	maxErr := 0.0
	for i := 0; i < dim; i++ {
		sum := 0.0
		for j := 0; j < dim; j++ {
			v := P[i][j]
			if math.IsNaN(v) || math.IsInf(v, 0) || v < 0.0 {
				return 1.0, true
			}
			sum += v
		}
		if e := math.Abs(sum - 1.0); e > maxErr {
			maxErr = e
		}
	}
	return maxErr, false
}
