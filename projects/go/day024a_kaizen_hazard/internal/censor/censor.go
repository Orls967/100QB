package censor

import (
	"day024a_kaizen_hazard/internal/rng"
	"day024a_kaizen_hazard/internal/weibull"
	"math"
)

// Obs represents a single right-censored survival observation (t_i, delta_i).
type Obs struct {
	T     float64
	Delta uint8
}

// GenerateDataset fills dst[:n] with i.i.d. Weibull(k, 1) events and independent Weibull censoring
// calibrated so P(C < T) = c when c > 0.
func GenerateDataset(r *rng.Xoshiro256PP, n int, k, c float64, dst []Obs) {
	rho := 0.0
	if c > 0 {
		rho = c / (1.0 - c)
	}
	invK := 1.0 / k
	for i := 0; i < n; i++ {
		ev := weibull.Sample(r, k)
		if c == 0 {
			dst[i] = Obs{T: ev, Delta: 1}
			continue
		}
		uc := r.UnitOpen()
		cens := math.Pow(-math.Log(uc)/rho, invK)
		if ev <= cens {
			dst[i] = Obs{T: ev, Delta: 1}
		} else {
			dst[i] = Obs{T: cens, Delta: 0}
		}
	}
}

// SortDeterministic sorts obs in-place by T ascending, placing Delta=1 before Delta=0 on ties.
// Uses insertion sort for small n and merge/quicksort-free heapsort or shellsort?
// Actually we can use bottom-up or top-down insertion/shell or quick? Shellsort is not stable,
// wait: (T, Delta) comparison is total for ties between 1 and 0; for n <= 400 insertion sort or
// iterative mergesort with scratch buffer is O(n log n) and zero-alloc!
func SortDeterministic(obs, scratch []Obs) {
	n := len(obs)
	if n <= 32 {
		insertionSort(obs)
		return
	}
	mergeSort(obs, scratch)
}

func lessObs(a, b Obs) bool {
	if a.T != b.T {
		return a.T < b.T
	}
	return a.Delta > b.Delta
}

func insertionSort(obs []Obs) {
	for i := 1; i < len(obs); i++ {
		key := obs[i]
		j := i - 1
		for j >= 0 && lessObs(key, obs[j]) {
			obs[j+1] = obs[j]
			j--
		}
		obs[j+1] = key
	}
}

func mergeSort(obs, scratch []Obs) {
	n := len(obs)
	if n <= 24 {
		insertionSort(obs)
		return
	}
	mid := n / 2
	mergeSort(obs[:mid], scratch[:mid])
	mergeSort(obs[mid:], scratch[mid:])
	if !lessObs(obs[mid], obs[mid-1]) {
		return
	}
	copy(scratch[:mid], obs[:mid])
	i, j, k := 0, mid, 0
	for i < mid && j < n {
		if lessObs(obs[j], scratch[i]) {
			obs[k] = obs[j]
			j++
		} else {
			obs[k] = scratch[i]
			i++
		}
		k++
	}
	for i < mid {
		obs[k] = scratch[i]
		i++
		k++
	}
}
