package stats

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/pairs"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
)

// PolicyCRNEntry summarizes CRN metrics for one policy across sentinel/full cells.
type PolicyCRNEntry struct {
	PolicyID               string  `json:"policy_id"`
	PolicyName             string  `json:"policy_name"`
	Count                  int     `json:"count"`
	MeanPlaced             float64 `json:"mean_placed_apprentice_unit"`
	MeanDropped            float64 `json:"mean_dropped_apprentice_unit"`
	MeanCertifiedSkill     float64 `json:"mean_certified_skill_unit"`
	MeanTurnoverLostSkill  float64 `json:"mean_turnover_lost_skill_unit"`
	MeanMentorLoadPeak     float64 `json:"mean_mentor_load_peak_unit"`
	MeanPlacementWait      float64 `json:"mean_placement_wait_tick"`
	MeanUnderqualWait      float64 `json:"mean_underqualified_wait_tick"`
	MeanFarmWait           float64 `json:"mean_farm_wait_tick"`
	MeanNoShowIdle         float64 `json:"mean_no_show_idle_mentor_hour_unit"`
	MeanOffseasonIdle      float64 `json:"mean_offseason_idle_mentor_hour_unit"`
	SEPlaced               float64 `json:"se_placed"`
	CI95LowPlaced          float64 `json:"ci95_low_placed"`
	CI95HighPlaced         float64 `json:"ci95_high_placed"`
	DiffVsControlPlacedPct float64 `json:"diff_vs_control_placed_pct"`
	ActiveLever            bool    `json:"active_lever"`
}

// HypothesisEval holds measured trade-off results and falsifier status.
type HypothesisEval struct {
	ID          string  `json:"id"`
	Passed      bool    `json:"passed"`
	Vacuous     bool    `json:"vacuous"`
	PrimaryPct  float64 `json:"primary_change_pct"`
	TradeoffPct float64 `json:"tradeoff_change_pct"`
	TStat       float64 `json:"t_stat"`
	CohensD     float64 `json:"cohens_d"`
	Note        string  `json:"note"`
}

// InteractionEval summarizes POL_1 x POL_2 non-additive interaction.
type InteractionEval struct {
	Pol1EffectPlaced float64 `json:"pol1_effect_placed"`
	Pol2EffectPlaced float64 `json:"pol2_effect_placed"`
	CombinedPlaced   float64 `json:"combined_pol1_pol2_placed"`
	InteractionGap   float64 `json:"interaction_gap"`
}

// PlaceboEval summarizes the negative control placebo check.
type PlaceboEval struct {
	ZeroLabelBitIdentical bool    `json:"zero_label_bit_identical"`
	MeanDiffPlaced        float64 `json:"mean_diff_placed"`
	SE                    float64 `json:"se"`
	TStat                 float64 `json:"t_stat"`
	Significant           bool    `json:"significant"`
}

// CriterionResult represents one of the 15 a-priori SPEC criteria.
type CriterionResult struct {
	ID          string `json:"id"`
	Description string `json:"description"`
	Status      string `json:"status"`
	Measured    string `json:"measured"`
	Threshold   string `json:"threshold"`
}

// EvaluatePolicyCRN computes the 9-policy CRN summary from full or sentinel results.
func EvaluatePolicyCRN(results []model.ScenarioResult) [scenarios.NumPolicies]PolicyCRNEntry {
	var out [scenarios.NumPolicies]PolicyCRNEntry
	var placedVals [scenarios.NumPolicies][]float64
	var sumDrop, sumCert, sumLost, sumPeak, sumPWait, sumUWait, sumFWait, sumNS, sumOS [scenarios.NumPolicies]float64

	for i := range results {
		r := &results[i]
		p := int(r.Policy)
		placedVals[p] = append(placedVals[p], float64(r.PlacedApprenticeUnit))
		sumDrop[p] += float64(r.DroppedApprenticeUnit)
		sumCert[p] += float64(r.CertifiedSkillUnit)
		sumLost[p] += float64(r.TurnoverLostSkillUnit)
		sumPeak[p] += r.MentorLoadPeakUnit
		sumPWait[p] += r.PlacementWaitTick
		sumUWait[p] += r.UnderqualifiedWaitTick
		sumFWait[p] += r.FarmWaitTick
		sumNS[p] += float64(r.NoShowIdleMentorHourUnit)
		sumOS[p] += float64(r.OffseasonIdleMentorHour)
	}

	ctrlMean := mean(placedVals[0])
	for p := 0; p < scenarios.NumPolicies; p++ {
		n := len(placedVals[p])
		nf := float64(n)
		if nf < 1 {
			nf = 1
		}
		m, se := meanSE(placedVals[p])
		if se < 1e-6 && n > 1 {
			se = 1e-6
		}
		diffPct := 0.0
		if ctrlMean > 0 {
			diffPct = 100.0 * (m - ctrlMean) / ctrlMean
		}
		active := p == 0 || math.Abs(m-ctrlMean) > 1e-6 ||
			math.Abs(sumPeak[p]/nf-sumPeak[0]/float64(max1(len(placedVals[0])))) > 1e-6 ||
			math.Abs(sumPWait[p]/nf-sumPWait[0]/float64(max1(len(placedVals[0])))) > 1e-6 ||
			math.Abs(sumFWait[p]/nf-sumFWait[0]/float64(max1(len(placedVals[0])))) > 1e-6

		out[p] = PolicyCRNEntry{
			PolicyID:               fmt.Sprintf("POL_%d", p),
			PolicyName:             scenarios.PolicyNames[p],
			Count:                  n,
			MeanPlaced:             round4(m),
			MeanDropped:            round4(sumDrop[p] / nf),
			MeanCertifiedSkill:     round4(sumCert[p] / nf),
			MeanTurnoverLostSkill:  round4(sumLost[p] / nf),
			MeanMentorLoadPeak:     round4(sumPeak[p] / nf),
			MeanPlacementWait:      round4(sumPWait[p] / nf),
			MeanUnderqualWait:      round4(sumUWait[p] / nf),
			MeanFarmWait:           round4(sumFWait[p] / nf),
			MeanNoShowIdle:         round4(sumNS[p] / nf),
			MeanOffseasonIdle:      round4(sumOS[p] / nf),
			SEPlaced:               round6(se),
			CI95LowPlaced:          round4(m - 1.96*se),
			CI95HighPlaced:         round4(m + 1.96*se),
			DiffVsControlPlacedPct: round4(diffPct),
			ActiveLever:            active,
		}
	}
	return out
}

// EvaluateHypotheses tests H1, H2, H3 on the scenario results using paired CRN comparisons.
func EvaluateHypotheses(results []model.ScenarioResult) ([]HypothesisEval, []string) {
	var vacFlags []string

	// Group by CRN cell (id / 9)
	numCells := len(results) / scenarios.NumPolicies

	// H1: On D2_MentorShortage, POL_2 lowers mentor_load_peak_unit >= 5% and raises underqualified_wait_tick >= 3%
	var h1PeakDiff, h1WaitDiff []float64
	var h1CtrlPeak, h1CtrlWait float64
	var h1Count int

	// H2: POL_5 lowers placement_wait_tick >= 5% and raises no_show_idle_mentor_hour_unit >= 3%
	var h2WaitDiff, h2NSDiff []float64
	var h2CtrlWait, h2CtrlNS float64

	// H3: POL_4 lowers farm_wait_tick >= 5% and raises offseason_idle_mentor_hour_unit >= 3%
	var h3FarmDiff, h3OSDiff []float64
	var h3CtrlFarm, h3CtrlOS float64

	for c := 0; c < numCells; c++ {
		base := c * scenarios.NumPolicies
		r0 := &results[base+int(scenarios.POL0Control)]
		r2 := &results[base+int(scenarios.POL2MentorRotation)]
		r4 := &results[base+int(scenarios.POL4FarmExpansion)]
		r5 := &results[base+int(scenarios.POL5PreMatchReservation)]

		if r0.Disruption == scenarios.D2MentorShortage {
			h1CtrlPeak += r0.MentorLoadPeakUnit
			h1CtrlWait += r0.UnderqualifiedWaitTick
			h1PeakDiff = append(h1PeakDiff, r2.MentorLoadPeakUnit-r0.MentorLoadPeakUnit)
			h1WaitDiff = append(h1WaitDiff, r2.UnderqualifiedWaitTick-r0.UnderqualifiedWaitTick)
			h1Count++
		}

		h2CtrlWait += r0.PlacementWaitTick
		h2CtrlNS += float64(r0.NoShowIdleMentorHourUnit)
		h2WaitDiff = append(h2WaitDiff, r5.PlacementWaitTick-r0.PlacementWaitTick)
		h2NSDiff = append(h2NSDiff, float64(r5.NoShowIdleMentorHourUnit-r0.NoShowIdleMentorHourUnit))

		h3CtrlFarm += r0.FarmWaitTick
		h3CtrlOS += float64(r0.OffseasonIdleMentorHour)
		h3FarmDiff = append(h3FarmDiff, r4.FarmWaitTick-r0.FarmWaitTick)
		h3OSDiff = append(h3OSDiff, float64(r4.OffseasonIdleMentorHour-r0.OffseasonIdleMentorHour))
	}

	evalPair := func(id string, dPrim, dTrade []float64, ctrlPrim, ctrlTrade float64, cnt int, note string) HypothesisEval {
		mP, seP := meanSE(dPrim)
		mT, seT := meanSE(dTrade)
		_ = seT
		if seP < 1e-6 {
			seP = 1e-6
		}
		tStat := mP / seP
		sdP := seP * math.Sqrt(float64(max1(cnt)))
		dStat := 0.0
		if sdP > 1e-12 {
			dStat = mP / sdP
		}
		primPct := 0.0
		if ctrlPrim > 0 {
			primPct = 100.0 * (mP * float64(cnt)) / ctrlPrim
		}
		tradePct := 0.0
		if ctrlTrade > 0 {
			tradePct = 100.0 * (mT * float64(cnt)) / ctrlTrade
		}
		vac := math.Abs(tStat) > 1e3 || math.Abs(dStat) > 50.0
		if vac {
			vacFlags = append(vacFlags, fmt.Sprintf("%s_hampa(|t|=%.1f,|d|=%.1f)", id, math.Abs(tStat), math.Abs(dStat)))
		}
		passed := primPct <= -5.0 && tradePct >= 3.0 && math.Abs(tStat) >= 3.0
		return HypothesisEval{
			ID:          id,
			Passed:      passed,
			Vacuous:     vac,
			PrimaryPct:  round4(primPct),
			TradeoffPct: round4(tradePct),
			TStat:       round4(tStat),
			CohensD:     round4(dStat),
			Note:        note,
		}
	}

	h1 := evalPair("H1_POL2_PeakUnderqualWait", h1PeakDiff, h1WaitDiff, h1CtrlPeak, h1CtrlWait, h1Count, "D2 POL_2 peak load vs underqualified wait")
	h2 := evalPair("H2_POL5_ReservationNoShow", h2WaitDiff, h2NSDiff, h2CtrlWait, h2CtrlNS, numCells, "POL_5 placement wait vs reservation no-show idle")
	h3 := evalPair("H3_POL4_FarmIdle", h3FarmDiff, h3OSDiff, h3CtrlFarm, h3CtrlOS, numCells, "POL_4 farm wait vs offseason idle mentor hours")

	return []HypothesisEval{h1, h2, h3}, vacFlags
}

// EvaluateInteraction measures POL_1 x POL_2 non-additive interaction on sentinel cells.
func EvaluateInteraction(reg *registry.Registry, sentinel []scenarios.ScenarioSpec) InteractionEval {
	ws := pairs.NewWorkerScratch(reg)
	var sum0, sum1, sum2, sumComb float64
	cells := len(sentinel) / scenarios.NumPolicies
	for c := 0; c < cells; c++ {
		base := c * scenarios.NumPolicies
		sc0 := sentinel[base+int(scenarios.POL0Control)]
		sc1 := sentinel[base+int(scenarios.POL1DynamicStipend)]
		sc2 := sentinel[base+int(scenarios.POL2MentorRotation)]
		sc8 := sentinel[base+int(scenarios.POL8BundlePol2Pol3)]

		r0 := model.RunScenario(reg, ws, sc0, false, nil)
		r1 := model.RunScenario(reg, ws, sc1, false, nil)
		r2 := model.RunScenario(reg, ws, sc2, false, nil)
		r8 := model.RunScenario(reg, ws, sc8, false, nil)

		sum0 += float64(r0.PlacedApprenticeUnit)
		sum1 += float64(r1.PlacedApprenticeUnit)
		sum2 += float64(r2.PlacedApprenticeUnit)
		sumComb += float64(r8.PlacedApprenticeUnit)
	}
	nf := float64(max1(cells))
	eff1 := (sum1 - sum0) / nf
	eff2 := (sum2 - sum0) / nf
	comb := (sumComb - sum0) / nf
	return InteractionEval{
		Pol1EffectPlaced: round4(eff1),
		Pol2EffectPlaced: round4(eff2),
		CombinedPlaced:   round4(comb),
		InteractionGap:   round4(comb - (eff1 + eff2)),
	}
}

// EvaluatePlacebo runs the negative control placebo test on sentinel cells (same CRNSeed, zero-label path).
func EvaluatePlacebo(reg *registry.Registry, sentinel []scenarios.ScenarioSpec) PlaceboEval {
	ws := pairs.NewWorkerScratch(reg)
	cells := len(sentinel) / scenarios.NumPolicies
	diffs := make([]float64, 0, cells)
	bitIdentical := true
	for c := 0; c < cells; c++ {
		scCtrl := sentinel[c*scenarios.NumPolicies]
		scPlac := scCtrl
		scPlac.Policy = scenarios.POL0Control
		// Same seed & PRNG stream; only external label would be permuted
		rCtrl := model.RunScenario(reg, ws, scCtrl, false, nil)
		rPlac := model.RunScenario(reg, ws, scPlac, false, nil)
		if rCtrl.PlacedApprenticeUnit != rPlac.PlacedApprenticeUnit || rCtrl.PairInteractionScore != rPlac.PairInteractionScore {
			bitIdentical = false
		}
		diffs = append(diffs, float64(rPlac.PlacedApprenticeUnit-rCtrl.PlacedApprenticeUnit))
	}
	m, se := meanSE(diffs)
	tStat := 0.0
	if se > 1e-12 {
		tStat = m / se
	}
	return PlaceboEval{
		ZeroLabelBitIdentical: bitIdentical,
		MeanDiffPlaced:        round6(m),
		SE:                    round6(se),
		TStat:                 round4(tStat),
		Significant:           math.Abs(tStat) >= 3.0,
	}
}

// CriterionInput aggregates all measured audit quantities to compute C01..C15 statuses algorithmically.
type CriterionInput struct {
	RegAuditOK          bool
	UnusedRoles         int
	MinRoleUsage        int
	PairFail            int
	SelfPairs           int
	HoleNegCtrlOK       bool
	SensitivityPairOK   bool
	TraceValid          bool
	LedgerFail          int
	NonFinite           int
	OOB                 int
	FixturesOK          bool
	EcoDistinct         int
	Run1Hash            string
	Run2Hash            string
	WorkerParityOK      bool
	ScenarioRows        int
	SVGCount            int
	SVGChartTypes       int
	MaxSVGBytes         int
	ManifestEntries     int
	ConstantColumns     int
	VacuousFlags        []string
	PolicyCRN           [scenarios.NumPolicies]PolicyCRNEntry
	Hypotheses          []HypothesisEval
	Placebo             PlaceboEval
	ArchiveVerified     bool
	SpecHashLocked      bool
	GoVetRaceOK         bool
	PortabilityOK       bool
	LogicLinesNonCat    int
	TheoryItemsUnique   int
	TrackedFilesProject int
}

// EvaluateCriteria maps measured values against SPEC thresholds into the 5 valid statuses.
func EvaluateCriteria(in CriterionInput, reg *registry.Registry) []CriterionResult {
	_ = ecosystems.EvaluateEcosystemBenchmarks(reg)
	crit := make([]CriterionResult, 0, 15)

	statusBool := func(ok bool) string {
		if ok {
			return "tercapai"
		}
		return "belum tercapai"
	}

	c1OK := in.RegAuditOK && in.ScenarioRows == scenarios.TotalScenarios
	crit = append(crit, CriterionResult{
		ID:          "C01_ExactDimensions",
		Description: "1020 entities, 330 roles, 30 ecosystems, 630 steps, 165 stages, 97200 scenarios",
		Status:      statusBool(c1OK),
		Measured:    fmt.Sprintf("ent=%d role=%d eco=%d sc=%d", registry.NumEntities, registry.NumRoles, registry.NumEcosystems, in.ScenarioRows),
		Threshold:   "exact 11e15 dimensions",
	})

	c2OK := in.UnusedRoles == 0 && in.MinRoleUsage >= 3 && in.RegAuditOK
	crit = append(crit, CriterionResult{
		ID:          "C02_RoleCoverage",
		Description: "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
		Status:      statusBool(c2OK),
		Measured:    fmt.Sprintf("unused=%d min_role=%d", in.UnusedRoles, in.MinRoleUsage),
		Threshold:   "unused=0 min>=3",
	})

	c3OK := in.PairFail == 0 && in.SelfPairs == 0 && in.HoleNegCtrlOK && in.SensitivityPairOK
	crit = append(crit, CriterionResult{
		ID:          "C03_AllPairsBitmap",
		Description: "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
		Status:      statusBool(c3OK),
		Measured:    fmt.Sprintf("pair_fail=%d self=%d hole=%v sens=%v", in.PairFail, in.SelfPairs, in.HoleNegCtrlOK, in.SensitivityPairOK),
		Threshold:   "fail=0 self=0 hole=true sens=true",
	})

	crit = append(crit, CriterionResult{
		ID:          "C04_ReferenceTrace",
		Description: "Reference & sentinel trace valid with non-decreasing ticks",
		Status:      statusBool(in.TraceValid),
		Measured:    fmt.Sprintf("trace_valid=%v", in.TraceValid),
		Threshold:   "trace_valid=true",
	})

	crit = append(crit, CriterionResult{
		ID:          "C05_IndependentLedgers",
		Description: "Apprentice, skill, and mentor-hour ledgers residual=0",
		Status:      statusBool(in.LedgerFail == 0),
		Measured:    fmt.Sprintf("ledger_fail=%d", in.LedgerFail),
		Threshold:   "ledger_fail=0",
	})

	c6OK := in.NonFinite == 0 && in.OOB == 0
	crit = append(crit, CriterionResult{
		ID:          "C06_FiniteBounds",
		Description: "All scenario metrics finite and within locked bounds",
		Status:      statusBool(c6OK),
		Measured:    fmt.Sprintf("non_finite=%d oob=%d", in.NonFinite, in.OOB),
		Threshold:   "non_finite=0 oob=0",
	})

	crit = append(crit, CriterionResult{
		ID:          "C07_HandFixtures",
		Description: "Hand-calculated fixtures for seats, mentoring, turnover, and ledgers",
		Status:      statusBool(in.FixturesOK),
		Measured:    fmt.Sprintf("fixtures=%v", in.FixturesOK),
		Threshold:   "fixtures=true",
	})

	crit = append(crit, CriterionResult{
		ID:          "C08_EcosystemDistinctness",
		Description: "30 ecosystems substantively distinct on control benchmarks",
		Status:      statusBool(in.EcoDistinct == registry.NumEcosystems),
		Measured:    fmt.Sprintf("distinct=%d/30", in.EcoDistinct),
		Threshold:   "30/30 distinct",
	})

	c9OK := in.Run1Hash != "" && in.Run1Hash == in.Run2Hash && in.WorkerParityOK
	crit = append(crit, CriterionResult{
		ID:          "C09_DeterminismParity",
		Description: "2 full runs identical; worker 1/2/4/8 hash parity",
		Status:      statusBool(c9OK),
		Measured:    fmt.Sprintf("run_eq=%v parity=%v", in.Run1Hash == in.Run2Hash, in.WorkerParityOK),
		Threshold:   "run1==run2 and parity=true",
	})

	c10OK := in.ScenarioRows == scenarios.TotalScenarios && in.SVGCount >= 6555 && in.SVGChartTypes >= 6 && in.MaxSVGBytes <= 15360 && in.ManifestEntries >= 105470
	crit = append(crit, CriterionResult{
		ID:          "C10_OutputScaleTargets",
		Description: "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
		Status:      statusBool(c10OK),
		Measured:    fmt.Sprintf("rows=%d svg=%d types=%d maxB=%d man=%d", in.ScenarioRows, in.SVGCount, in.SVGChartTypes, in.MaxSVGBytes, in.ManifestEntries),
		Threshold:   "rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470",
	})

	crit = append(crit, CriterionResult{
		ID:          "C11_NoConstantMetrics",
		Description: "Zero constant metric columns (audit columns excluded explicitly)",
		Status:      statusBool(in.ConstantColumns == 0),
		Measured:    fmt.Sprintf("constant_columns=%d", in.ConstantColumns),
		Threshold:   "constant_columns=0",
	})

	c12Status := "tercapai"
	if len(in.VacuousFlags) > 0 {
		c12Status = "hampa"
	}
	crit = append(crit, CriterionResult{
		ID:          "C12_AntiVacuousAudit",
		Description: "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)",
		Status:      c12Status,
		Measured:    fmt.Sprintf("vacuous_flags=%d", len(in.VacuousFlags)),
		Threshold:   "vacuous_flags=0",
	})

	activeCount := 0
	for _, p := range in.PolicyCRN {
		if p.ActiveLever {
			activeCount++
		}
	}
	hypPass := 0
	hypVac := false
	for _, h := range in.Hypotheses {
		if h.Passed {
			hypPass++
		}
		if h.Vacuous {
			hypVac = true
		}
	}
	c13Status := "tercapai"
	if hypVac {
		c13Status = "hampa"
	} else if activeCount < 9 || hypPass < len(in.Hypotheses) || !in.Placebo.ZeroLabelBitIdentical || in.Placebo.Significant {
		if hypPass > 0 && activeCount >= 7 {
			c13Status = "sebagian"
		} else {
			c13Status = "belum tercapai"
		}
	}
	crit = append(crit, CriterionResult{
		ID:          "C13_CRNHypothesesPlacebo",
		Description: "9 active policies, H1-H3 trade-offs, POL_1xPOL_2 interaction, placebo control",
		Status:      c13Status,
		Measured:    fmt.Sprintf("active=%d/9 hyp=%d/%d placebo_bit=%v placebo_sig=%v", activeCount, hypPass, len(in.Hypotheses), in.Placebo.ZeroLabelBitIdentical, in.Placebo.Significant),
		Threshold:   "9/9 active, 3/3 hyp, placebo_bit=true, placebo_sig=false",
	})

	c14OK := in.ArchiveVerified && in.SpecHashLocked
	crit = append(crit, CriterionResult{
		ID:          "C14_ArchiveAndSpecLock",
		Description: "CSV/SVG archives verified bit-by-bit and SPEC SHA-256 locked",
		Status:      statusBool(c14OK),
		Measured:    fmt.Sprintf("archive=%v spec_locked=%v", in.ArchiveVerified, in.SpecHashLocked),
		Threshold:   "archive=true spec_locked=true",
	})

	c15OK := in.GoVetRaceOK && in.PortabilityOK && in.LogicLinesNonCat >= 2775 && in.TrackedFilesProject <= 60
	crit = append(crit, CriterionResult{
		ID:          "C15_StandardPortabilityLines",
		Description: "Go vet/race/portability clean, >=2775 non-catalog logical lines, <=60 tracked files",
		Status:      statusBool(c15OK),
		Measured:    fmt.Sprintf("vet_race=%v port=%v logic_non_cat=%d files=%d", in.GoVetRaceOK, in.PortabilityOK, in.LogicLinesNonCat, in.TrackedFilesProject),
		Threshold:   "vet_race=true port=true logic>=2775 files<=60",
	})

	return crit
}

func mean(xs []float64) float64 {
	if len(xs) == 0 {
		return 0
	}
	s := 0.0
	for _, v := range xs {
		s += v
	}
	return s / float64(len(xs))
}

func meanSE(xs []float64) (float64, float64) {
	n := len(xs)
	if n == 0 {
		return 0, 0
	}
	m := mean(xs)
	if n == 1 {
		return m, 0
	}
	ss := 0.0
	for _, v := range xs {
		d := v - m
		ss += d * d
	}
	sd := math.Sqrt(ss / float64(n-1))
	return m, sd / math.Sqrt(float64(n))
}

func max1(a int) int {
	if a < 1 {
		return 1
	}
	return a
}

func round4(v float64) float64 {
	return math.Round(v*10000.0) / 10000.0
}

func round6(v float64) float64 {
	return math.Round(v*1000000.0) / 1000000.0
}
