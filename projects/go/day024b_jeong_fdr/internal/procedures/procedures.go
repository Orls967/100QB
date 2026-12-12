package procedures

// PIdx pairs a p-value with its original hypothesis index for stable sorting.
type PIdx struct {
	P   float64
	Idx int
}

// SortPIdx sorts items in-place by P ascending, breaking ties by Idx ascending (zero alloc).
func SortPIdx(items, scratch []PIdx) {
	n := len(items)
	if n <= 32 {
		insertionSort(items)
		return
	}
	mergeSort(items, scratch)
}

func lessPIdx(a, b PIdx) bool {
	if a.P != b.P {
		return a.P < b.P
	}
	return a.Idx < b.Idx
}

func insertionSort(items []PIdx) {
	for i := 1; i < len(items); i++ {
		key := items[i]
		j := i - 1
		for j >= 0 && lessPIdx(key, items[j]) {
			items[j+1] = items[j]
			j--
		}
		items[j+1] = key
	}
}

func mergeSort(items, scratch []PIdx) {
	n := len(items)
	if n <= 24 {
		insertionSort(items)
		return
	}
	mid := n / 2
	mergeSort(items[:mid], scratch[:mid])
	mergeSort(items[mid:], scratch[mid:])
	if !lessPIdx(items[mid], items[mid-1]) {
		return
	}
	copy(scratch[:mid], items[:mid])
	i, j, k := 0, mid, 0
	for i < mid && j < n {
		if lessPIdx(items[j], scratch[i]) {
			items[k] = items[j]
			j++
		} else {
			items[k] = scratch[i]
			i++
		}
		k++
	}
	for i < mid {
		items[k] = scratch[i]
		i++
		k++
	}
}

// HarmonicNumber returns c_m = sum_{i=1}^m 1/i for Benjamini-Yekutieli.
func HarmonicNumber(m int) float64 {
	s := 0.0
	for i := 1; i <= m; i++ {
		s += 1.0 / float64(i)
	}
	return s
}

// BHCount returns the number of rejections k* = max{k : p_(k) <= k*q/m} on sorted p-values.
func BHCount(sorted []PIdx, q float64) int {
	m := len(sorted)
	mf := float64(m)
	for k := m; k >= 1; k-- {
		if sorted[k-1].P <= float64(k)*q/mf {
			return k
		}
	}
	return 0
}

// BHCountDirect computes k* via an O(m^2) scan checking every k from 1..m (for A1).
func BHCountDirect(pVals []float64, q float64) int {
	m := len(pVals)
	mf := float64(m)
	kBest := 0
	for k := 1; k <= m; k++ {
		thr := float64(k) * q / mf
		cnt := 0
		for _, p := range pVals {
			if p <= thr {
				cnt++
			}
		}
		if cnt >= k {
			kBest = k
		}
	}
	return kBest
}

// BHAdjusted fills adjOut[:m] in sorted order using backward cumulative minimum.
func BHAdjusted(sorted []PIdx, adjOut []float64) {
	m := len(sorted)
	if m == 0 {
		return
	}
	mf := float64(m)
	cur := 1.0
	for i := m - 1; i >= 0; i-- {
		val := mf * sorted[i].P / float64(i+1)
		if val < cur {
			cur = val
		}
		adjOut[i] = cur
	}
}

// BHAdjustedDirect computes adj_(i) = min_{j >= i} min(1, m*p_(j)/j) in O(m^2) (for A2).
func BHAdjustedDirect(sorted []PIdx, adjOut []float64) {
	m := len(sorted)
	mf := float64(m)
	for i := 0; i < m; i++ {
		best := 1.0
		for j := i; j < m; j++ {
			v := mf * sorted[j].P / float64(j+1)
			if v < best {
				best = v
			}
		}
		adjOut[i] = best
	}
}

// HolmCount returns the number of rejections under Holm's step-down procedure on sorted p-values.
func HolmCount(sorted []PIdx, q float64) int {
	m := len(sorted)
	for i := 0; i < m; i++ {
		if sorted[i].P > q/float64(m-i) {
			return i
		}
	}
	return m
}

// BonferroniCount returns the number of rejections with p <= q/m on sorted p-values.
func BonferroniCount(sorted []PIdx, q float64) int {
	m := len(sorted)
	thr := q / float64(m)
	cnt := 0
	for i := 0; i < m; i++ {
		if sorted[i].P <= thr {
			cnt++
		} else {
			break
		}
	}
	return cnt
}

// StoreyPi0 returns Storey's conservative null proportion estimate at lambda=0.5 (capped at 1).
func StoreyPi0(pVals []float64) float64 {
	m := len(pVals)
	cnt := 0
	for _, p := range pVals {
		if p > 0.5 {
			cnt++
		}
	}
	est := float64(cnt+1) / (0.5 * float64(m))
	if est > 1.0 {
		return 1.0
	}
	return est
}
