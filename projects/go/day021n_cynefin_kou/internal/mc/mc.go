package mc

import (
	"cynefin/internal/rng"
	"math"
	"sort"
)

// Note: mc does NOT import cos or transform (verified by go list -deps).

type RepStats struct {
	KouOpt       float64
	KouDigital   float64
	MertonOpt    float64
	MertonDig    float64
	KouSkew      float64
	KouExKurt    float64
	MertonSkew   float64
	MertonExKurt float64
	KouCVaR1     float64
	MertonCVaR1  float64
}

func sampleMomentsAndCVaR(xs []float64) (skew, exKurt, cvar1 float64) {
	n := float64(len(xs))
	var sum float64
	for _, v := range xs {
		sum += v
	}
	mu := sum / n
	var m2, m3, m4 float64
	for _, v := range xs {
		d := v - mu
		d2 := d * d
		m2 += d2
		m3 += d2 * d
		m4 += d2 * d2
	}
	m2 /= n
	m3 /= n
	m4 /= n
	if m2 > 1e-18 {
		skew = m3 / math.Pow(m2, 1.5)
		exKurt = m4/(m2*m2) - 3.0
	}
	sorted := make([]float64, len(xs))
	copy(sorted, xs)
	sort.Float64s(sorted)
	k := int(math.Max(1, math.Floor(0.01*n)))
	var csum float64
	for i := 0; i < k; i++ {
		csum += sorted[i]
	}
	cvar1 = csum / float64(k)
	return
}

// SimulateCRNRep runs one exact compound-Poisson CRN replication for Kou and moment-matched Merton.
func SimulateCRNRep(
	S0, K, r, q, sigma, lambda, pUp, eta1, eta2, T float64,
	isCall bool,
	pairs int,
	seed uint64,
	sameModelPlacebo bool,
) RepStats {
	gen := rng.NewXoshiro256PP(seed)
	sqrtT := math.Sqrt(T)
	disc := math.Exp(-r * T)
	fwd := S0 * math.Exp((r-q)*T)
	const betaCV = 0.5

	// Kou jump drift
	zetaK := 0.0
	if lambda > 0 {
		zetaK = pUp*eta1/(eta1-1.0) + (1.0-pUp)*eta2/(eta2+1.0) - 1.0
	}
	driftK := (r - q - 0.5*sigma*sigma - lambda*zetaK) * T

	// Moment-matched Merton jump parameters
	m1 := pUp/eta1 - (1.0-pUp)/eta2
	m2 := 2.0*pUp/(eta1*eta1) + 2.0*(1.0-pUp)/(eta2*eta2)
	muJ := m1
	sigmaJ := math.Sqrt(math.Max(0.0, m2-m1*m1))
	zetaM := math.Exp(muJ+0.5*sigmaJ*sigmaJ) - 1.0
	driftM := (r - q - 0.5*sigma*sigma - lambda*zetaM) * T

	nTotal := 2 * pairs
	xKou := make([]float64, nTotal)
	xMer := make([]float64, nTotal)

	var sumKOpt, sumKDig, sumMOpt, sumMDig float64
	lamT := lambda * T

	for i := 0; i < pairs; i++ {
		z := gen.NextNormal()
		nj := gen.NextPoisson(lamT)

		var jK, jM float64
		for j := 0; j < nj; j++ {
			uSide := gen.NextUniform()
			uMag := gen.NextUniform()
			zJ := gen.NextNormal()
			if uSide < pUp {
				jK += -math.Log(uMag) / eta1
			} else {
				jK -= -math.Log(uMag) / eta2
			}
			if sameModelPlacebo {
				jM = jK
			} else {
				jM += muJ + sigmaJ*zJ
			}
		}

		// Antithetic pair on Z with shared CRN jump
		xkP := driftK + sigma*sqrtT*z + jK
		xkN := driftK - sigma*sqrtT*z + jK
		xmP := xkP
		xmN := xkN
		if !sameModelPlacebo {
			xmP = driftM + sigma*sqrtT*z + jM
			xmN = driftM - sigma*sqrtT*z + jM
		}

		xKou[2*i] = xkP
		xKou[2*i+1] = xkN
		xMer[2*i] = xmP
		xMer[2*i+1] = xmN

		skP := S0 * math.Exp(xkP)
		skN := S0 * math.Exp(xkN)
		smP := S0 * math.Exp(xmP)
		smN := S0 * math.Exp(xmN)

		payOpt := func(s float64) float64 {
			var p float64
			if isCall {
				p = math.Max(s-K, 0.0)
			} else {
				p = math.Max(K-s, 0.0)
			}
			return disc*p - betaCV*disc*(s-fwd)
		}
		payDig := func(s float64) float64 {
			if s > K {
				return disc
			}
			return 0.0
		}

		sumKOpt += 0.5 * (payOpt(skP) + payOpt(skN))
		sumMOpt += 0.5 * (payOpt(smP) + payOpt(smN))
		sumKDig += 0.5 * (payDig(skP) + payDig(skN))
		sumMDig += 0.5 * (payDig(smP) + payDig(smN))
	}

	kSk, kKu, kCV := sampleMomentsAndCVaR(xKou)
	mSk, mKu, mCV := sampleMomentsAndCVaR(xMer)

	fPairs := float64(pairs)
	return RepStats{
		KouOpt:       sumKOpt / fPairs,
		KouDigital:   sumKDig / fPairs,
		MertonOpt:    sumMOpt / fPairs,
		MertonDig:    sumMDig / fPairs,
		KouSkew:      kSk,
		KouExKurt:    kKu,
		MertonSkew:   mSk,
		MertonExKurt: mKu,
		KouCVaR1:     kCV,
		MertonCVaR1:  mCV,
	}
}
