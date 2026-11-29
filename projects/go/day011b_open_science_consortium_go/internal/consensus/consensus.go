package consensus

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stats"
)

type CoordConsensusSummary struct {
	CoordIncent       int
	Code              string
	Count             int
	MeanConsensusStep float64
	MedianStep        float64
	MadStep           float64
	MeanTransfer      float64
	ConvergedPct      float64
}

func SummarizeCoordConsensus(results []sim.ScenarioResult) []CoordConsensusSummary {
	out := make([]CoordConsensusSummary, config.NumCoordIncent)
	for ci := 0; ci < config.NumCoordIncent; ci++ {
		steps := make([]float64, 0, len(results)/4+1)
		var trSum float64
		conv := 0
		for i := range results {
			r := &results[i]
			if r.CoordIncent == ci {
				st := float64(r.ConsensusStepFp) / float64(config.FpScale)
				steps = append(steps, st)
				trSum += float64(r.CrossEcoTransferFp) / float64(config.FpScale)
				if st < float64(config.NumSteps) {
					conv++
				}
			}
		}
		summary := stats.ComputeSummary(steps)
		d := float64(len(steps))
		if d == 0 {
			d = 1
		}
		out[ci] = CoordConsensusSummary{
			CoordIncent:       ci,
			Code:              config.CoordIncentNames[ci],
			Count:             len(steps),
			MeanConsensusStep: summary.Mean,
			MedianStep:        summary.Median,
			MadStep:           summary.Mad,
			MeanTransfer:      trSum / d,
			ConvergedPct:      float64(conv) / d,
		}
	}
	return out
}

func FormatCoordConsensusCSV(rows []CoordConsensusSummary) string {
	var sb strings.Builder
	sb.WriteString("coord_incent,code,count,mean_consensus_step,median_step,mad_step,mean_transfer,converged_pct\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",
			r.CoordIncent, r.Code, r.Count, r.MeanConsensusStep, r.MedianStep, r.MadStep, r.MeanTransfer, r.ConvergedPct))
	}
	return sb.String()
}
