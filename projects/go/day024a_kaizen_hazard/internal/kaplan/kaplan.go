package kaplan

import (
	"day024a_kaizen_hazard/internal/censor"
	"math"
)

// Result holds the Kaplan-Meier survival estimate and Greenwood variance at t0.
type Result struct {
	KM         float64
	VarGW      float64
	SE         float64
	OmittedNi1 int
	MonotoneOK bool
}

// Estimate computes KM(t0) and Greenwood variance/SE on deterministically sorted observations.
func Estimate(sorted []censor.Obs, t0 float64) Result {
	n := len(sorted)
	km := 1.0
	gwSum := 0.0
	omitted := 0
	monotone := true
	prevKM := 1.0

	for i := 0; i < n; i++ {
		o := sorted[i]
		if o.T > t0 {
			break
		}
		if o.Delta == 1 {
			ni := n - i
			km *= 1.0 - 1.0/float64(ni)
			if km > prevKM+1e-15 || km < -1e-15 || km > 1.0+1e-15 {
				monotone = false
			}
			prevKM = km
			if ni > 1 {
				gwSum += 1.0 / (float64(ni) * float64(ni-1))
			} else {
				omitted++
			}
		}
	}
	if km < 0 {
		km = 0
	}
	if km > 1 {
		km = 1
	}
	varGW := km * km * gwSum
	return Result{
		KM:         km,
		VarGW:      varGW,
		SE:         math.Sqrt(varGW),
		OmittedNi1: omitted,
		MonotoneOK: monotone,
	}
}

// EstimateDirect computes KM(t0) via O(n^2) full scans at each event time <= t0 (for A1).
func EstimateDirect(obs []censor.Obs, t0 float64) float64 {
	// Collect unique event times <= t0 and for each event time compute d_t and n_t by full scan.
	// Since continuous Weibull has distinct event times, or with ties:
	// processing each event index i with obs[i].Delta == 1 and obs[i].T <= t0,
	// count how many j have obs[j].T > obs[i].T or (obs[j].T == obs[i].T && same/after):
	// Equivalently, at each distinct event time tau <= t0:
	// n_tau = #{j : obs[j].T >= tau}, d_tau = #{j : obs[j].T == tau && obs[j].Delta == 1},
	// factor = 1 - d_tau / n_tau.
	km := 1.0
	n := len(obs)
	for i := 0; i < n; i++ {
		if obs[i].Delta != 1 || obs[i].T > t0 {
			continue
		}
		tau := obs[i].T
		seenBefore := false
		for j := 0; j < i; j++ {
			if obs[j].Delta == 1 && obs[j].T == tau {
				seenBefore = true
				break
			}
		}
		if seenBefore {
			continue
		}
		atRisk := 0
		events := 0
		for j := 0; j < n; j++ {
			if obs[j].T >= tau {
				atRisk++
				if obs[j].T == tau && obs[j].Delta == 1 {
					events++
				}
			}
		}
		km *= 1.0 - float64(events)/float64(atRisk)
	}
	return km
}

// CurveAt evaluates KM(t) at a sorted ascending slice of times in a single pass.
func CurveAt(sorted []censor.Obs, times []float64, out []float64) {
	n := len(sorted)
	km := 1.0
	idx := 0
	for ti, tVal := range times {
		for idx < n && sorted[idx].T <= tVal {
			if sorted[idx].Delta == 1 {
				ni := n - idx
				km *= 1.0 - 1.0/float64(ni)
			}
			idx++
		}
		if km < 0 {
			km = 0
		}
		out[ti] = km
	}
}
