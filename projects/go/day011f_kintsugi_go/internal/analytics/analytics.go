package analytics

import (
	"math"

	"day011f_kintsugi_go/internal/pairs"
	"day011f_kintsugi_go/internal/registry"
)

type FactorLevelSummary struct {
	FactorName     string
	LevelIdx       int
	LevelCode      string
	Count          int
	MeanPreserve   float64
	MeanReject     float64
	MeanCostK      float64
	MeanCapUtil    float64
	MeanRiskImpact float64
	MeanEquityGini float64
}

func ComputeFactorSweep(results []pairs.ScenarioResult, factorName string, nLevels int, extractor func(*pairs.ScenarioResult) int, codes []string) []FactorLevelSummary {
	out := make([]FactorLevelSummary, nLevels)
	for i := 0; i < nLevels; i++ {
		out[i].FactorName = factorName
		out[i].LevelIdx = i
		out[i].LevelCode = codes[i]
	}
	for i := 0; i < len(results); i++ {
		r := &results[i]
		lvl := extractor(r)
		if lvl < 0 || lvl >= nLevels {
			continue
		}
		o := &out[lvl]
		o.Count++
		o.MeanPreserve += r.PreserveRatio
		o.MeanReject += r.RejectRatio
		o.MeanCostK += r.TotalCostK
		o.MeanCapUtil += r.CapUtilRatio
		o.MeanRiskImpact += r.SynthRiskImpact
		o.MeanEquityGini += r.EquityGini
	}
	for i := 0; i < nLevels; i++ {
		if out[i].Count > 0 {
			c := float64(out[i].Count)
			out[i].MeanPreserve /= c
			out[i].MeanReject /= c
			out[i].MeanCostK /= c
			out[i].MeanCapUtil /= c
			out[i].MeanRiskImpact /= c
			out[i].MeanEquityGini /= c
		}
	}
	return out
}

func ComputePolicyPareto(results []pairs.ScenarioResult) []bool {
	codes := make([]string, registry.NumPolicy)
	for p := 0; p < registry.NumPolicy; p++ {
		codes[p] = registry.Policies[p].Code
	}
	stats := ComputeFactorSweep(results, "policy", registry.NumPolicy, func(r *pairs.ScenarioResult) int { return r.PolID }, codes)
	pareto := make([]bool, registry.NumPolicy)
	for i := 0; i < registry.NumPolicy; i++ {
		dom := false
		for j := 0; j < registry.NumPolicy; j++ {
			if stats[j].MeanPreserve >= stats[i].MeanPreserve && stats[j].MeanCostK <= stats[i].MeanCostK &&
				(stats[j].MeanPreserve > stats[i].MeanPreserve || stats[j].MeanCostK < stats[i].MeanCostK) {
				dom = true
				break
			}
		}
		pareto[i] = !dom
	}
	return pareto
}

func ComputeEcosystemDispersion(vals *[registry.NumEcosystems]float64) (minV, maxV, meanV, stdV float64) {
	minV = vals[0]
	maxV = vals[0]
	sum := 0.0
	for i := 0; i < registry.NumEcosystems; i++ {
		if vals[i] < minV {
			minV = vals[i]
		}
		if vals[i] > maxV {
			maxV = vals[i]
		}
		sum += vals[i]
	}
	meanV = sum / float64(registry.NumEcosystems)
	vr := 0.0
	for i := 0; i < registry.NumEcosystems; i++ {
		d := vals[i] - meanV
		vr += d * d
	}
	stdV = math.Sqrt(vr / float64(registry.NumEcosystems-1))
	return minV, maxV, meanV, stdV
}
