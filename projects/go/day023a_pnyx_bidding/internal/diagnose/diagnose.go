package diagnose

import "math"

// MeanBids computes m_j = sum_k sigma[j*B + k] * bMid[k] into pre-allocated mBids[:vCount].
func MeanBids(vCount, bCount int, sigma, bMid, mBids []float64) {
	for j := 0; j < vCount; j++ {
		row := sigma[j*bCount : (j+1)*bCount]
		sum := 0.0
		for k := 0; k < bCount; k++ {
			sum += row[k] * bMid[k]
		}
		mBids[j] = sum
	}
}

// StrategyError computes err = mean_{j >= V/10} |m_j - kappa * v_j|.
func StrategyError(vCount int, mBids, vMid []float64, kappa float64) float64 {
	startJ := vCount / 10
	sum := 0.0
	cnt := 0
	for j := startJ; j < vCount; j++ {
		sum += math.Abs(mBids[j] - kappa*vMid[j])
		cnt++
	}
	if cnt == 0 {
		return 0.0
	}
	return sum / float64(cnt)
}

// OscillationSD computes the sample standard deviation of a slice of recorded err_t values.
func OscillationSD(series []float64) float64 {
	n := len(series)
	if n <= 1 {
		return 0.0
	}
	mean := 0.0
	for _, x := range series {
		mean += x
	}
	mean /= float64(n)
	ss := 0.0
	for _, x := range series {
		d := x - mean
		ss += d * d
	}
	return math.Sqrt(ss / float64(n-1))
}

// IsConverged returns true iff osc < 1e-3 and errMin <= errFinal + 1e-3 (SPEC definition).
func IsConverged(osc, errMin, errFinal float64) bool {
	if math.IsNaN(osc) || math.IsNaN(errMin) || math.IsNaN(errFinal) {
		return false
	}
	return osc < 1e-3 && errMin <= errFinal+1e-3
}

// MonotoneFraction returns the fraction of adjacent value pairs j=0..V-2 with m[j+1] >= m[j] - 1e-12.
func MonotoneFraction(mBids []float64) float64 {
	n := len(mBids)
	if n <= 1 {
		return 1.0
	}
	ok := 0
	for j := 0; j < n-1; j++ {
		if mBids[j+1] >= mBids[j]-1e-12 {
			ok++
		}
	}
	return float64(ok) / float64(n-1)
}

// SellerRevenue computes exact expected seller revenue under symmetric strategy pb and win prob w:
// rev = n * sum_k b_k * pb[k] * w[k] = sum_k b_k * (cdf[k]^n - cdfm[k]^n).
func SellerRevenue(n int, bMid, pb, w []float64) float64 {
	sum := 0.0
	for k := range bMid {
		sum += bMid[k] * pb[k] * w[k]
	}
	return float64(n) * sum
}
