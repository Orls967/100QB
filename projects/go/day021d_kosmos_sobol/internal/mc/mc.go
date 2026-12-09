package mc

import (
	"math"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/normal"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/paths"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/payoffs"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/rng"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/sobol"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/stats"
)

// CellSpec defines a single simulation cell in the experiment grid.
type CellSpec struct {
	ID           int
	Integrand    string  // "GEO", "ARI", "PRD", "ODD"
	Dim          int
	Construction string  // "standard", "bridge", "pca", "na"
	Gamma        float64 // used for PRD
	Method       string  // "MC", "RQMC", "PLACEBO_IID"
	N            int
	R            int
	IsRatePoint  bool // true if part of N=2^10..2^13 convergence rate sweep
}

// CellResult holds the aggregated statistics across R replications for a CellSpec.
type CellResult struct {
	Spec     CellSpec `json:"spec"`
	Mean     float64  `json:"mean"`
	SD       float64  `json:"sd"`
	Variance float64  `json:"variance"`
	SE       float64  `json:"se"`
	RMSE     float64  `json:"rmse"`
	Anchor   float64  `json:"anchor"`
	HasExact bool     `json:"has_exact"`
	ZScore   float64  `json:"z_score"`
	CohenD   float64  `json:"cohen_d"`
}

func deriveCellRepSeed(baseSeed uint64, cellID, rep int) uint64 {
	sm := rng.NewSplitMix64(baseSeed ^ (uint64(cellID+1) * 0x9e3779b97f4a7c15) ^ (uint64(rep+1) * 0xbf58476d1ce4e5b9))
	return sm.Next()
}

// RunCell executes a single CellSpec deterministically using only cellID-derived seeds
// and read-only shared Sobol table / path builder.
func RunCell(
	spec CellSpec,
	baseSeed uint64,
	sobolTable *sobol.Table,
	builder *paths.Builder,
	opt payoffs.OptionParams,
	prdA0 float64,
) CellResult {
	d := spec.Dim
	repMeans := make([]float64, spec.R)
	u := make([]float64, d)
	z := make([]float64, d)
	w := make([]float64, d)
	shift := make([]uint32, d)

	for rep := 0; rep < spec.R; rep++ {
		repSeed := deriveCellRepSeed(baseSeed, spec.ID, rep)
		gen := rng.NewXoshiro256PP(repSeed)

		var stream *sobol.Stream
		if spec.Method == "RQMC" {
			for j := 0; j < d; j++ {
				shift[j] = uint32(gen.NextUint64() >> 32)
			}
			stream = sobol.NewStream(sobolTable, d, shift)
		}

		sum := 0.0
		for i := 0; i < spec.N; i++ {
			if spec.Method == "RQMC" {
				stream.Next(u)
			} else {
				for j := 0; j < d; j++ {
					u[j] = gen.NextFloat64()
				}
			}

			switch spec.Integrand {
			case "PRD":
				sum += payoffs.PRD(u, spec.Gamma, prdA0)
			case "ODD":
				for j := 0; j < d; j++ {
					z[j] = normal.InvCDF(u[j])
				}
				sum += payoffs.ODD(z)
			case "GEO":
				for j := 0; j < d; j++ {
					z[j] = normal.InvCDF(u[j])
				}
				builder.Generate(z, w)
				g, _ := payoffs.AsianPayoffs(w, opt)
				sum += g
			case "ARI":
				for j := 0; j < d; j++ {
					z[j] = normal.InvCDF(u[j])
				}
				builder.Generate(z, w)
				_, a := payoffs.AsianPayoffs(w, opt)
				sum += a
			}
		}
		repMeans[rep] = sum / float64(spec.N)
	}

	mean, sd, variance, se := stats.MeanStdVar(repMeans)

	var anchor float64
	hasExact := true
	switch spec.Integrand {
	case "GEO":
		anchor = payoffs.GeoExact(d, opt)
	case "PRD":
		anchor = 1.0
	case "ODD":
		anchor = 0.0
	case "ARI":
		hasExact = false
	}

	rmse := 0.0
	zScore := 0.0
	cohenD := 0.0
	if hasExact {
		var sqErr float64
		for _, m := range repMeans {
			diff := m - anchor
			sqErr += diff * diff
		}
		rmse = math.Sqrt(sqErr / float64(spec.R))
		if se > 0 {
			zScore = (mean - anchor) / se
		}
		if sd > 0 {
			cohenD = (mean - anchor) / sd
		}
	}

	return CellResult{
		Spec:     spec,
		Mean:     mean,
		SD:       sd,
		Variance: variance,
		SE:       se,
		RMSE:     rmse,
		Anchor:   anchor,
		HasExact: hasExact,
		ZScore:   zScore,
		CohenD:   cohenD,
	}
}
