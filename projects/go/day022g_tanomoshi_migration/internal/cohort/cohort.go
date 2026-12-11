package cohort

import (
	"math"
	"sort"
	"tanomoshi/internal/rng"
)

func lgamma(x float64) float64 {
	v, _ := math.Lgamma(x)
	return v
}

// Binomial draws from Binomial(n, p) using exact inversion for n*p < 10
// and Hormann (1993) BTRS transformed rejection for n*p >= 10.
func Binomial(n int64, p float64, r *rng.Xoshiro256PP) int64 {
	if n <= 0 || p <= 0 {
		return 0
	}
	if p >= 1 {
		return n
	}
	flipped := false
	if p > 0.5 {
		p = 1.0 - p
		flipped = true
	}

	var res int64
	np := float64(n) * p
	if np < 10.0 {
		// Exact CDF inversion
		q := 1.0 - p
		odds := p / q
		prob := math.Exp(float64(n) * math.Log(q))
		cdf := prob
		u := r.Float64()
		var k int64
		for u > cdf && k < n {
			prob *= float64(n-k) / float64(k+1) * odds
			cdf += prob
			k++
			if prob < 1e-300 && k > int64(np)+50 {
				break
			}
		}
		res = k
	} else {
		// Hormann (1993) BTRS
		spq := math.Sqrt(float64(n) * p * (1.0 - p))
		b := 1.15 + 2.53*spq
		a := -0.0873 + 0.0248*b + 0.01*p
		c := np + 0.5
		vr := 0.92 - 4.2/b
		alpha := (2.83 + 5.1/b) * spq
		odds := p / (1.0 - p)
		logOdds := math.Log(odds)
		m := int64(math.Floor(float64(n+1) * p))
		lgM := lgamma(float64(m + 1))
		lgNM := lgamma(float64(n-m+1))

		for {
			u := r.Float64() - 0.5
			v := r.Float64()
			if v <= 0 {
				continue
			}
			us := 0.5 - math.Abs(u)
			if us <= 0 {
				continue
			}
			kf := math.Floor((2.0*a/us+b)*u + c)
			if kf < 0 || kf > float64(n) {
				continue
			}
			km := int64(kf)
			if us >= 0.07 && v <= vr {
				res = km
				break
			}
			lv := math.Log(v * alpha / (a/(us*us) + b))
			logAccept := lgM + lgNM - lgamma(float64(km+1)) - lgamma(float64(n-km+1)) + float64(km-m)*logOdds
			if lv <= logAccept {
				res = km
				break
			}
		}
	}

	if flipped {
		return n - res
	}
	return res
}

// MultinomialRow draws counts ~ Multinomial(n, probs) via sequential binomials.
func MultinomialRow(n int64, probs []float64, counts []int64, r *rng.Xoshiro256PP) {
	k := len(probs)
	rem := n
	remP := 0.0
	for j := 0; j < k; j++ {
		remP += probs[j]
	}
	for j := 0; j < k-1; j++ {
		if rem <= 0 || remP <= 0 {
			counts[j] = 0
			continue
		}
		pj := probs[j] / remP
		if pj < 0 {
			pj = 0
		} else if pj > 1 {
			pj = 1
		}
		c := Binomial(rem, pj, r)
		counts[j] = c
		rem -= c
		remP -= probs[j]
	}
	counts[k-1] = rem
}

// SampleCohortMatrix samples a K x K transition matrix P_hat from N debtors per live row.
func SampleCohortMatrix(n int64, popP []float64, k int, r *rng.Xoshiro256PP, outP []float64, counts []int64) {
	invN := 1.0 / float64(n)
	for i := 0; i < k-1; i++ {
		MultinomialRow(n, popP[i*k:i*k+k], counts[:k], r)
		for j := 0; j < k; j++ {
			outP[i*k+j] = float64(counts[j]) * invN
		}
	}
	for j := 0; j < k-1; j++ {
		outP[(k-1)*k+j] = 0
	}
	outP[(k-1)*k+(k-1)] = 1.0
}

type remItem struct {
	idx  int
	frac float64
}

// LargestRemainderRow rounds N * probs to integer counts summing to N.
func LargestRemainderRow(n int64, probs []float64, counts []int64) {
	k := len(probs)
	var sum int64
	items := make([]remItem, k)
	for j := 0; j < k; j++ {
		exact := float64(n) * probs[j]
		fl := math.Floor(exact)
		counts[j] = int64(fl)
		sum += counts[j]
		items[j] = remItem{idx: j, frac: exact - fl}
	}
	rem := int(n - sum)
	if rem > 0 {
		sort.Slice(items, func(a, b int) bool {
			if items[a].frac != items[b].frac {
				return items[a].frac > items[b].frac
			}
			return items[a].idx < items[b].idx
		})
		for t := 0; t < rem && t < k; t++ {
			counts[items[t].idx]++
		}
	}
}

// RoundingMatrix builds the deterministic largest-remainder matrix for cohort size N.
func RoundingMatrix(n int64, popP []float64, k int, outP []float64, counts []int64) {
	invN := 1.0 / float64(n)
	for i := 0; i < k-1; i++ {
		LargestRemainderRow(n, popP[i*k:i*k+k], counts[:k])
		for j := 0; j < k; j++ {
			outP[i*k+j] = float64(counts[j]) * invN
		}
	}
	for j := 0; j < k-1; j++ {
		outP[(k-1)*k+j] = 0
	}
	outP[(k-1)*k+(k-1)] = 1.0
}
