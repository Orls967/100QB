package mixed

import (
	"math"
	"piaohao/internal/bank"
	"piaohao/internal/branches"
)

// Outcome holds symmetric mixed equilibrium roots and branch classification.
type Outcome struct {
	Branch      branches.BranchID
	Roots       []float64
	MaxResid    float64
	SignChanges int
}

func binomPMF(n, k int, q float64, binomRow []float64) float64 {
	return binomRow[k] * math.Pow(q, float64(k)) * math.Pow(1.0-q, float64(n-k))
}

// BuildBinomRow computes C(n, 0..n) into dst.
func BuildBinomRow(n int, dst []float64) {
	dst[0] = 1.0
	for j := 1; j <= n; j++ {
		dst[j] = dst[j-1] * float64(n-j+1) / float64(j)
	}
}

// SolveMixed finds all symmetric mixed equilibria q in (0, 1) via 401-point scan + 60-step bisection.
func SolveMixed(c bank.Contract, capW, ne int, cfgID string, orderIdx int, tr *branches.Tracker, diffBuf, binomBuf []float64) Outcome {
	np := c.N - ne
	if np <= 0 {
		tr.Hit(branches.MX_SKIP_NO_PATIENT, cfgID, orderIdx)
		return Outcome{Branch: branches.MX_SKIP_NO_PATIENT}
	}

	maxAbsDiff := 0.0
	for j := 0; j < np; j++ {
		rp1, _ := bank.RunPayoff(c, ne+j+1, capW)
		wj, _ := bank.WaitPayoff(c, ne+j, capW)
		d := rp1 - wj
		diffBuf[j] = d
		if math.Abs(d) > maxAbsDiff {
			maxAbsDiff = math.Abs(d)
		}
	}
	if maxAbsDiff <= 1e-12 {
		tr.Hit(branches.MX_INDIFFERENT, cfgID, orderIdx)
		return Outcome{Branch: branches.MX_INDIFFERENT}
	}

	if np == 1 {
		// g(q) = run(ne+1) - wait(ne) is constant != 0
		tr.Hit(branches.MX_NONE, cfgID, orderIdx)
		return Outcome{Branch: branches.MX_NONE}
	}

	BuildBinomRow(np-1, binomBuf)
	evalG := func(q float64) float64 {
		sum := 0.0
		for j := 0; j < np; j++ {
			sum += binomPMF(np-1, j, q, binomBuf) * diffBuf[j]
		}
		return sum
	}

	const nPts = 401
	var roots []float64
	maxRes := 0.0
	signChanges := 0

	qPrev := 1.0 / float64(nPts+1)
	gPrev := evalG(qPrev)
	for m := 1; m < nPts; m++ {
		qCur := float64(m+1) / float64(nPts+1)
		gCur := evalG(qCur)
		if gPrev == 0 {
			signChanges++
			roots = append(roots, qPrev)
		} else if (gPrev < 0 && gCur > 0) || (gPrev > 0 && gCur < 0) {
			signChanges++
			lo, hi := qPrev, qCur
			glo := gPrev
			for step := 0; step < 60; step++ {
				mid := 0.5 * (lo + hi)
				gmid := evalG(mid)
				if gmid == 0 {
					lo, hi = mid, mid
					break
				}
				if (glo < 0 && gmid < 0) || (glo > 0 && gmid > 0) {
					lo = mid
					glo = gmid
				} else {
					hi = mid
				}
			}
			qStar := 0.5 * (lo + hi)
			res := math.Abs(evalG(qStar))
			if res > maxRes {
				maxRes = res
			}
			roots = append(roots, qStar)
		}
		qPrev = qCur
		gPrev = gCur
	}

	var br branches.BranchID
	if len(roots) == 0 {
		br = branches.MX_NONE
	} else if len(roots) == 1 {
		br = branches.MX_ONE
	} else {
		br = branches.MX_MANY
	}
	tr.Hit(br, cfgID, orderIdx)
	return Outcome{
		Branch:      br,
		Roots:       roots,
		MaxResid:    maxRes,
		SignChanges: signChanges,
	}
}
