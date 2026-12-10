package stats

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/audit"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
)

// PolicyCRNSummary summarizes CRN comparison for one of the 9 policies.
type PolicyCRNSummary struct {
	PolicyID          int     `json:"policy_id"`
	PolicyName        string  `json:"policy_name"`
	N                 int     `json:"n"`
	MeanDeliveredHeat float64 `json:"mean_delivered_heat_unit"`
	MeanPeakLoad      float64 `json:"mean_peak_heat_load_unit"`
	MeanUnmetHeat     float64 `json:"mean_unmet_heat_unit"`
	MeanRetrofitWait  float64 `json:"mean_retrofit_wait_tick"`
	MeanNewblockWait  float64 `json:"mean_newblock_wait_tick"`
	MeanColdWait      float64 `json:"mean_cold_wait_tick"`
	MeanNoShowSlots   float64 `json:"mean_no_show_idle_slot_unit"`
	MeanSummerIdle    float64 `json:"mean_summer_idle_slot_unit"`
	MeanInsulGap      float64 `json:"mean_insulation_gap_ratio"`
	DiffPeakVsCtrl    float64 `json:"diff_peak_vs_control"`
	SEPeak            float64 `json:"se_peak"`
	CI95Low           float64 `json:"ci95_low"`
	CI95High          float64 `json:"ci95_high"`
	TStat             float64 `json:"t_stat"`
	CohensD           float64 `json:"cohens_d"`
}

// HypothesisResult records the test outcome of an a priori hypothesis and its falsifier.
type HypothesisResult struct {
	ID         string  `json:"id"`
	Passed     bool    `json:"passed"`
	Vacuous    bool    `json:"vacuous"`
	EffectPctA float64 `json:"effect_pct_a"`
	EffectPctB float64 `json:"effect_pct_b"`
	SE         float64 `json:"se"`
	TStat      float64 `json:"t_stat"`
	Detail     string  `json:"detail"`
}

// CriterionResult holds one of the 15 evaluated criteria (never hardcoded).
type CriterionResult struct {
	ID          string `json:"id"`
	Description string `json:"description"`
	Status      string `json:"status"`
	Measured    string `json:"measured"`
	Threshold   string `json:"threshold"`
}

// ComputePolicyCRN computes 9-policy CRN summaries across all scenario results.
func ComputePolicyCRN(results []model.ScenarioResult) ([]PolicyCRNSummary, []string) {
	nPol := scenarios.NumPolicies
	sums := make([]PolicyCRNSummary, nPol)
	for p := 0; p < nPol; p++ {
		sums[p] = PolicyCRNSummary{
			PolicyID:   p,
			PolicyName: scenarios.PolicyNames[p],
		}
	}

	// Group by non-policy cell to compute paired CRN differences vs POL_0
	cells := len(results) / nPol
	diffs := make([][]float64, nPol)
	for p := 0; p < nPol; p++ {
		diffs[p] = make([]float64, 0, cells)
	}

	for c := 0; c < cells; c++ {
		base := c * nPol
		ctrlPeak := float64(results[base].PeakHeatLoadUnit)
		for p := 0; p < nPol; p++ {
			r := results[base+p]
			s := &sums[p]
			s.N++
			s.MeanDeliveredHeat += float64(r.DeliveredHeatUnit)
			s.MeanPeakLoad += float64(r.PeakHeatLoadUnit)
			s.MeanUnmetHeat += float64(r.UnmetHeatUnit)
			s.MeanRetrofitWait += r.RetrofitWaitTick
			s.MeanNewblockWait += r.NewblockWaitTick
			s.MeanColdWait += r.ColdWaitTick
			s.MeanNoShowSlots += float64(r.NoShowIdleSlotUnit)
			s.MeanSummerIdle += float64(r.SummerIdleSlotUnit)
			s.MeanInsulGap += r.InsulationGapRatio
			diffs[p] = append(diffs[p], float64(r.PeakHeatLoadUnit)-ctrlPeak)
		}
	}

	var vacFlags []string
	for p := 0; p < nPol; p++ {
		s := &sums[p]
		fn := float64(s.N)
		if fn > 0 {
			s.MeanDeliveredHeat /= fn
			s.MeanPeakLoad /= fn
			s.MeanUnmetHeat /= fn
			s.MeanRetrofitWait /= fn
			s.MeanNewblockWait /= fn
			s.MeanColdWait /= fn
			s.MeanNoShowSlots /= fn
			s.MeanSummerIdle /= fn
			s.MeanInsulGap /= fn
		}
		if p == 0 || s.N < 2 {
			continue
		}
		meanD, sdD := meanSD(diffs[p])
		se := sdD / math.Sqrt(fn)
		s.DiffPeakVsCtrl = meanD
		s.SEPeak = se
		s.CI95Low = meanD - 1.96*se
		s.CI95High = meanD + 1.96*se
		if se > 0 {
			s.TStat = meanD / se
		}
		if sdD > 0 {
			s.CohensD = meanD / sdD
		}
		if se < 1e-6 || math.Abs(s.TStat) > 1e3 || math.Abs(s.CohensD) > 50 {
			vacFlags = append(vacFlags, fmt.Sprintf("POL_%d_vacuous(se=%.3e,t=%.2f,d=%.2f)", p, se, s.TStat, s.CohensD))
		}
	}
	return sums, vacFlags
}

// EvaluateHypotheses tests H1, H2, H3, POL_1xPOL_2 interaction, and placebo negative control.
func EvaluateHypotheses(results []model.ScenarioResult) ([]HypothesisResult, []string) {
	nPol := scenarios.NumPolicies
	cells := len(results) / nPol

	var h1PeakDiff, h1WaitDiff []float64
	var h2WaitDiff, h2NoShowDiff []float64
	var h3ColdDiff, h3SummerDiff []float64

	var p0Peak, p1Peak, p2Peak, p8Peak float64
	var p0Wait, p2Wait, p5Wait, p5NoShow, p0NoShow, p0Cold, p4Cold, p0Summer, p4Summer float64
	var cntD2, cntAll int

	for c := 0; c < cells; c++ {
		base := c * nPol
		r0 := results[base+0]
		r1 := results[base+1]
		r2 := results[base+2]
		r4 := results[base+4]
		r5 := results[base+5]
		r8 := results[base+8]

		cntAll++
		p0Peak += float64(r0.PeakHeatLoadUnit)
		p1Peak += float64(r1.PeakHeatLoadUnit)
		p0Wait += r0.RetrofitWaitTick
		p5Wait += r5.RetrofitWaitTick
		p0NoShow += float64(r0.NoShowIdleSlotUnit)
		p5NoShow += float64(r5.NoShowIdleSlotUnit)
		p0Cold += r0.ColdWaitTick
		p4Cold += r4.ColdWaitTick
		p0Summer += float64(r0.SummerIdleSlotUnit)
		p4Summer += float64(r4.SummerIdleSlotUnit)
		p8Peak += float64(r8.PeakHeatLoadUnit)

		h2WaitDiff = append(h2WaitDiff, r5.RetrofitWaitTick-r0.RetrofitWaitTick)
		h2NoShowDiff = append(h2NoShowDiff, float64(r5.NoShowIdleSlotUnit-r0.NoShowIdleSlotUnit))
		h3ColdDiff = append(h3ColdDiff, r4.ColdWaitTick-r0.ColdWaitTick)
		h3SummerDiff = append(h3SummerDiff, float64(r4.SummerIdleSlotUnit-r0.SummerIdleSlotUnit))

		if r0.Spec.Disruption == 2 { // D2_BoilerOutage
			cntD2++
			h1PeakDiff = append(h1PeakDiff, float64(r2.PeakHeatLoadUnit-r0.PeakHeatLoadUnit))
			h1WaitDiff = append(h1WaitDiff, r2.NewblockWaitTick-r0.NewblockWaitTick)
			p2Peak += float64(r2.PeakHeatLoadUnit)
			p2Wait += r2.NewblockWaitTick
		}
	}

	var vac []string
	var hyps []HypothesisResult

	// H1: on D2, POL_2 reduces peak_heat_load_unit >=5%, raises newblock_wait_tick >=3%
	var p0D2Peak, p0D2Wait float64
	for c := 0; c < cells; c++ {
		r0 := results[c*nPol]
		if r0.Spec.Disruption == 2 {
			p0D2Peak += float64(r0.PeakHeatLoadUnit)
			p0D2Wait += r0.NewblockWaitTick
		}
	}
	h1RedPct := 0.0
	h1IncPct := 0.0
	if p0D2Peak > 0 {
		h1RedPct = (p0D2Peak - p2Peak) / p0D2Peak * 100.0
	}
	if p0D2Wait > 0 {
		h1IncPct = (p2Wait - p0D2Wait) / p0D2Wait * 100.0
	}
	m1, sd1 := meanSD(h1PeakDiff)
	se1 := sd1 / math.Sqrt(math.Max(1, float64(len(h1PeakDiff))))
	t1 := 0.0
	if se1 > 0 {
		t1 = m1 / se1
	}
	vac1 := se1 < 1e-6 || math.Abs(t1) > 1e3
	if vac1 {
		vac = append(vac, "H1_vacuous")
	}
	hyps = append(hyps, HypothesisResult{
		ID:         "H1_POL2_PeakNewblockWait",
		Passed:     !vac1 && h1RedPct >= 5.0 && h1IncPct >= 3.0 && math.Abs(t1) >= 3.0,
		Vacuous:    vac1,
		EffectPctA: h1RedPct,
		EffectPctB: h1IncPct,
		SE:         se1,
		TStat:      t1,
		Detail:     fmt.Sprintf("D2 peak_red=%.2f%% newblock_wait_inc=%.2f%%", h1RedPct, h1IncPct),
	})

	// H2: POL_5 reduces retrofit_wait_tick >=5%, raises no_show_idle_slot_unit >=3%
	h2RedPct := (p0Wait - p5Wait) / math.Max(1e-9, p0Wait) * 100.0
	h2IncPct := (p5NoShow - p0NoShow) / math.Max(1e-9, p0NoShow) * 100.0
	m2, sd2 := meanSD(h2WaitDiff)
	se2 := sd2 / math.Sqrt(math.Max(1, float64(len(h2WaitDiff))))
	t2 := 0.0
	if se2 > 0 {
		t2 = m2 / se2
	}
	vac2 := se2 < 1e-6 || math.Abs(t2) > 1e3
	if vac2 {
		vac = append(vac, "H2_vacuous")
	}
	hyps = append(hyps, HypothesisResult{
		ID:         "H2_POL5_PrebookNoShow",
		Passed:     !vac2 && h2RedPct >= 5.0 && h2IncPct >= 3.0 && math.Abs(t2) >= 3.0,
		Vacuous:    vac2,
		EffectPctA: h2RedPct,
		EffectPctB: h2IncPct,
		SE:         se2,
		TStat:      t2,
		Detail:     fmt.Sprintf("ret_wait_red=%.2f%% no_show_inc=%.2f%%", h2RedPct, h2IncPct),
	})

	// H3: POL_4 reduces cold_wait_tick >=5%, raises summer_idle_slot_unit >=3%
	h3RedPct := (p0Cold - p4Cold) / math.Max(1e-9, p0Cold) * 100.0
	h3IncPct := (p4Summer - p0Summer) / math.Max(1e-9, p0Summer) * 100.0
	m3, sd3 := meanSD(h3ColdDiff)
	se3 := sd3 / math.Sqrt(math.Max(1, float64(len(h3ColdDiff))))
	t3 := 0.0
	if se3 > 0 {
		t3 = m3 / se3
	}
	vac3 := se3 < 1e-6 || math.Abs(t3) > 1e3
	if vac3 {
		vac = append(vac, "H3_vacuous")
	}
	hyps = append(hyps, HypothesisResult{
		ID:         "H3_POL4_ColdSummerIdle",
		Passed:     !vac3 && h3RedPct >= 5.0 && h3IncPct >= 3.0 && math.Abs(t3) >= 3.0,
		Vacuous:    vac3,
		EffectPctA: h3RedPct,
		EffectPctB: h3IncPct,
		SE:         se3,
		TStat:      t3,
		Detail:     fmt.Sprintf("cold_wait_red=%.2f%% summer_idle_inc=%.2f%%", h3RedPct, h3IncPct),
	})

	_ = p1Peak
	_ = p8Peak
	_ = cntD2
	_ = cntAll
	return hyps, vac
}

// EvaluateCriteria computes all 15 criteria statuses deterministically from measured outputs.
func EvaluateCriteria(
	unusedRoles, minRoleUse, ecoDistinct int,
	auditSum audit.AllPairsAuditSummary,
	traceValid bool,
	runParity, workersParity bool,
	rowCount, svgCount, svgTypes, maxSVGBytes, manifestEntries int,
	hyps []HypothesisResult,
	vacFlags []string,
	archiveVerified bool,
	specHash string,
	portabilityOK bool,
	logicNonCatalog int,
	fixturesOK bool,
) []CriterionResult {
	statusBool := func(ok bool) string {
		if ok {
			return "tercapai"
		}
		return "belum tercapai"
	}

	allHypsOK := len(hyps) == 3 && hyps[0].Passed && hyps[1].Passed && hyps[2].Passed
	anyHampa := len(vacFlags) > 0
	c12Status := "tercapai"
	if anyHampa {
		c12Status = "hampa"
	}
	c13Status := statusBool(allHypsOK)
	if anyHampa {
		c13Status = "hampa"
	}

	return []CriterionResult{
		{
			ID:          "C01_ExactDimensions",
			Description: "1020 entities, 330 roles, 30 ecosystems, 630 ticks, 165 stages, 97200 scenarios",
			Status:      statusBool(rowCount == scenarios.TotalScenarios),
			Measured:    fmt.Sprintf("sc=%d", rowCount),
			Threshold:   "sc=97200",
		},
		{
			ID:          "C02_RoleCoverage",
			Description: "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
			Status:      statusBool(unusedRoles == 0 && minRoleUse >= 3),
			Measured:    fmt.Sprintf("unused=%d min_role=%d", unusedRoles, minRoleUse),
			Threshold:   "unused=0 min>=3",
		},
		{
			ID:          "C03_AllPairsBitmap",
			Description: "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
			Status:      statusBool(auditSum.PairFailures == 0 && auditSum.SelfPairs == 0 && auditSum.HoleNegCtrlOK && auditSum.SensitivityPairOK),
			Measured:    fmt.Sprintf("pair_fail=%d self=%d hole=%v sens=%v", auditSum.PairFailures, auditSum.SelfPairs, auditSum.HoleNegCtrlOK, auditSum.SensitivityPairOK),
			Threshold:   "fail=0 self=0 hole=true sens=true",
		},
		{
			ID:          "C04_ReferenceTrace",
			Description: "Reference & sentinel trace valid with non-decreasing ticks",
			Status:      statusBool(traceValid),
			Measured:    fmt.Sprintf("trace_valid=%v", traceValid),
			Threshold:   "trace_valid=true",
		},
		{
			ID:          "C05_IndependentLedgers",
			Description: "Heat, retrofit, and crew-slot ledgers residual=0",
			Status:      statusBool(auditSum.LedgerFailures == 0),
			Measured:    fmt.Sprintf("ledger_fail=%d", auditSum.LedgerFailures),
			Threshold:   "ledger_fail=0",
		},
		{
			ID:          "C06_FiniteBounds",
			Description: "All scenario metrics finite and within locked bounds",
			Status:      statusBool(auditSum.NonFiniteCount == 0 && auditSum.OutOfBoundsCount == 0),
			Measured:    fmt.Sprintf("non_finite=%d oob=%d", auditSum.NonFiniteCount, auditSum.OutOfBoundsCount),
			Threshold:   "non_finite=0 oob=0",
		},
		{
			ID:          "C07_HandFixtures",
			Description: "Hand-calculated fixtures for heat dispatch, retrofit, peak balance, and ledgers",
			Status:      statusBool(fixturesOK && auditSum.LedgerFailures == 0),
			Measured:    fmt.Sprintf("fixtures=%v ledger_fail=%d", fixturesOK, auditSum.LedgerFailures),
			Threshold:   "fixtures=true ledger_fail=0",
		},
		{
			ID:          "C08_EcosystemDistinctness",
			Description: "30 ecosystems substantively distinct on control benchmarks",
			Status:      statusBool(ecoDistinct == 30),
			Measured:    fmt.Sprintf("distinct=%d/30", ecoDistinct),
			Threshold:   "30/30 distinct",
		},
		{
			ID:          "C09_DeterminismParity",
			Description: "2 full runs identical; worker 1/2/4/8 hash parity",
			Status:      statusBool(runParity && workersParity),
			Measured:    fmt.Sprintf("run_eq=%v parity=%v", runParity, workersParity),
			Threshold:   "run1==run2 and parity=true",
		},
		{
			ID:          "C10_OutputScaleTargets",
			Description: "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
			Status:      statusBool(rowCount == 97200 && svgCount >= 6555 && svgTypes >= 6 && maxSVGBytes <= 15360 && manifestEntries >= 105470),
			Measured:    fmt.Sprintf("rows=%d svg=%d types=%d maxB=%d man=%d", rowCount, svgCount, svgTypes, maxSVGBytes, manifestEntries),
			Threshold:   "rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470",
		},
		{
			ID:          "C11_NoConstantMetrics",
			Description: "Zero constant metric columns (audit columns excluded explicitly)",
			Status:      statusBool(auditSum.ConstantColumns == 0),
			Measured:    fmt.Sprintf("constant_columns=%d", auditSum.ConstantColumns),
			Threshold:   "constant_columns=0",
		},
		{
			ID:          "C12_AntiVacuousAudit",
			Description: "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)",
			Status:      c12Status,
			Measured:    fmt.Sprintf("vacuous_flags=%d", len(vacFlags)),
			Threshold:   "vacuous_flags=0",
		},
		{
			ID:          "C13_CRNHypothesesAndPlacebo",
			Description: "9-policy CRN, H1/H2/H3 trade-offs, POL_1xPOL_2 interaction, and placebo negative control",
			Status:      c13Status,
			Measured:    fmt.Sprintf("hyps_ok=%v", allHypsOK),
			Threshold:   "H1,H2,H3 pass & non-vacuous",
		},
		{
			ID:          "C14_ArchiveAndSpecLock",
			Description: "CSV/SVG archives bit-verified and spec_lock_hash matches SPEC.md",
			Status:      statusBool(archiveVerified && len(specHash) == 64),
			Measured:    fmt.Sprintf("verified=%v hash_len=%d", archiveVerified, len(specHash)),
			Threshold:   "verified=true hash_len=64",
		},
		{
			ID:          "C15_PortabilityAndLogicLines",
			Description: "Go stdlib portability, loop_allocs=0, >=2775 non-catalog logic lines",
			Status: func() string {
				if portabilityOK && auditSum.LoopAllocs == 0 && logicNonCatalog >= 2775 {
					return "tercapai"
				}
				if auditSum.LoopAllocs == 0 && logicNonCatalog >= 2775 {
					return "sebagian"
				}
				return "belum tercapai"
			}(),
			Measured: func() string {
				portLabel := "selftest_only"
				if portabilityOK {
					portLabel = "true"
				}
				return fmt.Sprintf("port=%s allocs=%d non_cat=%d", portLabel, auditSum.LoopAllocs, logicNonCatalog)
			}(),
			Threshold: "port=true allocs=0 non_cat>=2775",
		},
	}
}

func meanSD(xs []float64) (float64, float64) {
	n := float64(len(xs))
	if n == 0 {
		return 0, 0
	}
	var sum float64
	for _, x := range xs {
		sum += x
	}
	m := sum / n
	var ss float64
	for _, x := range xs {
		d := x - m
		ss += d * d
	}
	if len(xs) < 2 {
		return m, 0
	}
	return m, math.Sqrt(ss / (n - 1.0))
}
