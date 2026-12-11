package sunspot

import (
	"math"
	"piaohao/internal/bank"
	"piaohao/internal/branches"
	"piaohao/internal/equilibrium"
	"piaohao/internal/mixed"
)

// Outcome holds ex-ante expected payoffs and sunspot threshold for one (cell, pi).
type Outcome struct {
	Pi       float64
	V0       float64
	V1       float64
	Branch   branches.BranchID
	SStar    float64
	ProbSum  float64
	IdentErr float64
}

// Evaluate computes V0, V1, sunspot branch, and threshold s* for a cell and early-type probability pi.
func Evaluate(c bank.Contract, capW int, pi float64, cfgs []equilibrium.ConfigOutcome, cellID string, orderIdx int, tr *branches.Tracker, binomBuf []float64) Outcome {
	mixed.BuildBinomRow(c.N, binomBuf)
	var v0, v1, probSum float64
	for ne := 0; ne <= c.N; ne++ {
		p := binomBuf[ne] * math.Pow(pi, float64(ne)) * math.Pow(1.0-pi, float64(c.N-ne))
		probSum += p
		var u0, u1 float64
		if ne < c.N {
			u0 = cfgs[ne].U0
			u1 = cfgs[ne].U1
		} else {
			u0, _ = equilibrium.AvgPayoff(c, capW, c.N, 0, 0)
			u1 = u0
		}
		v0 += p * u0
		v1 += p * u1
	}

	var br branches.BranchID
	sStar := math.NaN()
	identErr := math.Abs(probSum - 1.0)

	if math.Abs(v0-v1) <= 1e-12 {
		br = branches.S_NA
		sStar = -1.0
	} else if v0 <= 1.0+1e-12 {
		br = branches.S_NO_GAIN
		sStar = 0.0
	} else if v1 >= 1.0-1e-12 {
		br = branches.S_ALWAYS
		sStar = 1.0
	} else {
		br = branches.S_THRESH
		sStar = (v0 - 1.0) / (v0 - v1)
		vAtS := (1.0-sStar)*v0 + sStar*v1
		if e := math.Abs(vAtS - 1.0); e > identErr {
			identErr = e
		}
	}
	tr.Hit(br, cellID, orderIdx)
	return Outcome{
		Pi:       pi,
		V0:       v0,
		V1:       v1,
		Branch:   br,
		SStar:    sStar,
		ProbSum:  probSum,
		IdentErr: identErr,
	}
}
