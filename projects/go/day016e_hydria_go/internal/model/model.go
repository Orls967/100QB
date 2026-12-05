package model

import "math"

// CapacityLevels holds the 4 synthetic converter/cable/buffer capacity multipliers (CAP_0-CAP_3).
var CapacityLevels = [4]float64{0.70, 0.90, 1.12, 1.35}

// RuleNames holds the 6 dispatch/maintenance priority rules (RULE_0-RULE_5).
var RuleNames = [6]string{
	"RULE_0_TideWindow", "RULE_1_NetEnergy", "RULE_2_CorrosionFirst",
	"RULE_3_BufferReserve", "RULE_4_CableCongestion", "RULE_5_JointAdaptive",
}

// PolicyConfig defines the 9 policies (POL_0-POL_8) with explicit causal levers.
type PolicyConfig struct {
	ID                  uint8
	Code                string
	LowTideMaint        bool
	AdaptiveBuffer      bool
	TargetedInspect     bool
	BackupCableRoute    bool
	RampLimitEnergy     float64
	ReserveSoCFrac      float64
	AdaptivePredict     bool
	SharedCapCeiling    float64
	ExtraLossRate       float64
	CableCapBoost       float64
	MaintCapLimitFrac   float64
}

// Policies holds the 9 locked SIM-03 policies.
var Policies = [9]PolicyConfig{
	{0, "POL_0_Control", false, false, false, false, 999.0, 0.05, false, 2.00, 0.00, 0.00, 1.00},
	{1, "POL_1_LowTideMaint", true, false, false, false, 999.0, 0.05, false, 2.00, 0.00, 0.00, 1.00},
	{2, "POL_2_AdaptiveBuffer", false, true, false, false, 10.5, 0.15, false, 2.00, 0.045, 0.00, 1.00},
	{3, "POL_3_TargetedCorrInspect", false, false, true, false, 999.0, 0.05, false, 2.00, 0.00, 0.00, 1.00},
	{4, "POL_4_BackupCableRoute", false, false, false, true, 999.0, 0.05, false, 2.00, 0.015, 0.28, 1.00},
	{5, "POL_5_ExportRampLimiter", false, false, false, false, 3.2, 0.05, false, 2.00, 0.00, 0.00, 1.00},
	{6, "POL_6_ReserveSoC", false, false, false, false, 999.0, 0.30, false, 2.00, 0.012, 0.00, 1.00},
	{7, "POL_7_AdaptiveCorrMaint", false, false, false, false, 999.0, 0.05, true, 2.00, 0.00, 0.00, 1.00},
	{8, "POL_8_BalancedPackage", true, true, false, false, 11.5, 0.14, false, 0.85, 0.032, 0.00, 0.72},
}

// EnergyLedger tracks independent integer energy-unit conservation.
// captured + initial_buffer = exported + curtailed + conversion_loss + ending_buffer
type EnergyLedger struct {
	Captured      int64
	InitialBuffer int64
	Exported      int64
	Curtailed     int64
	ConvLoss      int64
	EndingBuffer  int64
}

// Residual returns (Captured + InitialBuffer) - (Exported + Curtailed + ConvLoss + EndingBuffer).
func (e EnergyLedger) Residual() int64 {
	return (e.Captured + e.InitialBuffer) - (e.Exported + e.Curtailed + e.ConvLoss + e.EndingBuffer)
}

// DispatchEnergyThroughBufferAndGrid routes discrete energy-units through TidalGates/WaveBuoys -> CableLanding -> GridBuffers.
func DispatchEnergyThroughBufferAndGrid(
	rawEnergyInt int64,
	bufferSoC int64,
	bufferCap int64,
	converterCap int64,
	cableCap int64,
	exportCap int64,
	prevExport int64,
	lossRate float64,
	pol PolicyConfig,
	ruleID uint8,
) (newBufferSoC int64, exportedNow int64, curtailedNow int64, lossNow int64, shortfallNow int64, rampDelta float64, rampViolation int64) {
	if rawEnergyInt < 0 {
		rawEnergyInt = 0
	}
	// Converter limit
	convIn := rawEnergyInt
	if convIn > converterCap {
		curtailedNow += convIn - converterCap
		convIn = converterCap
	}

	// Conversion & buffer cycle loss (integer)
	effLossRate := lossRate + pol.ExtraLossRate
	if effLossRate > 0.35 {
		effLossRate = 0.35
	}
	lossNow = int64(math.Round(float64(convIn) * effLossRate))
	if lossNow > convIn {
		lossNow = convIn
	}
	netConv := convIn - lossNow

	// Cable landing limit
	effCable := int64(math.Round(float64(cableCap) * (1.0 + pol.CableCapBoost)))
	if ruleID == 4 { // RULE_4_CableCongestion
		effCable = int64(math.Round(float64(effCable) * 1.08))
	}
	if netConv > effCable {
		curtailedNow += netConv - effCable
		netConv = effCable
	}

	// Buffer storage & export dispatch
	effBufCap := bufferCap
	if pol.SharedCapCeiling < 1.5 {
		effBufCap = int64(math.Round(float64(bufferCap) * pol.SharedCapCeiling))
	}
	reserveMin := int64(math.Round(float64(effBufCap) * pol.ReserveSoCFrac))
	availPool := bufferSoC + netConv

	targetExport := int64(14)
	if pol.AdaptiveBuffer {
		// Smooth export toward rolling target
		targetExport = (prevExport + netConv) / 2
		if targetExport < 8 {
			targetExport = 8
		}
	} else {
		targetExport = netConv
		if bufferSoC > reserveMin+6 {
			targetExport += (bufferSoC - reserveMin) / 3
		}
	}

	maxExport := exportCap
	rampLim := int64(math.Round(pol.RampLimitEnergy))
	if rampLim < 500 {
		if targetExport > prevExport+rampLim {
			targetExport = prevExport + rampLim
		} else if targetExport < prevExport-rampLim {
			targetExport = prevExport - rampLim
		}
	}
	if targetExport > maxExport {
		targetExport = maxExport
	}
	if targetExport < 0 {
		targetExport = 0
	}

	// Export cannot exceed availPool - reserveMin (unless reserveMin > availPool, in which case keep availPool)
	deliverable := availPool - reserveMin
	if deliverable < 0 {
		deliverable = 0
	}
	if targetExport > deliverable {
		shortfallNow = targetExport - deliverable
		exportedNow = deliverable
	} else {
		exportedNow = targetExport
	}

	remPool := availPool - exportedNow
	if remPool > effBufCap {
		curtailedNow += remPool - effBufCap
		newBufferSoC = effBufCap
	} else {
		newBufferSoC = remPool
	}

	rampDelta = math.Abs(float64(exportedNow - prevExport))
	if rampDelta > 12.0 {
		rampViolation = 1
	}
	return newBufferSoC, exportedNow, curtailedNow, lossNow, shortfallNow, rampDelta, rampViolation
}
