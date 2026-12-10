package iv

import (
	"cynefin/internal/special"
	"math"
)

func ImpliedVol(S0, K, r, q, T, targetPrice float64, isCall bool) float64 {
	if T <= 0 {
		return 0.0
	}
	var intrinsic float64
	if isCall {
		intrinsic = math.Max(0.0, S0*math.Exp(-q*T)-K*math.Exp(-r*T))
	} else {
		intrinsic = math.Max(0.0, K*math.Exp(-r*T)-S0*math.Exp(-q*T))
	}
	if targetPrice <= intrinsic+1e-13 {
		return 0.0
	}

	priceFn := func(sig float64) float64 {
		if isCall {
			return special.BSCall(S0, K, r, q, sig, T)
		}
		return special.BSPut(S0, K, r, q, sig, T)
	}

	lo := 1e-6
	hi := 4.0
	fLo := priceFn(lo) - targetPrice
	fHi := priceFn(hi) - targetPrice
	if fLo*fHi > 0 {
		return 0.0
	}

	sig := 0.25
	if sig <= lo || sig >= hi {
		sig = 0.5 * (lo + hi)
	}
	for iter := 0; iter < 60; iter++ {
		f := priceFn(sig) - targetPrice
		if math.Abs(f) <= 1e-12 {
			return sig
		}
		if f*fLo < 0 {
			hi = sig
			fHi = f
		} else {
			lo = sig
			fLo = f
		}
		vega := special.BSVega(S0, K, r, q, sig, T)
		if vega > 1e-10 {
			cand := sig - f/vega
			if cand > lo && cand < hi {
				sig = cand
				continue
			}
		}
		sig = 0.5 * (lo + hi)
		if hi-lo <= 1e-13 {
			break
		}
	}
	return sig
}
