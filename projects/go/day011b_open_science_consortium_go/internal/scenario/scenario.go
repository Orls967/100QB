package scenario

import (
	"fmt"
	"sync"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type SentinelDef struct {
	Idx        int
	ID         string
	Label      string
	BaseParams sim.ScenarioParams
}

type CrnRecord struct {
	SentinelIdx int
	DataPolicy  int
	Rep         int
	RepeatFp    int64
	FalsePosFp  int64
	ConsensusFp int64
	TransferFp  int64
	CostFp      int64
}

func BuildFactorialJobs(small bool) []sim.ScenarioParams {
	capHint := config.NumScenarios
	if small {
		capHint = 256
	}
	jobs := make([]sim.ScenarioParams, 0, capHint)
	idx := 0
	for ch := 0; ch < config.NumChallenges; ch++ {
		for nr := 0; nr < config.NumNoiseRegimes; nr++ {
			for fd := 0; fd < config.NumFundingDists; fd++ {
				for rl := 0; rl < config.NumReviewerLoads; rl++ {
					for dp := 0; dp < config.NumDataPolicies; dp++ {
						for rb := 0; rb < config.NumReplBudgets; rb++ {
							for ci := 0; ci < config.NumCoordIncent; ci++ {
								if small && idx%120 != 0 {
									idx++
									continue
								}
								jobs = append(jobs, sim.ScenarioParams{
									ScNum:        idx,
									ScenarioID:   fmt.Sprintf("sc_%05d", idx),
									Challenge:    ch,
									NoiseRegime:  nr,
									FundingDist:  fd,
									ReviewerLoad: rl,
									DataPolicy:   dp,
									ReplBudget:   rb,
									CoordIncent:  ci,
									Seed:         0x11B000000000 + uint64(idx)*10007,
								})
								idx++
							}
						}
					}
				}
			}
		}
	}
	return jobs
}

func RunFactorial(jobs []sim.ScenarioParams, workers int) []sim.ScenarioResult {
	n := len(jobs)
	results := make([]sim.ScenarioResult, n)
	if n == 0 {
		return results
	}
	w := workers
	if w < 1 {
		w = 1
	}
	if w > n {
		w = n
	}
	reg := &registry.CanonicalRegistry

	if w == 1 {
		var scratch sim.SimScratch
		for i := 0; i < n; i++ {
			results[i] = sim.SimulateScenario(jobs[i], reg, &scratch, nil)
		}
		return results
	}

	var wg sync.WaitGroup
	wg.Add(w)
	for tid := 0; tid < w; tid++ {
		start := (n * tid) / w
		end := (n * (tid + 1)) / w
		go func(s, e int) {
			defer wg.Done()
			var scratch sim.SimScratch
			for i := s; i < e; i++ {
				results[i] = sim.SimulateScenario(jobs[i], reg, &scratch, nil)
			}
		}(start, end)
	}
	wg.Wait()
	return results
}

func BuildSentinels32() []SentinelDef {
	out := make([]SentinelDef, config.NumSentinels)
	for i := 0; i < config.NumSentinels; i++ {
		id := fmt.Sprintf("SN%02d", i)
		p := sim.ScenarioParams{
			ScNum:        i,
			ScenarioID:   id,
			Challenge:    1 + (i % 7),
			NoiseRegime:  1 + (i % 4),
			FundingDist:  (i / 4) % config.NumFundingDists,
			ReviewerLoad: (i / 3) % config.NumReviewerLoads,
			DataPolicy:   i % config.NumDataPolicies,
			ReplBudget:   i % config.NumReplBudgets,
			CoordIncent:  (i / 2) % config.NumCoordIncent,
			Seed:         0x5E471E11B00 + uint64(i)*7919,
		}
		label := fmt.Sprintf("%s_%s", config.Challenges[p.Challenge].Code, config.NoiseRegimeNames[p.NoiseRegime])
		if i == 31 {
			label = "ZeroNoiseControl"
			p.Challenge = 0
			p.NoiseRegime = 0
		}
		out[i] = SentinelDef{Idx: i, ID: id, Label: label, BaseParams: p}
	}
	return out
}

func RunCrnEnsemble(sentinels []SentinelDef, reps, workers int) []CrnRecord {
	nSent := len(sentinels)
	total := nSent * reps * config.NumDataPolicies
	out := make([]CrnRecord, total)
	w := workers
	if w < 1 {
		w = 1
	}
	if w > nSent {
		w = nSent
	}
	reg := &registry.CanonicalRegistry

	var wg sync.WaitGroup
	wg.Add(w)
	for tid := 0; tid < w; tid++ {
		sStart := (nSent * tid) / w
		sEnd := (nSent * (tid + 1)) / w
		go func(ss, se int) {
			defer wg.Done()
			var scratch sim.SimScratch
			for si := ss; si < se; si++ {
				for r := 0; r < reps; r++ {
					commonSeed := sentinels[si].BaseParams.Seed ^ (uint64(r+1) * 0xBF58476D1CE4E5B9)
					for dp := 0; dp < config.NumDataPolicies; dp++ {
						p := sentinels[si].BaseParams
						p.DataPolicy = dp
						p.Seed = commonSeed
						res := sim.SimulateScenario(p, reg, &scratch, nil)
						idx := (si*reps+r)*config.NumDataPolicies + dp
						out[idx] = CrnRecord{
							SentinelIdx: sentinels[si].Idx,
							DataPolicy:  dp,
							Rep:         r,
							RepeatFp:    res.RepeatabilityFp,
							FalsePosFp:  res.FalsePositiveFp,
							ConsensusFp: res.ConsensusStepFp,
							TransferFp:  res.CrossEcoTransferFp,
							CostFp:      res.CostFp,
						}
					}
				}
			}
		}(sStart, sEnd)
	}
	wg.Wait()
	return out
}
