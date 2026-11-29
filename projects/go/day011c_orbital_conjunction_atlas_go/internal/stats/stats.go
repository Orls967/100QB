package stats

import (
	"math"
	"sort"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

type SummaryStats struct {
	Mean   float64
	Median float64
	Mad    float64
	Stddev float64
	Ci95Lo float64
	Ci95Hi float64
	MinVal float64
	MaxVal float64
}

func Quantile(vals []float64, q float64) float64 {
	if len(vals) == 0 {
		return 0
	}
	cp := make([]float64, len(vals))
	copy(cp, vals)
	sort.Float64s(cp)
	pos := q * float64(len(cp)-1)
	lo := int(math.Floor(pos))
	hi := int(math.Ceil(pos))
	frac := pos - float64(lo)
	return cp[lo]*(1.0-frac) + cp[hi]*frac
}

func ComputeSummary(vals []float64) SummaryStats {
	var s SummaryStats
	if len(vals) == 0 {
		return s
	}
	sum := 0.0
	s.MinVal = vals[0]
	s.MaxVal = vals[0]
	for _, v := range vals {
		sum += v
		if v < s.MinVal {
			s.MinVal = v
		}
		if v > s.MaxVal {
			s.MaxVal = v
		}
	}
	n := float64(len(vals))
	s.Mean = sum / n
	sq := 0.0
	for _, v := range vals {
		d := v - s.Mean
		sq += d * d
	}
	if len(vals) > 1 {
		s.Stddev = math.Sqrt(sq / (n - 1.0))
	}
	se := s.Stddev / math.Sqrt(n)
	s.Ci95Lo = s.Mean - 1.96*se
	s.Ci95Hi = s.Mean + 1.96*se
	s.Median = Quantile(vals, 0.5)
	devs := make([]float64, len(vals))
	for i, v := range vals {
		devs[i] = math.Abs(v - s.Median)
	}
	s.Mad = Quantile(devs, 0.5)
	return s
}

func ComputeSummaryFp(valsFp []int64) SummaryStats {
	d := make([]float64, len(valsFp))
	for i, v := range valsFp {
		d[i] = float64(v) / float64(config.FpScale)
	}
	return ComputeSummary(d)
}
