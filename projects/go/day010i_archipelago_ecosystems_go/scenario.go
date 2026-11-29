package main

import (
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"sync"
)

type FactorialJob struct {
	ScNum int
	Di    int
	Vi    int
	Mi    int
	Ci    int
	Hi    int
	Ii    int
}

type ScenarioRecord struct {
	ScNum           int
	Di              int
	Vi              int
	Mi              int
	Ci              int
	Hi              int
	Ii              int
	TotalBioFp      int64
	MassBalErrFp    int64
	JainFp          int64
	MeanRecovFp     int64
	BiodivFp        int64
	CostFp          int64
	MangroveRecruit int64
	SeagrassStab    int64
	CoralCover      int64
	ForestCanopy    int64
	EcoFinalBioFp   [NEcos]int64
}

var ScenarioHeaders = []string{
	"scenario_id", "dist_id", "env_id", "strat_id", "conn_id", "harv_id", "init_id",
	"total_biomass", "mass_bal_err", "eco_jain", "mean_recovery_steps", "biodiv_index", "cost_units",
	"mangrove_recruit_rate", "seagrass_cover_stab", "coral_live_cover", "forest_canopy_bio",
}

func BuildFactorialJobs(small bool) []FactorialJob {
	dIDs := []int{0, 1, 2, 3, 4, 5, 6, 7}
	vIDs := []int{0, 1, 2, 3}
	mIDs := []int{0, 1, 2, 3, 4}
	cIDs := []int{0, 1, 2, 3}
	hIDs := []int{0, 1, 2}
	iIDs := []int{0, 1, 2, 3, 4, 5, 6, 7}
	if small {
		dIDs = []int{0, 2, 5, 7}
		vIDs = []int{0, 2}
		cIDs = []int{0, 2}
		hIDs = []int{0, 2}
		iIDs = []int{0, 6}
	}
	jobs := make([]FactorialJob, 0, len(dIDs)*len(vIDs)*len(mIDs)*len(cIDs)*len(hIDs)*len(iIDs))
	sc := 1
	for _, di := range dIDs {
		for _, vi := range vIDs {
			for _, mi := range mIDs {
				for _, ci := range cIDs {
					for _, hi := range hIDs {
						for _, ii := range iIDs {
							jobs = append(jobs, FactorialJob{
								ScNum: sc, Di: di, Vi: vi, Mi: mi, Ci: ci, Hi: hi, Ii: ii,
							})
							sc++
						}
					}
				}
			}
		}
	}
	return jobs
}

func RunFactorial(jobs []FactorialJob, workers int) []ScenarioRecord {
	return ParallelMap(jobs, workers, func(j FactorialJob) ScenarioRecord {
		res := RunEcosystemSim(DefaultSimParams(j.Di, j.Vi, j.Mi, j.Ci, j.Hi, j.Ii))
		return ScenarioRecord{
			ScNum:           j.ScNum,
			Di:              j.Di,
			Vi:              j.Vi,
			Mi:              j.Mi,
			Ci:              j.Ci,
			Hi:              j.Hi,
			Ii:              j.Ii,
			TotalBioFp:      res.TotalBiomassFp,
			MassBalErrFp:    res.MassBalanceErrFp,
			JainFp:          res.EcoEquityJainFp,
			MeanRecovFp:     res.MeanRecoveryStep,
			BiodivFp:        res.BiodivIndexFp,
			CostFp:          Strategies[j.Mi].CostUnitsFp,
			MangroveRecruit: res.Eco[EcoMangrove].PrimaryMetricFp,
			SeagrassStab:    res.Eco[EcoSeagrass].PrimaryMetricFp,
			CoralCover:      res.Eco[EcoCoral].PrimaryMetricFp,
			ForestCanopy:    res.Eco[EcoForest].PrimaryMetricFp,
			EcoFinalBioFp: [NEcos]int64{
				res.Eco[0].FinalBiomassFp,
				res.Eco[1].FinalBiomassFp,
				res.Eco[2].FinalBiomassFp,
				res.Eco[3].FinalBiomassFp,
			},
		}
	})
}

func WriteScenarioBatch(ctx *RunContext, recs []ScenarioRecord) {
	scDir := ctx.OutPath("scenarios")
	_ = os.MkdirAll(scDir, 0755)
	hdr := strings.Join(ScenarioHeaders, ",") + "\n"

	type meta struct {
		rel   string
		bytes int
		hash  uint64
	}
	metas := make([]meta, len(recs))
	w := ctx.Workers
	if w < 1 {
		w = 1
	}
	if w > len(recs) && len(recs) > 0 {
		w = len(recs)
	}
	var wg sync.WaitGroup
	wg.Add(w)
	for tid := 0; tid < w; tid++ {
		start := tid * len(recs) / w
		end := (tid + 1) * len(recs) / w
		go func(s, e int) {
			defer wg.Done()
			var sb strings.Builder
			sb.Grow(512)
			for i := s; i < e; i++ {
				r := &recs[i]
				sb.Reset()
				sb.WriteString(hdr)
				sb.WriteString(fmt.Sprintf("SC_%05d,", r.ScNum))
				sb.WriteString(Disturbances[r.Di].Code + ",")
				sb.WriteString(EnvRegimes[r.Vi].Code + ",")
				sb.WriteString(Strategies[r.Mi].Code + ",")
				sb.WriteString(Connectivities[r.Ci].Code + ",")
				sb.WriteString(Harvests[r.Hi].Code + ",")
				sb.WriteString(InitRegimes[r.Ii].Code + ",")
				sb.WriteString(FmtFp4(r.TotalBioFp) + ",")
				sb.WriteString(FmtFp4(r.MassBalErrFp) + ",")
				sb.WriteString(FmtFp4(r.JainFp) + ",")
				sb.WriteString(FmtFp4(r.MeanRecovFp) + ",")
				sb.WriteString(FmtFp4(r.BiodivFp) + ",")
				sb.WriteString(FmtFp4(r.CostFp) + ",")
				sb.WriteString(FmtFp4(r.MangroveRecruit) + ",")
				sb.WriteString(FmtFp4(r.SeagrassStab) + ",")
				sb.WriteString(FmtFp4(r.CoralCover) + ",")
				sb.WriteString(FmtFp4(r.ForestCanopy) + "\n")

				body := sb.String()
				rel := fmt.Sprintf("scenarios/sc_%05d.csv", r.ScNum)
				full := filepath.Join(ctx.OutDir, rel)
				_ = os.WriteFile(full, []byte(body), 0644)
				h := Fnv1aBytes([]byte(body), FnvOffset)
				metas[i] = meta{rel: rel, bytes: len(body), hash: h}
			}
		}(start, end)
	}
	wg.Wait()

	for _, m := range metas {
		ctx.RecordFile("S44", m.rel, m.bytes, m.hash, true, "scenario_csv")
	}

	// Write master CSV if not small
	var master strings.Builder
	master.Grow(len(recs)*160 + 256)
	master.WriteString(hdr)
	for i := range recs {
		r := &recs[i]
		master.WriteString(fmt.Sprintf("SC_%05d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
			r.ScNum, Disturbances[r.Di].Code, EnvRegimes[r.Vi].Code, Strategies[r.Mi].Code,
			Connectivities[r.Ci].Code, Harvests[r.Hi].Code, InitRegimes[r.Ii].Code,
			FmtFp4(r.TotalBioFp), FmtFp4(r.MassBalErrFp), FmtFp4(r.JainFp),
			FmtFp4(r.MeanRecovFp), FmtFp4(r.BiodivFp), FmtFp4(r.CostFp),
			FmtFp4(r.MangroveRecruit), FmtFp4(r.SeagrassStab), FmtFp4(r.CoralCover), FmtFp4(r.ForestCanopy),
		))
	}
	ctx.WriteRawFile("S48", "large_s48_all_15360.csv", master.String(), true, "large_master_csv")
}
