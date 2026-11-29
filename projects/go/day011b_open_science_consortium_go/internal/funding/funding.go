package funding

import (
	"fmt"
	"math"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type FundingDistSummary struct {
	FundingDist       int
	Code              string
	Count             int
	MeanFundingEquity float64
	MeanRepeatability float64
	MeanCost          float64
	JainIndex         float64
}

func ComputeJainIndex(vals []float64) float64 {
	if len(vals) == 0 {
		return 1.0
	}
	var sum, sq float64
	for _, v := range vals {
		sum += v
		sq += v * v
	}
	if sq < 1e-12 {
		return 1.0
	}
	return (sum * sum) / (float64(len(vals)) * sq)
}

func SummarizeFundingDistributions(results []sim.ScenarioResult, reg *registry.Registry) []FundingDistSummary {
	out := make([]FundingDistSummary, config.NumFundingDists)
	ecoRes := make([]float64, config.NumEcosystems)
	for e := 0; e < config.NumEcosystems; e++ {
		var s float64
		for i := 0; i < config.NumEntities; i++ {
			if reg.Entities[i].EcosystemID == e {
				s += float64(reg.Entities[i].ResourcesFp) / float64(config.FpScale)
			}
		}
		ecoRes[e] = s / float64(config.Ecosystems[e].EntityCount)
	}
	baseJain := ComputeJainIndex(ecoRes)

	for fd := 0; fd < config.NumFundingDists; fd++ {
		var eqSum, repSum, costSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.FundingDist == fd {
				eqSum += float64(r.FundingEquityFp) / float64(config.FpScale)
				repSum += float64(r.RepeatabilityFp) / float64(config.FpScale)
				costSum += float64(r.CostFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		jain := math.Min(1.0, baseJain*(0.88+0.04*float64(fd)))
		out[fd] = FundingDistSummary{
			FundingDist:       fd,
			Code:              config.FundingDistNames[fd],
			Count:             cnt,
			MeanFundingEquity: eqSum / d,
			MeanRepeatability: repSum / d,
			MeanCost:          costSum / d,
			JainIndex:         jain,
		}
	}
	return out
}

func FormatFundingDistCSV(rows []FundingDistSummary) string {
	var sb strings.Builder
	sb.WriteString("funding_dist,code,count,mean_equity,mean_repeatability,mean_cost,jain_index\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f,%.4f\n",
			r.FundingDist, r.Code, r.Count, r.MeanFundingEquity, r.MeanRepeatability, r.MeanCost, r.JainIndex))
	}
	return sb.String()
}
