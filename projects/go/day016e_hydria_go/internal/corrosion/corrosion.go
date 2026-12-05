package corrosion

import "github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"

// MaintLedger tracks independent integer maintenance conservation.
type MaintLedger struct {
	Planned   int64
	Completed int64
	Deferred  int64
	Aborted   int64
}

// Residual returns Planned - (Completed + Deferred + Aborted).
func (m MaintLedger) Residual() int64 {
	return m.Planned - (m.Completed + m.Deferred + m.Aborted)
}

// AdvanceCorrosionAndMaintenance updates synthetic corrosion-points, triggers forced outages
// when crossing threshold, and executes scheduled/adaptive maintenance windows.
func AdvanceCorrosionAndMaintenance(
	corrPoints float64,
	corrRate float64,
	corrAccelMult float64,
	waveStress float64,
	corrThreshold float64,
	isLowTideWindow bool,
	scheduleLowTideMaint bool,
	targetedInspect bool,
	adaptivePredict bool,
	sharedMaintCapOK bool,
	ledger *MaintLedger,
) (newCorr float64, availRatio float64, forcedOutageTick int64, inMaintWindow bool) {
	// Accumulate synthetic corrosion points
	delta := rng.MulNoFMA(corrRate*corrAccelMult, 0.35+0.12*waveStress)
	newCorr = corrPoints + delta
	if newCorr > 120.0 {
		newCorr = 120.0
	}

	// Determine maintenance/inspection trigger (POL_0 has no proactive maintenance; only policies or extreme 1.15x)
	triggerMaint := false
	if targetedInspect && newCorr >= corrThreshold*0.62 {
		triggerMaint = true
	} else if adaptivePredict && newCorr >= corrThreshold*0.70 {
		triggerMaint = true
	} else if scheduleLowTideMaint && isLowTideWindow && newCorr >= corrThreshold*0.56 {
		triggerMaint = true
	}

	if triggerMaint {
		ledger.Planned++
		if !sharedMaintCapOK {
			ledger.Deferred++
		} else if waveStress > 2.6 {
			ledger.Aborted++
		} else {
			ledger.Completed++
			inMaintWindow = true
			// Inspection/maintenance reduces part of accumulated corrosion and takes a downtime window
			if targetedInspect {
				newCorr *= 0.55
			} else {
				newCorr *= 0.42
			}
		}
	}

	// Forced outage when corrosion exceeds failure threshold
	if newCorr >= corrThreshold {
		forcedOutageTick = 1
		availRatio = 0.25
		if newCorr >= corrThreshold*1.12 {
			newCorr *= 0.68
		}
	} else if inMaintWindow {
		if targetedInspect {
			availRatio = 0.35
		} else {
			availRatio = 0.45
		}
	} else {
		availRatio = 1.0 - 0.30*(newCorr/corrThreshold)
		if availRatio < 0.40 {
			availRatio = 0.40
		}
	}
	return newCorr, availRatio, forcedOutageTick, inMaintWindow
}
