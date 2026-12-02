package stats

import (
	"math"
	"sort"
)

type EstSummary struct {
	N           int
	Mean        float64
	SEMean      float64
	Variance    float64
	SEVar       float64
	Bias        float64
	RMSE        float64
	Q05Err      float64
	Q50Err      float64
	Q95Err      float64
	CICoverage  float64
	AllFinite   bool
	HasVariance bool
}

func Summarize(vals []float64, ivTrue float64, ciCoverCount int) EstSummary {
	n := len(vals)
	nf := float64(n)
	allFinite := true
	sum := 0.0
	for _, v := range vals {
		if math.IsNaN(v) || math.IsInf(v, 0) {
			allFinite = false
		}
		sum += v
	}
	mean := sum / nf
	var m2, m4 float64
	for _, v := range vals {
		d := v - mean
		d2 := d * d
		m2 += d2
		m4 += d2 * d2
	}
	variance := m2 / float64(n-1)
	seMean := math.Sqrt(variance / nf)
	// Asymptotic SE of sample variance: sqrt((mu4 - var^2)/n)
	mu4 := m4 / nf
	varOfVar := (mu4 - variance*variance) / nf
	if varOfVar < 0.0 {
		varOfVar = 0.0
	}
	seVar := math.Sqrt(varOfVar)

	bias := mean - ivTrue
	rmse := math.Sqrt(bias*bias + variance)

	errs := make([]float64, n)
	for i, v := range vals {
		errs[i] = v - ivTrue
	}
	sort.Float64s(errs)
	q05 := errs[int(0.05*nf)]
	q50 := errs[int(0.50*nf)]
	q95 := errs[int(0.95*nf)]

	return EstSummary{
		N:           n,
		Mean:        mean,
		SEMean:      seMean,
		Variance:    variance,
		SEVar:       seVar,
		Bias:        bias,
		RMSE:        rmse,
		Q05Err:      q05,
		Q50Err:      q50,
		Q95Err:      q95,
		CICoverage:  float64(ciCoverCount) / nf,
		AllFinite:   allFinite,
		HasVariance: seMean > 1e-15,
	}
}

type PairedResult struct {
	MeanDiff float64
	SEDiff   float64
	TStat    float64
	CohensD  float64
	Status   string // "ok" | "hampa"
}

func PairedTest(diffs []float64) PairedResult {
	n := len(diffs)
	nf := float64(n)
	sum := 0.0
	for _, d := range diffs {
		sum += d
	}
	mean := sum / nf
	ss := 0.0
	for _, d := range diffs {
		x := d - mean
		ss += x * x
	}
	sd := math.Sqrt(ss / float64(n-1))
	se := sd / math.Sqrt(nf)
	if se < 1e-15 {
		return PairedResult{MeanDiff: mean, SEDiff: se, Status: "hampa"}
	}
	t := mean / se
	d := 0.0
	if sd > 1e-15 {
		d = mean / sd
	}
	st := "ok"
	if math.Abs(t) > 1e3 || math.Abs(d) > 50.0 {
		st = "hampa"
	}
	return PairedResult{
		MeanDiff: mean,
		SEDiff:   se,
		TStat:    t,
		CohensD:  d,
		Status:   st,
	}
}
