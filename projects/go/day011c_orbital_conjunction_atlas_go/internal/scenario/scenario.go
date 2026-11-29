package scenario

import (
	"fmt"
	"sync"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type SentinelDef struct {
	Idx        int
	ID         string
	Label      string
	BaseParams sim.ScenarioParams
}

type CrnRecord struct {
	SentinelIdx int
	CoordPolicy int
	Rep         int
	RiskFp      int64
	FuelFp      int64
	PostCamFp   int64
	NavAvailFp  int64
}

func BuildFactorialJobs(small bool) []sim.ScenarioParams {
	capHint := config.NumScenarios
	if small {
		capHint = 256
	}
	jobs := make([]sim.ScenarioParams, 0, capHint)
	idx := 0
	for ep := 0; ep < config.NumEncProfiles; ep++ {
		for wr := 0; wr < config.NumWeatherReg; wr++ {
			for ul := 0; ul < config.NumUncertLevels; ul++ {
				for fb := 0; fb < config.NumFuelBudgets; fb++ {
					for cp := 0; cp < config.NumCoordPolicies; cp++ {
						for tm := 0; tm < config.NumTrafficMixes; tm++ {
							if small && idx%160 != 0 {
								idx++
								continue
							}
							jobs = append(jobs, sim.ScenarioParams{
								ScNum:       idx,
								ScenarioID:  fmt.Sprintf("sc_%05d", idx),
								EncProfile:  ep,
								WeatherReg:  wr,
								UncertLevel: ul,
								FuelBudget:  fb,
								CoordPolicy: cp,
								TrafficMix:  tm,
								Seed:        0x11C000000000 + uint64(idx)*10007,
							})
							idx++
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
			ScNum:       i,
			ScenarioID:  id,
			EncProfile:  1 + (i % 7),
			WeatherReg:  1 + (i % 4),
			UncertLevel: i % config.NumUncertLevels,
			FuelBudget:  (i / 2) % config.NumFuelBudgets,
			CoordPolicy: i % config.NumCoordPolicies,
			TrafficMix:  i % config.NumTrafficMixes,
			Seed:        0x5E471E11C00 + uint64(i)*7919,
		}
		label := fmt.Sprintf("%s_%s", config.EncProfiles[p.EncProfile].Code, config.WeatherNames[p.WeatherReg])
		if i == 31 {
			label = "ZeroManeuverControl"
			p.EncProfile = 0
			p.WeatherReg = 0
		}
		out[i] = SentinelDef{Idx: i, ID: id, Label: label, BaseParams: p}
	}
	return out
}

func RunCrnEnsemble(sentinels []SentinelDef, reps, workers int) []CrnRecord {
	nSent := len(sentinels)
	total := nSent * reps * config.NumCoordPolicies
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
					for cp := 0; cp < config.NumCoordPolicies; cp++ {
						p := sentinels[si].BaseParams
						p.CoordPolicy = cp
						p.Seed = commonSeed
						res := sim.SimulateScenario(p, reg, &scratch, nil)
						idx := (si*reps+r)*config.NumCoordPolicies + cp
						out[idx] = CrnRecord{
							SentinelIdx: sentinels[si].Idx,
							CoordPolicy: cp,
							Rep:         r,
							RiskFp:      res.AccumulatedRiskFp,
							FuelFp:      res.FuelUsedFp,
							PostCamFp:   res.PostCamRiskFp,
							NavAvailFp:  res.E7NavServiceAvailFp,
						}
					}
				}
			}
		}(sStart, sEnd)
	}
	wg.Wait()
	return out
}
