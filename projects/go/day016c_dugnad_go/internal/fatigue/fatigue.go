package fatigue

import "github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"

// Regime defines one of the 9 synthetic fatigue accumulation/recovery regimes (F0-F8).
type Regime struct {
	ID       uint8
	Code     string
	LoadRate float64
	RecRate  float64
	RestStep float64
}

// Regimes holds the 9 locked synthetic fatigue regimes.
var Regimes = [9]Regime{
	{0, "F0_LowLoadFastRec", 0.014, 0.048, 0.012},
	{1, "F1_LowLoadModRec", 0.018, 0.038, 0.010},
	{2, "F2_LowLoadSlowRec", 0.022, 0.028, 0.008},
	{3, "F3_MedLoadFastRec", 0.025, 0.042, 0.011},
	{4, "F4_MedLoadModRec", 0.030, 0.032, 0.009},
	{5, "F5_MedLoadSlowRec", 0.035, 0.022, 0.007},
	{6, "F6_HighLoadFastRec", 0.038, 0.036, 0.010},
	{7, "F7_HighLoadModRec", 0.044, 0.026, 0.008},
	{8, "F8_HighLoadSlowRec", 0.050, 0.016, 0.006},
}

// VolunteerLedger tracks synthetic volunteer-minute conservation independently.
type VolunteerLedger struct {
	Total       int64
	Assigned    int64
	Rest        int64
	Idle        int64
	Unavailable int64
}

// Residual returns Total - (Assigned + Rest + Idle + Unavailable).
func (l VolunteerLedger) Residual() int64 {
	return l.Total - (l.Assigned + l.Rest + l.Idle + l.Unavailable)
}

// IsOnShift determines whether shiftGroup (0..2) is scheduled at step t under staggered/non-staggered rules.
func IsOnShift(step int, shiftGroup uint8, staggered bool, handoverGapMult float64, absWindow bool) bool {
	if staggered {
		// Staggered 8-hour-equivalent blocks (210-tick shifts with 70-tick offset)
		phase := (step + int(shiftGroup)*70) % 210
		if absWindow && phase >= 195 && handoverGapMult > 0.6 {
			return false
		}
		return phase < 155
	}
	// Standard aligned 3-shift cycle: 2 active groups, 1 resting
	block := (step / 105) % 3
	if absWindow && (step%105) < 12 && handoverGapMult > 0.6 {
		return false
	}
	return uint8(block) != shiftGroup
}

// UpdateFatigueAndRecovery updates synthetic fatigue for an entity based on assignment or rest/off-shift.
func UpdateFatigueAndRecovery(
	fatigue float64,
	assigned bool,
	onShift bool,
	reg Regime,
	sens float64,
	concurrencyRatio float64,
	restBonusMult float64,
) float64 {
	if assigned {
		delta := rng.MulNoFMA(reg.LoadRate*sens, 1.0+0.28*concurrencyRatio)
		f := fatigue + delta
		if f > 1.0 {
			return 1.0
		}
		return f
	}
	recMult := restBonusMult
	if !onShift {
		recMult *= 1.15
	}
	f := fatigue*(1.0-reg.RecRate*recMult) - reg.RestStep*recMult
	if f < 0.0 {
		return 0.0
	}
	return f
}

// ComputeEffectiveAvailability computes effective team capacity and availability status.
func ComputeEffectiveAvailability(
	fatigue float64,
	fatigueCap float64,
	onShift bool,
	baseCap int,
	capScale float64,
) (avail bool, effCap int) {
	if !onShift || fatigue >= fatigueCap {
		return false, 0
	}
	compFactor := 1.0 - 0.50*fatigue
	if compFactor < 0.25 {
		compFactor = 0.25
	}
	raw := float64(baseCap) * capScale * compFactor
	c := int(raw + 0.5)
	if c < 1 {
		c = 1
	}
	return true, c
}
