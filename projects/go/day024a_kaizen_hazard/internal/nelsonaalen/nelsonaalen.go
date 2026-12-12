package nelsonaalen

import "day024a_kaizen_hazard/internal/censor"

// Estimate computes NA(t0) = sum_{t_(i) <= t0, delta=1} 1/n_i on sorted observations.
func Estimate(sorted []censor.Obs, t0 float64) float64 {
	n := len(sorted)
	na := 0.0
	for i := 0; i < n; i++ {
		o := sorted[i]
		if o.T > t0 {
			break
		}
		if o.Delta == 1 {
			ni := n - i
			na += 1.0 / float64(ni)
		}
	}
	return na
}

// EstimateDirect computes NA(t0) via O(n^2) full scans for anchor A2.
func EstimateDirect(obs []censor.Obs, t0 float64) float64 {
	na := 0.0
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
		for m := 0; m < events; m++ {
			na += 1.0 / float64(atRisk-m)
		}
	}
	return na
}
