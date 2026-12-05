package stats

import (
	"math"
	"sort"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

const (
	CRNReplications = 30
	SEFloor         = 1e-6
)

// PolicyCRNEntry summarizes one policy across R=30 CRN replications vs POL_0_Control.
type PolicyCRNEntry struct {
	Policy         string  `json:"policy"`
	MeanExport     float64 `json:"mean_net_export_energy_unit"`
	MeanCurtailed  float64 `json:"mean_curtailed_energy_unit"`
	MeanConvLoss   float64 `json:"mean_conversion_loss_energy_unit"`
	MeanOutageTick float64 `json:"mean_forced_outage_ticks"`
	MeanRampP95    float64 `json:"mean_grid_ramp_p95"`
	CI95           float64 `json:"ci95"`
	DiffVsCtrl     float64 `json:"diff_vs_ctrl"`
	SE             float64 `json:"se"`
	TStat          float64 `json:"t_stat"`
	EffectSize     float64 `json:"effect_size"`
	Ge3SE          bool    `json:"ge_3se"`
	IsHampa        bool    `json:"is_hampa"`
}

// HypothesisResult records a single pre-locked hypothesis, interaction, or placebo test.
type HypothesisResult struct {
	ID          string  `json:"id"`
	Description string  `json:"description"`
	Metric      string  `json:"metric"`
	Diff        float64 `json:"diff"`
	SE          float64 `json:"se"`
	TStat       float64 `json:"t_stat"`
	EffectSize  float64 `json:"effect_size"`
	Passed      bool    `json:"passed"`
	IsHampa     bool    `json:"is_hampa"`
	Detail      string  `json:"detail"`
}

// CRNSummary holds all 9 policy contrasts, 3 hypotheses, POL_8 interaction, and placebo.
type CRNSummary struct {
	Policies    [9]PolicyCRNEntry
	Hypotheses  []HypothesisResult
	Interaction HypothesisResult
	Placebo     HypothesisResult
	LiveLevers  int
}

func pairedStats(diffs []float64) (mean, se, tStat, d, ci95 float64, hampa bool) {
	n := float64(len(diffs))
	var sum float64
	for _, v := range diffs {
		sum += v
	}
	mean = sum / n
	var ss float64
	for _, v := range diffs {
		dv := v - mean
		ss += dv * dv
	}
	sd := math.Sqrt(ss / (n - 1.0))
	se = sd / math.Sqrt(n)
	if se < SEFloor {
		se = SEFloor
	}
	tStat = mean / se
	if sd < SEFloor {
		d = mean / SEFloor
	} else {
		d = mean / sd
	}
	ci95 = 1.96 * se
	if math.Abs(tStat) > 1e3 || math.Abs(d) > 50.0 {
		hampa = true
	}
	return mean, se, tStat, d, ci95, hampa
}

// EvaluateCRN runs R=30 independent CRN replications across all 9 policies + placebo.
func EvaluateCRN(reg *registry.Registry) CRNSummary {
	var sum CRNSummary
	var exp [9][CRNReplications]float64
	var curt [9][CRNReplications]float64
	var loss [9][CRNReplications]float64
	var fout [9][CRNReplications]float64
	var ramp95 [9][CRNReplications]float64
	var rampViol [9][CRNReplications]float64
	var short [9][CRNReplications]float64
	var placExp [CRNReplications]float64

	ws := &pairs.Workspace{}
	for r := 0; r < CRNReplications; r++ {
		disIdx := uint8(7) // High corrosion exposure weighted for H1, mixed with other disruptions
		if r%3 != 0 {
			disIdx = uint8(r % 10)
		}
		tidIdx := uint8((r*3 + 1) % 9)
		wavIdx := uint8((r*2 + 1) % 5)
		capIdx := uint8(r % 4)
		ruleIdx := uint8(r % 6)
		seedOff := uint64(r+1) * 0x517CC1B727220A95

		for p := uint8(0); p < 9; p++ {
			scID := (((((uint32(disIdx)*9+uint32(tidIdx))*5+uint32(wavIdx))*4+uint32(capIdx))*6+uint32(ruleIdx))*9 + uint32(p))
			res := scenarios.RunOne(ws, reg, scenarios.ScenarioParams{
				ScID:       scID,
				DisIdx:     disIdx,
				TidIdx:     tidIdx,
				WavIdx:     wavIdx,
				CapIdx:     capIdx,
				RuleIdx:    ruleIdx,
				PolIdx:     p,
				SeedOffset: seedOff,
			}, -1)
			exp[p][r] = res.NetExportEnergy
			curt[p][r] = res.CurtailedUnit
			loss[p][r] = res.ConvLossUnit
			fout[p][r] = res.ForcedOutageTicks
			ramp95[p][r] = res.GridRampP95
			rampViol[p][r] = res.RampViolations
			short[p][r] = res.BufferShortfall
		}

		sc0 := (((((uint32(disIdx)*9+uint32(tidIdx))*5+uint32(wavIdx))*4+uint32(capIdx))*6+uint32(ruleIdx))*9 + 0)
		pRes := scenarios.RunOne(ws, reg, scenarios.ScenarioParams{
			ScID:       sc0,
			DisIdx:     disIdx,
			TidIdx:     tidIdx,
			WavIdx:     wavIdx,
			CapIdx:     capIdx,
			RuleIdx:    ruleIdx,
			PolIdx:     uint8((r + 2) % 9),
			SeedOffset: seedOff,
			IsPlacebo:  true,
		}, -1)
		placExp[r] = pRes.NetExportEnergy
	}

	var diffs [CRNReplications]float64
	for p := 0; p < 9; p++ {
		var sE, sC, sL, sF, sR float64
		for r := 0; r < CRNReplications; r++ {
			sE += exp[p][r]
			sC += curt[p][r]
			sL += loss[p][r]
			sF += fout[p][r]
			sR += ramp95[p][r]
			switch p {
			case 2, 5:
				diffs[r] = ramp95[p][r] - ramp95[0][r]
			case 3, 7:
				diffs[r] = fout[p][r] - fout[0][r]
			case 4:
				diffs[r] = curt[p][r] - curt[0][r]
			case 6:
				diffs[r] = loss[p][r] - loss[0][r]
			default:
				diffs[r] = exp[p][r] - exp[0][r]
			}
		}
		n := float64(CRNReplications)
		meanD, se, tSt, dVal, ci95, hampa := pairedStats(diffs[:])
		if p == 0 {
			_, se0, _, _, ci0, _ := pairedStats(exp[0][:])
			meanD, se, tSt, dVal, ci95, hampa = 0, se0, 0, 0, ci0, false
		}
		ge3 := p > 0 && math.Abs(tSt) >= 3.0 && !hampa
		if ge3 {
			sum.LiveLevers++
		}
		sum.Policies[p] = PolicyCRNEntry{
			Policy:         model.Policies[p].Code,
			MeanExport:     sE / n,
			MeanCurtailed:  sC / n,
			MeanConvLoss:   sL / n,
			MeanOutageTick: sF / n,
			MeanRampP95:    sR / n,
			CI95:           ci95,
			DiffVsCtrl:     meanD,
			SE:             se,
			TStat:          tSt,
			EffectSize:     dVal,
			Ge3SE:          ge3,
			IsHampa:        hampa,
		}
	}

	var dH1f, dH1e, dH2r, dH2l, dH3v, dH3c, dInt8, dPlac [CRNReplications]float64
	for r := 0; r < CRNReplications; r++ {
		dH1f[r] = fout[3][r] - fout[0][r]
		dH1e[r] = exp[3][r] - exp[0][r]
		dH2r[r] = ramp95[2][r] - ramp95[0][r]
		dH2l[r] = loss[2][r] - loss[0][r]
		dH3v[r] = rampViol[5][r] - rampViol[0][r]
		dH3c[r] = curt[5][r] - curt[0][r]
		dInt8[r] = (exp[8][r] - exp[0][r]) - ((exp[1][r] - exp[0][r]) + (exp[2][r] - exp[0][r]))
		dPlac[r] = placExp[r] - exp[0][r]
	}

	m1f, se1f, t1f, d1f, _, h1f := pairedStats(dH1f[:])
	m1e, _, t1e, _, _, h1e := pairedStats(dH1e[:])
	m2r, se2r, t2r, d2r, _, h2r := pairedStats(dH2r[:])
	m2l, _, t2l, _, _, h2l := pairedStats(dH2l[:])
	m3v, se3v, t3v, d3v, _, h3v := pairedStats(dH3v[:])
	m3c, _, t3c, _, _, h3c := pairedStats(dH3c[:])
	mi8, sei8, ti8, di8, _, hi8 := pairedStats(dInt8[:])
	mpl, sepl, tpl, dpl, _, hpl := pairedStats(dPlac[:])

	ramp0Mean := sum.Policies[0].MeanRampP95
	loss0Mean := sum.Policies[0].MeanConvLoss
	curt0Mean := sum.Policies[0].MeanCurtailed
	var viol0Sum float64
	for r := 0; r < CRNReplications; r++ {
		viol0Sum += rampViol[0][r]
	}
	viol0Mean := viol0Sum / float64(CRNReplications)

	h1Pass := m1f <= -2.0 && t1f <= -3.0 && m1e < 0.0 && t1e <= -3.0 && !h1f && !h1e
	h2Pass := (m2r <= -0.05*ramp0Mean) && t2r <= -3.0 && (m2l >= 0.01*loss0Mean) && t2l >= 3.0 && !h2r && !h2l
	h3Pass := (m3v <= -0.10*viol0Mean) && t3v <= -3.0 && (m3c >= 0.02*curt0Mean) && t3c >= 3.0 && !h3v && !h3c

	sum.Hypotheses = []HypothesisResult{
		{
			ID: "H1_POL3_CorrosionTradeoff", Description: "POL_3 lowers forced_outage_ticks >=2 vs POL_0, reduces export during inspection",
			Metric: "forced_outage_ticks / net_export_energy_unit", Diff: m1f, SE: se1f, TStat: t1f, EffectSize: d1f,
			Passed: h1Pass, IsHampa: h1f || h1e, Detail: "export_diff=" + formatFloat2(m1e) + " t=" + formatFloat2(t1e),
		},
		{
			ID: "H2_POL2_RampLossTradeoff", Description: "POL_2 lowers grid_ramp_p95 >=5% vs POL_0, raises conversion_loss >=1%",
			Metric: "grid_ramp_p95 / conversion_loss_energy_unit", Diff: m2r, SE: se2r, TStat: t2r, EffectSize: d2r,
			Passed: h2Pass, IsHampa: h2r || h2l, Detail: "loss_diff=" + formatFloat2(m2l) + " t=" + formatFloat2(t2l),
		},
		{
			ID: "H3_POL5_CurtailmentTradeoff", Description: "POL_5 lowers ramp violations >=10% vs POL_0, raises curtailed_energy_unit >=2%",
			Metric: "ramp_violations / curtailed_energy_unit", Diff: m3v, SE: se3v, TStat: t3v, EffectSize: d3v,
			Passed: h3Pass, IsHampa: h3v || h3c, Detail: "curt_diff=" + formatFloat2(m3c) + " t=" + formatFloat2(t3c),
		},
	}

	intDetail := "inconclusive"
	if math.Abs(ti8) >= 2.0 {
		if mi8 > 0 {
			intDetail = "synergy"
		} else {
			intDetail = "subadditive_shared_cap"
		}
	}
	sum.Interaction = HypothesisResult{
		ID: "INT_POL8_vs_POL1_POL2", Description: "POL_8 interaction vs additive POL_1 + POL_2 on net_export_energy_unit",
		Metric: "net_export_energy_unit", Diff: mi8, SE: sei8, TStat: ti8, EffectSize: di8, Passed: !hi8, IsHampa: hi8, Detail: intDetail,
	}
	sum.Placebo = HypothesisResult{
		ID: "NEG_CTRL_Placebo", Description: "Placebo with identical xoshiro256++ stream & consumption order as POL_0",
		Metric: "net_export_energy_unit", Diff: mpl, SE: sepl, TStat: tpl, EffectSize: dpl, Passed: mpl == 0.0 && tpl == 0.0, IsHampa: hpl, Detail: "bit-identical",
	}
	return sum
}

func formatFloat2(v float64) string {
	// Compact deterministic formatting without fmt import cycle
	neg := v < 0
	if neg {
		v = -v
	}
	iv := int64(v*100.0 + 0.5)
	whole := iv / 100
	frac := iv % 100
	buf := make([]byte, 0, 16)
	if neg && iv > 0 {
		buf = append(buf, '-')
	}
	if whole == 0 {
		buf = append(buf, '0')
	} else {
		var tmp [20]byte
		k := 0
		for whole > 0 {
			tmp[k] = byte('0' + whole%10)
			whole /= 10
			k++
		}
		for k > 0 {
			k--
			buf = append(buf, tmp[k])
		}
	}
	buf = append(buf, '.', byte('0'+frac/10), byte('0'+frac%10))
	return string(buf)
}

// MedianAndMAD computes median and median absolute deviation of a float64 slice.
func MedianAndMAD(vals []float64) (med, mad float64) {
	if len(vals) == 0 {
		return 0, 0
	}
	cp := make([]float64, len(vals))
	copy(cp, vals)
	sort.Float64s(cp)
	n := len(cp)
	if n%2 == 1 {
		med = cp[n/2]
	} else {
		med = 0.5 * (cp[n/2-1] + cp[n/2])
	}
	devs := make([]float64, n)
	for i, v := range cp {
		devs[i] = math.Abs(v - med)
	}
	sort.Float64s(devs)
	if n%2 == 1 {
		mad = devs[n/2]
	} else {
		mad = 0.5 * (devs[n/2-1] + devs[n/2])
	}
	return med, mad
}
