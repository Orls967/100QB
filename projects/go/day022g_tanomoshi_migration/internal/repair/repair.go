package repair

import (
	"tanomoshi/internal/expm"
	"tanomoshi/internal/linalg"
)

// Work holds pre-allocated buffers for diagonal-adjustment repair.
type Work struct {
	Qtilde []float64
	ExpQ   []float64
	ExpW   *expm.Work
}

// NewWork allocates buffers up to maxN x maxN.
func NewWork(maxN int) *Work {
	sz := maxN * maxN
	return &Work{
		Qtilde: make([]float64, sz),
		ExpQ:   make([]float64, sz),
		ExpW:   expm.NewWork(maxN),
	}
}

// DiagonalAdjustment zeroes negative off-diagonal entries of L, adjusts the diagonal
// so row sums are zero, and returns max |exp(Qtilde) - pHat|.
func DiagonalAdjustment(l, pHat []float64, k int, ws *Work) float64 {
	for i := 0; i < k-1; i++ {
		rs := 0.0
		for j := 0; j < k; j++ {
			if j == i {
				continue
			}
			v := l[i*k+j]
			if v < 0 {
				v = 0
			}
			ws.Qtilde[i*k+j] = v
			rs += v
		}
		ws.Qtilde[i*k+i] = -rs
	}
	for j := 0; j < k; j++ {
		ws.Qtilde[(k-1)*k+j] = 0
	}
	expm.ExpmTaylorInto(ws.ExpQ, ws.Qtilde, k, ws.ExpW)
	return linalg.MaxAbsDiff(ws.ExpQ, pHat, k)
}
