package resource

import (
	"math"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
)

// TidalRegime defines one of the 9 synthetic tidal forcing regimes (TID_0-TID_8).
type TidalRegime struct {
	ID          uint8
	Code        string
	PhaseOffset float64
	SlackRatio  float64
	SpringAmp   float64
	FloodAsym   float64
	WindowWidth float64
}

// TidalRegimes holds the 9 distinct synthetic tidal phase/window regimes.
var TidalRegimes = [9]TidalRegime{
	{0, "TID_0_Aligned", 0.00, 0.15, 0.25, 1.00, 1.00},
	{1, "TID_1_PhaseShifted", 1.10, 0.18, 0.25, 1.00, 1.00},
	{2, "TID_2_LongSlack", 0.30, 0.36, 0.20, 1.00, 0.85},
	{3, "TID_3_ShortSlack", 0.15, 0.06, 0.22, 1.00, 1.12},
	{4, "TID_4_SpringNeapSync", 0.00, 0.14, 0.48, 1.05, 1.00},
	{5, "TID_5_SpringNeapAnti", 1.57, 0.20, 0.45, 0.95, 0.92},
	{6, "TID_6_FloodEbbAsym", 0.40, 0.16, 0.28, 1.35, 0.96},
	{7, "TID_7_MixedSemiDiurnal", 0.75, 0.22, 0.32, 0.82, 0.90},
	{8, "TID_8_NarrowWindow", 0.20, 0.30, 0.30, 1.10, 0.72},
}

// WaveRegime defines one of the 5 synthetic wave spectrum regimes (WAV_0-WAV_4).
type WaveRegime struct {
	ID           uint8
	Code         string
	WeibullShape float64
	WeibullScale float64
	BurstProb    float64
	BurstMult    float64
	AltCalmStorm bool
}

// WaveRegimes holds the 5 distinct synthetic wave spectrum regimes.
var WaveRegimes = [5]WaveRegime{
	{0, "WAV_0_NarrowLow", 2.8, 0.75, 0.02, 1.25, false},
	{1, "WAV_1_NarrowMed", 2.5, 1.05, 0.04, 1.35, false},
	{2, "WAV_2_WideTail", 1.45, 1.18, 0.07, 1.55, false},
	{3, "WAV_3_ClusterBurst", 1.65, 1.12, 0.16, 1.95, false},
	{4, "WAV_4_AltCalmStorm", 2.0, 1.00, 0.05, 1.75, true},
}

// Disruption defines one of the 10 synthetic disruption profiles (D0-D9).
type Disruption struct {
	ID            uint8
	Code          string
	StartStep     int
	Duration      int
	SlackAdd      float64
	PhaseShift    float64
	WaveMult      float64
	GateJamFrac   float64
	CableCapMult  float64
	CorrAccelMult float64
	ExportCapMult float64
}

// Disruptions holds the 10 locked synthetic disruption profiles.
var Disruptions = [10]Disruption{
	{0, "D0_Nominal", 0, 0, 0.00, 0.00, 1.00, 0.00, 1.00, 1.00, 1.00},
	{1, "D1_SlackTideExtension", 120, 75, 0.22, 0.00, 1.00, 0.00, 1.00, 1.00, 1.00},
	{2, "D2_PhaseWindowShift", 90, 140, 0.00, 1.25, 1.00, 0.00, 1.00, 1.00, 1.00},
	{3, "D3_ProlongedWaveCalm", 110, 240, 0.00, 0.00, 0.38, 0.00, 1.00, 0.90, 1.00},
	{4, "D4_StormWaveBurst", 180, 45, 0.00, 0.00, 2.35, 0.00, 0.92, 1.45, 1.00},
	{5, "D5_GateActuatorJam", 150, 120, 0.00, 0.00, 1.00, 0.35, 1.00, 1.05, 1.00},
	{6, "D6_CableOutage", 200, 95, 0.00, 0.00, 1.00, 0.00, 0.55, 1.00, 0.90},
	{7, "D7_CorrosionAcceleration", 60, 280, 0.00, 0.00, 1.05, 0.00, 1.00, 2.25, 1.00},
	{8, "D8_GridExportCap", 140, 160, 0.00, 0.00, 1.00, 0.00, 1.00, 1.00, 0.58},
	{9, "D9_CompoundStormGridShock", 170, 110, 0.05, 0.30, 1.95, 0.12, 0.78, 1.55, 0.55},
}

// ComputeTidalAndWaveInput computes synthetic tidal and wave energy inputs at step t.
// Uses deterministic cyclic tidal forcing + Weibull/clustered-burst wave generation.
func ComputeTidalAndWaveInput(
	prng *rng.Xoshiro256,
	step int,
	tid TidalRegime,
	wav WaveRegime,
	dis Disruption,
	inDis bool,
	tidalW float64,
	waveW float64,
	waveCluster *bool,
) (tidalEnergy float64, waveEnergy float64, isLowTideWindow bool) {
	phase := tid.PhaseOffset
	slack := tid.SlackRatio
	wMult := 1.0
	if inDis {
		phase += dis.PhaseShift
		slack = math.Min(0.65, slack+dis.SlackAdd)
		wMult = dis.WaveMult
	}

	// Deterministic cyclic tidal forcing (semi-diurnal + spring-neap envelope)
	omega := 2.0 * math.Pi / 24.0
	springEnv := 1.0 + tid.SpringAmp*math.Sin(2.0*math.Pi*float64(step)/280.0)
	rawSin := math.Sin(omega*float64(step) + phase)
	asym := 1.0
	if rawSin < 0 {
		asym = 1.0 / math.Max(0.5, tid.FloodAsym)
	} else {
		asym = tid.FloodAsym
	}
	tideRaw := rawSin * rawSin * springEnv * asym * tid.WindowWidth
	isLowTideWindow = (rawSin * rawSin) <= slack
	if isLowTideWindow {
		tideRaw *= 0.25
	}
	tidalEnergy = math.Max(0.0, 16.0*tidalW*tideRaw)

	// Wave input: Weibull + Markov-like burst cluster or calm/storm alternation
	if wav.AltCalmStorm {
		if (step/45)%2 == 1 {
			wMult *= 1.55
		} else {
			wMult *= 0.50
		}
	} else {
		if *waveCluster {
			if prng.NextFloat64() < 0.30 {
				*waveCluster = false
			}
			wMult *= wav.BurstMult
		} else if prng.NextFloat64() < wav.BurstProb {
			*waveCluster = true
			wMult *= wav.BurstMult
		}
	}

	h := prng.Weibull(wav.WeibullShape, wav.WeibullScale)
	waveEnergy = math.Max(0.0, 12.0*waveW*h*wMult)
	return tidalEnergy, waveEnergy, isLowTideWindow
}
