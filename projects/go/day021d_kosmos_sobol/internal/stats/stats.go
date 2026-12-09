package stats

import (
	"math"
	"sort"
)

// MeanStdVar computes the sample mean, sample standard deviation, sample variance,
// and standard error of the mean for a slice of replicate estimates.
func MeanStdVar(vals []float64) (mean, sd, variance, se float64) {
	n := float64(len(vals))
	if len(vals) == 0 {
		return 0, 0, 0, 0
	}
	sum := 0.0
	for _, v := range vals {
		sum += v
	}
	mean = sum / n
	if len(vals) < 2 {
		return mean, 0, 0, 0
	}
	ss := 0.0
	for _, v := range vals {
		d := v - mean
		ss += d * d
	}
	variance = ss / (n - 1.0)
	sd = math.Sqrt(variance)
	se = sd / math.Sqrt(n)
	return mean, sd, variance, se
}

// GainCI computes gain = varMC / varRQMC and an approximate log-normal/F-based
// two-sided confidence interval [ciLow, ciHigh] at critical value zCrit.
func GainCI(varMC, varRQMC float64, rMC, rRQMC int, zCrit float64) (gain, ciLow, ciHigh float64) {
	if varRQMC <= 0 {
		if varMC <= 0 {
			return 1.0, 1.0, 1.0
		}
		return math.Inf(1), math.Inf(1), math.Inf(1)
	}
	gain = varMC / varRQMC
	if gain <= 0 || rMC < 2 || rRQMC < 2 {
		return gain, gain, gain
	}
	seLog := math.Sqrt(2.0/float64(rMC-1) + 2.0/float64(rRQMC-1))
	logG := math.Log(gain)
	ciLow = math.Exp(logG - zCrit*seLog)
	ciHigh = math.Exp(logG + zCrit*seLog)
	return gain, ciLow, ciHigh
}

// OLSLogLogSlope computes the ordinary least squares slope of log(y) vs log(n).
func OLSLogLogSlope(ns []int, ys []float64) float64 {
	if len(ns) < 2 || len(ns) != len(ys) {
		return 0
	}
	var sumX, sumY float64
	valid := 0
	xs := make([]float64, 0, len(ns))
	lys := make([]float64, 0, len(ns))
	for i := range ns {
		if ns[i] <= 0 || ys[i] <= 0 {
			continue
		}
		lx := math.Log(float64(ns[i]))
		ly := math.Log(ys[i])
		xs = append(xs, lx)
		lys = append(lys, ly)
		sumX += lx
		sumY += ly
		valid++
	}
	if valid < 2 {
		return 0
	}
	mx := sumX / float64(valid)
	my := sumY / float64(valid)
	var num, den float64
	for i := 0; i < valid; i++ {
		dx := xs[i] - mx
		dy := lys[i] - my
		num += dx * dy
		den += dx * dx
	}
	if den == 0 {
		return 0
	}
	return num / den
}

func averageRanks(vals []float64) []float64 {
	n := len(vals)
	idx := make([]int, n)
	for i := range idx {
		idx[i] = i
	}
	sort.Slice(idx, func(i, j int) bool {
		return vals[idx[i]] < vals[idx[j]]
	})
	ranks := make([]float64, n)
	i := 0
	for i < n {
		j := i + 1
		for j < n && vals[idx[j]] == vals[idx[i]] {
			j++
		}
		avgRank := 0.5*float64(i+j-1) + 1.0
		for k := i; k < j; k++ {
			ranks[idx[k]] = avgRank
		}
		i = j
	}
	return ranks
}

// SpearmanRankCorr computes the Spearman rank correlation between x and y.
func SpearmanRankCorr(x, y []float64) float64 {
	n := len(x)
	if n < 2 || n != len(y) {
		return 0
	}
	rx := averageRanks(x)
	ry := averageRanks(y)
	var sumX, sumY float64
	for i := 0; i < n; i++ {
		sumX += rx[i]
		sumY += ry[i]
	}
	mx := sumX / float64(n)
	my := sumY / float64(n)
	var num, dx2, dy2 float64
	for i := 0; i < n; i++ {
		dx := rx[i] - mx
		dy := ry[i] - my
		num += dx * dy
		dx2 += dx * dx
		dy2 += dy * dy
	}
	if dx2 == 0 || dy2 == 0 {
		return 0
	}
	return num / math.Sqrt(dx2*dy2)
}
