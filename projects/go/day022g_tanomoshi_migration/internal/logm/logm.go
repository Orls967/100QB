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
	ColPerm []int
}

// NewWork allocates buffers for matrices up to maxN x maxN.
func NewWork(maxN int) *Work {
	sz := maxN * maxN
	return &Work{
		Cur:     make([]float64, sz),
		Y:       make([]float64, sz),
		Z:       make([]float64, sz),
		YInv:    make([]float64, sz),
		ZInv:    make([]float64, sz),
		YNext:   make([]float64, sz),
		ZNext:   make([]float64, sz),
		X:       make([]float64, sz),
		PowX:    make([]float64, sz),
		NextX:   make([]float64, sz),
		GJWork:  make([]float64, sz),
		Eye:     make([]float64, sz),
		ColPerm: make([]int, maxN),
	}
}

// LogmDB computes the principal matrix logarithm L = log(p) using inverse scaling
// and squaring (product-form Denman-Beavers square roots with determinantal scaling
// and full-pivoted Gauss-Jordan inversion + 40-term Mercator series).
// Returns false if square-root iteration fails to converge or hits a singular matrix.
func LogmDB(dst, p []float64, n int, ws *Work) bool {
	sz := n * n
	if linalg.HasNaNInf(p[:sz]) {
		return false
	}
	copy(ws.Cur[:sz], p[:sz])
	linalg.SetIdentity(ws.Eye, n)

	invTwoN := -1.0 / (2.0 * float64(n))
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
		// Product-form Denman-Beavers square root of ws.Cur (Higham 2008 Eq. 6.29-6.30):
		// Y_0 = Cur, M_0 = Cur (stored in ws.Z), M_k -> I, Y_k -> Cur^{1/2}.
		copy(ws.Y[:sz], ws.Cur[:sz])
		copy(ws.Z[:sz], ws.Cur[:sz])
		scaleOn := true
		converged := false
		for it := 0; it < 50; it++ {
			absDet, ok := linalg.InvertGJFullDet(ws.Z, ws.ZInv, n, ws.GJWork, ws.ColPerm)
			if !ok {
				return false
			}
			g := 1.0
			if scaleOn && absDet > 0 && !math.IsInf(absDet, 0) && !math.IsNaN(absDet) {
				cand := math.Pow(absDet, invTwoN)
				if cand > 0 && !math.IsInf(cand, 0) && !math.IsNaN(cand) {
					g = cand
				}
			}
			invG := 1.0 / g
			g2 := g * g
			invG2 := invG * invG

			if it == 0 {
				// Exact identity: Y_1 = 0.5*(g*Cur + (1/g)*I), avoiding numerical Cur*fl(Cur^{-1}).
				for i := 0; i < sz; i++ {
					ws.YNext[i] = 0.5 * (g*ws.Cur[i] + invG*ws.Eye[i])
				}
			} else {
				for i := 0; i < sz; i++ {
					ws.YInv[i] = 0.5 * (g*ws.Eye[i] + invG*ws.ZInv[i])
				}
				linalg.MulInto(ws.YNext, ws.Y, ws.YInv, n)
			}

			maxMDev := 0.0
			for i := 0; i < sz; i++ {
				mn := 0.5 * (ws.Eye[i] + 0.5*(g2*ws.Z[i]+invG2*ws.ZInv[i]))
				ws.ZNext[i] = mn
				d := math.Abs(mn - ws.Eye[i])
				if d > maxMDev {
					maxMDev = d
				}
			}
			copy(ws.Y[:sz], ws.YNext[:sz])
			copy(ws.Z[:sz], ws.ZNext[:sz])
			if math.IsNaN(maxMDev) || math.IsInf(maxMDev, 0) {
				return false
			}
			if scaleOn && maxMDev < 1e-2 {
				scaleOn = false
			}
			if maxMDev <= 1e-13 {
				if it+1 < 50 && maxMDev > 0 {
					if _, ok2 := linalg.InvertGJFullDet(ws.Z, ws.ZInv, n, ws.GJWork, ws.ColPerm); ok2 {
						for i := 0; i < sz; i++ {
							ws.YInv[i] = 0.5 * (ws.Eye[i] + ws.ZInv[i])
						}
						linalg.MulInto(ws.YNext, ws.Y, ws.YInv, n)
						copy(ws.Y[:sz], ws.YNext[:sz])
					}
				}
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
