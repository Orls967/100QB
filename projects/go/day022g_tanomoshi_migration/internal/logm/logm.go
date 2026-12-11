package logm

import (
	"math"
	"tanomoshi/internal/linalg"
)

// Work holds pre-allocated scratch buffers for Denman-Beavers matrix logarithm.
type Work struct {
	Cur     []float64
	Y       []float64
	Z       []float64
	YInv    []float64
	ZInv    []float64
	YNext   []float64
	ZNext   []float64
	X       []float64
	PowX    []float64
	NextX   []float64
	GJWork  []float64
	Eye     []float64
}

// NewWork allocates buffers for matrices up to maxN x maxN.
func NewWork(maxN int) *Work {
	sz := maxN * maxN
	return &Work{
		Cur:    make([]float64, sz),
		Y:      make([]float64, sz),
		Z:      make([]float64, sz),
		YInv:   make([]float64, sz),
		ZInv:   make([]float64, sz),
		YNext:  make([]float64, sz),
		ZNext:  make([]float64, sz),
		X:      make([]float64, sz),
		PowX:   make([]float64, sz),
		NextX:  make([]float64, sz),
		GJWork: make([]float64, sz),
		Eye:    make([]float64, sz),
	}
}

// LogmDB computes the principal matrix logarithm L = log(p) using inverse scaling
// and squaring (Denman-Beavers square roots + 40-term Mercator series).
// Returns false if square-root iteration fails to converge or hits a singular matrix.
func LogmDB(dst, p []float64, n int, ws *Work) bool {
	sz := n * n
	if linalg.HasNaNInf(p[:sz]) {
		return false
	}
	copy(ws.Cur[:sz], p[:sz])
	linalg.SetIdentity(ws.Eye, n)

	s := 0
	for {
		for i := 0; i < sz; i++ {
			ws.X[i] = ws.Eye[i] - ws.Cur[i]
		}
		normX := linalg.NormInf(ws.X, n)
		if math.IsNaN(normX) || math.IsInf(normX, 0) {
			return false
		}
		if normX <= 0.25 {
			break
		}
		if s >= 30 {
			return false
		}
		// Denman-Beavers square root of ws.Cur
		copy(ws.Y[:sz], ws.Cur[:sz])
		linalg.SetIdentity(ws.Z, n)
		converged := false
		for it := 0; it < 50; it++ {
			if !linalg.InvertGJ(ws.Y, ws.YInv, n, ws.GJWork) {
				return false
			}
			if !linalg.InvertGJ(ws.Z, ws.ZInv, n, ws.GJWork) {
				return false
			}
			maxDiff := 0.0
			for i := 0; i < sz; i++ {
				yn := 0.5 * (ws.Y[i] + ws.ZInv[i])
				zn := 0.5 * (ws.Z[i] + ws.YInv[i])
				d := math.Abs(yn - ws.Y[i])
				if d > maxDiff {
					maxDiff = d
				}
				ws.YNext[i] = yn
				ws.ZNext[i] = zn
			}
			copy(ws.Y[:sz], ws.YNext[:sz])
			copy(ws.Z[:sz], ws.ZNext[:sz])
			if math.IsNaN(maxDiff) || math.IsInf(maxDiff, 0) {
				return false
			}
			if maxDiff <= 1e-13 {
				converged = true
				break
			}
		}
		if !converged {
			return false
		}
		copy(ws.Cur[:sz], ws.Y[:sz])
		s++
	}

	// Series: L0 = - sum_{k=1}^{40} X^k / k
	for i := 0; i < sz; i++ {
		dst[i] = -ws.X[i]
		ws.PowX[i] = ws.X[i]
	}
	for k := 2; k <= 40; k++ {
		linalg.MulInto(ws.NextX, ws.PowX, ws.X, n)
		copy(ws.PowX[:sz], ws.NextX[:sz])
		invK := 1.0 / float64(k)
		for i := 0; i < sz; i++ {
			dst[i] -= ws.PowX[i] * invK
		}
	}
	scale := math.Exp2(float64(s))
	for i := 0; i < sz; i++ {
		dst[i] *= scale
	}
	return !linalg.HasNaNInf(dst[:sz])
}
