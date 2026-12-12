package risk

import "math"

// LevelBump is the ±25 bp parallel curve level shift for effective duration and convexity.
const LevelBump = 0.0025

// EffectiveDurConv computes effective duration and effective convexity from parallel level shifts ±dL.
// Note: pUp is price at L + dL (rates up), pDn is price at L - dL (rates down).
func EffectiveDurConv(pMid, pUp, pDn, dL float64) (dur, conv float64) {
	if pMid <= 0.0 || dL <= 0.0 || math.IsNaN(pMid) || math.IsNaN(pUp) || math.IsNaN(pDn) {
		return math.NaN(), math.NaN()
	}
	dur = (pDn - pUp) / (2.0 * dL * pMid)
	conv = (pDn + pUp - 2.0*pMid) / (dL * dL * pMid)
	return dur, conv
}
