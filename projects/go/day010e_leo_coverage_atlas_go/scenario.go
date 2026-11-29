package main

import (
	"fmt"
	"os"
	"path/filepath"
)

type FactorialJob struct {
	ScNum int
	Ai    int
	Ii    int
	Phi   int
	Li    int
	Fi    int
	Ei    int
}

type ScenarioRecord struct {
	ScNum        int
	Ai           int
	Ii           int
	Phi          int
	Li           int
	Fi           int
	Ei           int
	MeanVisSats  float64
	MinVisSats   int
	MaxRadErrKm  float64
	HorizonViol  int
	NoVisSvcViol int
	Rules        [3]RuleMetrics
}

var ScenarioHeaders = []string{
	"scenario_id", "arch_id", "inc_id", "phase_id", "layout_id", "failure_id", "epoch_id",
	"mean_vis_sats", "min_vis_sats",
	"r0_svc_pct", "r0_longest_gap_min", "r0_handovers", "r0_mean_slant_km", "r0_p95_slant_km", "r0_recov_min", "r0_jain",
	"r1_svc_pct", "r1_handovers", "r1_mean_slant_km",
	"r2_svc_pct", "r2_longest_gap_min", "r2_handovers", "r2_mean_slant_km",
}

func BuildFactorialJobs(small bool) []FactorialJob {
	aIDs := []int{0, 1, 2, 3, 4, 5, 6, 7}
	iIDs := []int{0, 1, 2, 3}
	pIDs := []int{0, 1, 2, 3}
	lIDs := []int{0, 1, 2, 3, 4}
	fIDs := []int{0, 1, 2, 3}
	eIDs := []int{0, 1, 2, 3}
	if small {
		aIDs = []int{0, 2, 4, 7}
		iIDs = []int{0, 2}
		lIDs = []int{0, 1}
	}

	jobs := make([]FactorialJob, 0, len(aIDs)*len(iIDs)*len(pIDs)*len(lIDs)*len(fIDs)*len(eIDs))
	scNum := 1
	for _, ai := range aIDs {
		for _, ii := range iIDs {
			for _, phi := range pIDs {
				for _, li := range lIDs {
					for _, fi := range fIDs {
						for _, ei := range eIDs {
							jobs = append(jobs, FactorialJob{scNum, ai, ii, phi, li, fi, ei})
							scNum++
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
		p := DefaultSimParams(j.Ai, j.Ii, j.Phi, j.Li, j.Fi, j.Ei)
		res := SimulateCoverage(p)
		return ScenarioRecord{
			ScNum:        j.ScNum,
			Ai:           j.Ai,
			Ii:           j.Ii,
			Phi:          j.Phi,
			Li:           j.Li,
			Fi:           j.Fi,
			Ei:           j.Ei,
			MeanVisSats:  res.MeanVisSats,
			MinVisSats:   res.MinVisSats,
			MaxRadErrKm:  res.MaxRadiusErrKm,
			HorizonViol:  res.HorizonViol,
			NoVisSvcViol: res.NoVisSvcViol,
			Rules:        res.Rules,
		}
	})
}

func WriteScenarioBatch(ctx *RunContext, recs []ScenarioRecord) {
	sample := ctx.OutPath("out/scenarios/sc_00001.csv")
	ctx.EnsureDir(sample)
	hdr := ""
	for i, h := range ScenarioHeaders {
		if i > 0 {
			hdr += ","
		}
		hdr += h
	}
	hdr += "\n"
	small := ctx.Small

	type meta struct {
		rel   string
		bytes int
		h     uint64
	}
	metas := ParallelMap(recs, ctx.Workers, func(r ScenarioRecord) meta {
		rel := fmt.Sprintf("out/scenarios/sc_%05d.csv", r.ScNum)
		disk := rel
		if small {
			disk = filepath.Join("out_small", rel[4:])
		}
		line := fmt.Sprintf(
			"sc_%05d,%s,%s,%s,%s,%s,%s,%.6f,%d,%.6f,%.6f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%.6f,%.6f,%.6f,%d,%.6f\n",
			r.ScNum,
			Constellations[r.Ai].Code, Inclinations[r.Ii].Code, PhasingSchemes[r.Phi].Code,
			GroundLayouts[r.Li].Code, FailureModes[r.Fi].Code, Epochs[r.Ei].Code,
			r.MeanVisSats, r.MinVisSats,
			r.Rules[0].ServicePct, r.Rules[0].LongestGapMin, r.Rules[0].HandoverCount, r.Rules[0].MeanSlantKm, r.Rules[0].P95SlantKm, r.Rules[0].RecoveryMin, r.Rules[0].JainSite,
			r.Rules[1].ServicePct, r.Rules[1].HandoverCount, r.Rules[1].MeanSlantKm,
			r.Rules[2].ServicePct, r.Rules[2].LongestGapMin, r.Rules[2].HandoverCount, r.Rules[2].MeanSlantKm,
		)
		content := hdr + line
		if err := os.WriteFile(disk, []byte(content), 0o644); err != nil {
			panic(err)
		}
		return meta{rel: rel, bytes: len(content), h: FNV1aBytes([]byte(content), FNVOffset)}
	})

	for _, m := range metas {
		hex := fmt.Sprintf("%016x", m.h)
		ctx.Files = append(ctx.Files, FileEntry{
			Path:   m.rel,
			Kind:   "csv",
			Family: "scenario_csv",
			Bytes:  m.bytes,
			Rows:   1,
			Cols:   len(ScenarioHeaders),
			FNV1a:  hex,
		})
		ctx.DetHash = FNV1aBytes([]byte(m.rel), ctx.DetHash)
		ctx.DetHash = FNV1aBytes([]byte(hex), ctx.DetHash)
	}
}

type CrnFailureSample struct {
	FailStart    int
	FailDuration int
	EpochIdx     int
	MaskDeg      float64
}

func SampleCRNFailure(ctxID, rep, baseFailMode int) CrnFailureSample {
	rng := NewSplitMix64(DeriveSeed(51, uint64(ctxID)*1000+uint64(rep)))
	ei := int(rng.NextU64() % 4)
	start := 36 + int(rng.NextU64()%160)
	dur := 0
	if baseFailMode == 1 {
		dur = 48 + int(rng.NextU64()%48)
	} else if baseFailMode == 2 {
		dur = 36 + int(rng.NextU64()%36)
	} else if baseFailMode == 3 {
		dur = 24 + int(rng.NextU64()%36)
	}
	mask := NominalMaskDeg + 2.0*rng.RandNormal()
	if mask < 10.0 {
		mask = 10.0
	} else if mask > 22.0 {
		mask = 22.0
	}
	return CrnFailureSample{FailStart: start, FailDuration: dur, EpochIdx: ei, MaskDeg: mask}
}

func AggregateRow(gtype, gval string, sub []*ScenarioRecord) []any {
	svc0 := make([]float64, len(sub))
	gap0 := make([]float64, len(sub))
	ho0 := make([]float64, len(sub))
	ho2 := make([]float64, len(sub))
	sl0 := make([]float64, len(sub))
	jn0 := make([]float64, len(sub))
	vis := make([]float64, len(sub))
	for i, r := range sub {
		svc0[i] = r.Rules[0].ServicePct
		gap0[i] = r.Rules[0].LongestGapMin
		ho0[i] = float64(r.Rules[0].HandoverCount)
		ho2[i] = float64(r.Rules[2].HandoverCount)
		sl0[i] = r.Rules[0].MeanSlantKm
		jn0[i] = r.Rules[0].JainSite
		vis[i] = r.MeanVisSats
	}
	medSvc, iqrSvc := MedianIQR(svc0)
	return []any{
		gtype, gval, len(sub), Mean(svc0), medSvc, iqrSvc, Mean(gap0), Mean(ho0), Mean(ho2), Mean(sl0), Mean(jn0), Mean(vis),
	}
}
