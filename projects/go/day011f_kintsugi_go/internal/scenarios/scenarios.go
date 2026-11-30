package scenarios

import (
	"fmt"
	"math"
	"sync"

	"day011f_kintsugi_go/internal/pairs"
	"day011f_kintsugi_go/internal/registry"
	"day011f_kintsugi_go/internal/rng"
)

type ScenarioJob struct {
	ScID   uint32
	DisID  int
	QualID int
	CostID int
	CapID  int
	ContID int
	PolID  int
}

type PolicyCRNSummary struct {
	PolicyID         int
	PolicyCode       string
	NEvals           int
	MeanPreserve     float64
	CI95HalfWidth    float64
	DiffVsCtrl       float64
	DiffSE           float64
	DiffCI95         float64
	TStat            float64
	SignificantGe3SE bool
}

type CRNStudyResult struct {
	NumSentinels int
	Reps         int
	TotalEvals   int
	Policies     [registry.NumPolicy]PolicyCRNSummary
}

func BuildFactorialJobs(smallMode bool) []ScenarioJob {
	if !smallMode {
		jobs := make([]ScenarioJob, 0, registry.TotalScenarios)
		var scID uint32
		for d := 0; d < registry.NumDisruption; d++ {
			for q := 0; q < registry.NumQuality; q++ {
				for c := 0; c < registry.NumCost; c++ {
					for k := 0; k < registry.NumCap; k++ {
						for r := 0; r < registry.NumContract; r++ {
							for p := 0; p < registry.NumPolicy; p++ {
								jobs = append(jobs, ScenarioJob{scID, d, q, c, k, r, p})
								scID++
							}
						}
					}
				}
			}
		}
		return jobs
	}

	jobs := make([]ScenarioJob, registry.SmallScenarios)
	for i := 0; i < registry.SmallScenarios; i++ {
		g := (i * 359) % registry.TotalScenarios
		tmp := g
		p := tmp % registry.NumPolicy
		tmp /= registry.NumPolicy
		r := tmp % registry.NumContract
		tmp /= registry.NumContract
		k := tmp % registry.NumCap
		tmp /= registry.NumCap
		c := tmp % registry.NumCost
		tmp /= registry.NumCost
		q := tmp % registry.NumQuality
		tmp /= registry.NumQuality
		d := tmp % registry.NumDisruption
		jobs[i] = ScenarioJob{uint32(g), d, q, c, k, r, p}
	}
	return jobs
}

func hashScenarioResult(r *pairs.ScenarioResult, h uint64) uint64 {
	line := fmt.Sprintf("sc_%05d,%d,%d,%d,%d,%d,%d,%.6f,%d,%d,%d,%d,%d",
		r.ScID, r.ObjectsIn, r.Salvaged, r.Migrated, r.Rejected, r.RuleLost, r.Stored,
		r.PreserveRatio, r.ObservedPairs, r.MissingPairs, r.AcceptedPairs, r.RejectedPairs, r.StoredPairs)
	return rng.Fnv1aBytes([]byte(line), h)
}

func RunFactorialWorkers(t *pairs.PairsTable, jobs []ScenarioJob, workers int) ([]pairs.ScenarioResult, uint64) {
	n := len(jobs)
	results := make([]pairs.ScenarioResult, n)
	if workers < 1 {
		workers = 1
	}
	if workers > n {
		workers = n
	}

	if workers == 1 {
		var bmp [pairs.BitmapWords]uint64
		for i := 0; i < n; i++ {
			j := &jobs[i]
			results[i] = pairs.EvaluateScenarioPairs(t, &bmp, j.ScID, j.DisID, j.QualID, j.CostID, j.CapID, j.ContID, j.PolID)
		}
	} else {
		var wg sync.WaitGroup
		base := n / workers
		rem := n % workers
		cur := 0
		for w := 0; w < workers; w++ {
			cnt := base
			if w < rem {
				cnt++
			}
			start := cur
			end := cur + cnt
			cur = end
			wg.Add(1)
			go func(s, e int) {
				defer wg.Done()
				var bmp [pairs.BitmapWords]uint64
				for i := s; i < e; i++ {
					j := &jobs[i]
					results[i] = pairs.EvaluateScenarioPairs(t, &bmp, j.ScID, j.DisID, j.QualID, j.CostID, j.CapID, j.ContID, j.PolID)
				}
			}(start, end)
		}
		wg.Wait()
	}

	h := rng.FnvOffset64
	for i := 0; i < n; i++ {
		h = hashScenarioResult(&results[i], h)
	}
	return results, h
}

func HashWorkerRun(t *pairs.PairsTable, workers int, smallMode bool) uint64 {
	jobs := BuildFactorialJobs(smallMode)
	_, h := RunFactorialWorkers(t, jobs, workers)
	return h
}

func RunCRNSentinelStudy(t *pairs.PairsTable, workers int) CRNStudyResult {
	total := registry.NumSentinels * registry.SentinelReps * registry.NumPolicy
	jobs := make([]ScenarioJob, 0, total)
	for s := 0; s < registry.NumSentinels; s++ {
		disID := s % registry.NumDisruption
		qualID := (s * 3) % registry.NumQuality
		costID := (s * 2) % registry.NumCost
		capID := s % registry.NumCap
		contID := (s * 3) % registry.NumContract
		for rep := 0; rep < registry.SentinelReps; rep++ {
			baseSc := uint32(90000 + s*registry.SentinelReps + rep)
			for p := 0; p < registry.NumPolicy; p++ {
				jobs = append(jobs, ScenarioJob{baseSc*10 + uint32(p), disID, qualID, costID, capID, contID, p})
			}
		}
	}

	res, _ := RunFactorialWorkers(t, jobs, workers)
	nPair := registry.NumSentinels * registry.SentinelReps
	vals := make([]float64, nPair)
	diffs := make([]float64, nPair)

	var out CRNStudyResult
	out.NumSentinels = registry.NumSentinels
	out.Reps = registry.SentinelReps
	out.TotalEvals = total

	for p := 0; p < registry.NumPolicy; p++ {
		sum, dsum := 0.0, 0.0
		for k := 0; k < nPair; k++ {
			v := res[k*registry.NumPolicy+p].PreserveRatio
			c := res[k*registry.NumPolicy].PreserveRatio
			vals[k] = v
			diffs[k] = v - c
			sum += v
			dsum += v - c
		}
		mean := sum / float64(nPair)
		dmean := dsum / float64(nPair)
		vr, dvr := 0.0, 0.0
		for k := 0; k < nPair; k++ {
			dv := vals[k] - mean
			dd := diffs[k] - dmean
			vr += rng.MulNoFMA(dv, dv)
			dvr += rng.MulNoFMA(dd, dd)
		}
		se := math.Sqrt(vr/float64(nPair-1)) / math.Sqrt(float64(nPair))
		dse := math.Sqrt(dvr/float64(nPair-1)) / math.Sqrt(float64(nPair))
		tstat := 0.0
		if p > 0 && dse > 1e-12 {
			tstat = dmean / dse
		}
		out.Policies[p] = PolicyCRNSummary{
			PolicyID:         p,
			PolicyCode:       registry.Policies[p].Code,
			NEvals:           nPair,
			MeanPreserve:     mean,
			CI95HalfWidth:    rng.MulNoFMA(1.96, se),
			DiffVsCtrl:       dmean,
			DiffSE:           dse,
			DiffCI95:         rng.MulNoFMA(1.96, dse),
			TStat:            tstat,
			SignificantGe3SE: p > 0 && math.Abs(tstat) >= 3.0,
		}
	}
	return out
}
