package metrics

import "math"

// MeanSDSE returns sample mean, sample standard deviation (ddof=1), and standard error of the mean.
func MeanSDSE(vals []float64) (mean, sd, se float64) {
	n := float64(len(vals))
	if len(vals) == 0 {
		return 0, 0, 0
	}
	s := 0.0
	for _, v := range vals {
		s += v
	}
	mean = s / n
	if len(vals) < 2 {
		return mean, 0, 0
	}
	ss := 0.0
	for _, v := range vals {
		d := v - mean
		ss += d * d
	}
	sd = math.Sqrt(ss / (n - 1.0))
	se = sd / math.Sqrt(n)
	return mean, sd, se
}

// PairedT computes one-sided paired t-test statistics for diff = a - b.
func PairedT(a, b []float64) (mean, se, tStat, cohenD float64) {
	n := len(a)
	diff := make([]float64, n)
	for i := 0; i < n; i++ {
		diff[i] = a[i] - b[i]
	}
	var sd float64
	mean, sd, se = MeanSDSE(diff)
	if se > 0 {
		tStat = mean / se
	}
	if sd > 0 {
		cohenD = mean / sd
	}
	return mean, se, tStat, cohenD
}

// TwoSampleT computes Welch's two-sample t-test for a - b (for independent cells of different p).
func TwoSampleT(a, b []float64) (meanDiff, se, tStat, cohenD float64) {
	ma, sda, sea := MeanSDSE(a)
	mb, sdb, seb := MeanSDSE(b)
	meanDiff = ma - mb
	se = math.Sqrt(sea*sea + seb*seb)
	sdPool := math.Sqrt(0.5 * (sda*sda + sdb*sdb))
	if se > 0 {
		tStat = meanDiff / se
	}
	if sdPool > 0 {
		cohenD = meanDiff / sdPool
	}
	return meanDiff, se, tStat, cohenD
}
