package model

import "day011f_kintsugi_go/internal/registry"

// ObjectLedger enforces exact integer conservation of cultural/archival objects:
// ObjectsIn == SalvagedReplicated + Migrated + Rejected + RuleLost + Stored.
type ObjectLedger struct {
	ObjectsIn          int64
	SalvagedReplicated int64
	Migrated           int64
	Rejected           int64
	RuleLost           int64
	Stored             int64
}

type EcosystemMetricResult struct {
	EcoID           int
	Code            string
	Name            string
	PrimaryName     string
	PrimaryVal      float64
	SecondaryName   string
	SecondaryVal    float64
	ObjectsIn       int64
	Salvaged        int64
	Migrated        int64
	Rejected        int64
	RuleLost        int64
	Stored          int64
	PreserveRatio   float64
	CapUtil         float64
	SynthRiskImpact float64
	BenchmarkDelta  float64
}

func EvaluateObjectLot(offered, damagePPM, tolPPM, yieldBP, degradeBP, availCap, directSalvageBP int32) ObjectLedger {
	var l ObjectLedger
	if offered <= 0 {
		return l
	}
	l.ObjectsIn = int64(offered)
	if availCap <= 0 {
		l.Stored = int64(offered)
		return l
	}
	accCap := offered
	if availCap < offered {
		accCap = availCap
	}
	l.Stored = int64(offered - accCap)
	if damagePPM > tolPPM {
		l.Rejected = int64(accCap)
		return l
	}
	denom := tolPPM
	if denom <= 0 {
		denom = 1
	}
	penBP := int32((int64(damagePPM) * 1150) / int64(denom))
	effYield := yieldBP - penBP - (degradeBP / 3)
	if effYield < 2500 {
		effYield = 2500
	}
	if effYield > 9950 {
		effYield = 9950
	}
	useful := (int64(accCap) * int64(effYield)) / 10000
	l.RuleLost = int64(accCap) - useful
	ds := directSalvageBP
	if ds < 0 {
		ds = 0
	} else if ds > 10000 {
		ds = 10000
	}
	l.SalvagedReplicated = (useful * int64(ds)) / 10000
	l.Migrated = useful - l.SalvagedReplicated
	return l
}

func (l ObjectLedger) IsBalanced() bool {
	if l.ObjectsIn < 0 || l.SalvagedReplicated < 0 || l.Migrated < 0 || l.Rejected < 0 || l.RuleLost < 0 || l.Stored < 0 {
		return false
	}
	return (l.SalvagedReplicated + l.Migrated + l.Rejected + l.RuleLost + l.Stored) == l.ObjectsIn
}

func VerifyModelFixturesAndNegatives() bool {
	// Hand-calculated clean lot: effYield = 9000 - 0 - 100 = 8900 => useful=8900, lost=1100, salv=3560, mig=5340
	f1 := EvaluateObjectLot(10000, 0, 4000, 9000, 300, 20000, 4000)
	if !f1.IsBalanced() || f1.SalvagedReplicated != 3560 || f1.Migrated != 5340 || f1.RuleLost != 1100 {
		return false
	}
	// Negative control 1: zero-capacity => stored=10000, useful=0
	nc1 := EvaluateObjectLot(10000, 400, 4000, 9000, 300, 0, 4000)
	if !nc1.IsBalanced() || nc1.Stored != 10000 || nc1.SalvagedReplicated != 0 || nc1.Migrated != 0 {
		return false
	}
	// Negative control 2: damage > tol => rejected=10000, useful=0
	nc2 := EvaluateObjectLot(10000, 4500, 4000, 9000, 300, 15000, 4000)
	if !nc2.IsBalanced() || nc2.Rejected != 10000 || nc2.SalvagedReplicated != 0 || nc2.Migrated != 0 {
		return false
	}
	// Negative control 3: zero offer => all 0
	nc3 := EvaluateObjectLot(0, 100, 4000, 9000, 300, 15000, 4000)
	if !nc3.IsBalanced() || nc3.ObjectsIn != 0 {
		return false
	}
	return true
}

func clamp01(v float64) float64 {
	if v < 0.0 {
		return 0.0
	}
	if v > 1.0 {
		return 1.0
	}
	return v
}

func ComputeEcosystemMetrics(
	ecoID int,
	objIn, salv, mig, rej, lost, stored int64,
	avgDamagePPM, capUtil, crossShare float64,
) EcosystemMetricResult {
	eco := &registry.Ecosystems[ecoID]
	useful := salv + mig
	denom := float64(objIn)
	if denom < 1.0 {
		denom = 1.0
	}
	presRatio := float64(useful) / denom
	salvShare := 0.0
	if useful > 0 {
		salvShare = float64(salv) / float64(useful)
	}
	rejRate := float64(rej) / denom
	lossRate := float64(lost) / denom
	storedRate := float64(stored) / denom
	tolDen := float64(eco.RejectThreshPPM)
	if tolDen < 1.0 {
		tolDen = 1.0
	}
	dmgNorm := avgDamagePPM / tolDen

	primary := presRatio
	secondary := rejRate

	switch ecoID {
	case 0: // PaperManuscript
		primary = clamp01(0.95 - float64(0.18*dmgNorm) - float64(0.10*lossRate))
		secondary = rejRate
	case 1: // PhotoNegative
		primary = clamp01(presRatio * (1.0 - float64(0.14*dmgNorm)))
		secondary = clamp01(float64(0.25*dmgNorm) + float64(0.35*lossRate))
	case 2: // FilmReel
		primary = clamp01(float64(mig)/denom + float64(0.85*float64(salv)/denom))
		secondary = lossRate + float64(0.2*rejRate)
	case 3: // MagneticTape
		primary = clamp01(presRatio * (0.90 + float64(0.10*capUtil)))
		secondary = lossRate
	case 4: // VinylShellac
		primary = clamp01(0.94 - float64(0.16*rejRate) - float64(0.12*dmgNorm))
		secondary = rejRate
	case 5: // OpticalDisc
		primary = clamp01(presRatio * (1.0 - float64(0.08*lossRate)))
		secondary = lossRate + float64(0.15*dmgNorm)
	case 6: // BornDigitalDocs
		primary = clamp01(0.98 - float64(0.12*dmgNorm) - float64(0.06*rejRate))
		secondary = clamp01(rejRate + float64(0.5*lossRate))
	case 7: // WebArchive
		primary = clamp01(presRatio * (0.91 + float64(0.09*crossShare)))
		secondary = rejRate + float64(0.3*storedRate)
	case 8: // SourceCodeHeritage
		primary = clamp01((float64(salv) + float64(0.93*float64(mig))) / denom)
		secondary = clamp01(rejRate + float64(0.25*lossRate))
	case 9: // ScientificDatasets
		primary = clamp01(0.96 - float64(0.15*dmgNorm) - float64(0.08*lossRate))
		secondary = lossRate
	case 10: // MapsAtlases
		primary = clamp01(float64(salv)/denom + float64(0.75*float64(mig)/denom))
		secondary = lossRate + float64(0.2*storedRate)
	case 11: // ArchitectureDrawings
		primary = clamp01(presRatio * (0.92 - float64(0.10*dmgNorm)))
		secondary = lossRate
	case 12: // TextileArtifacts
		primary = clamp01(0.93 - float64(0.20*lossRate) - float64(0.14*dmgNorm))
		secondary = lossRate + float64(0.1*dmgNorm)
	case 13: // CeramicsArchaeology (Kintsugi)
		primary = clamp01(salvShare*presRatio + float64(0.45*presRatio))
		secondary = rejRate
	case 14: // OralHistories
		primary = clamp01(presRatio * (0.89 + float64(0.11*crossShare)))
		secondary = rejRate + float64(0.2*storedRate)
	case 15: // LanguageCorpora
		primary = clamp01(0.95 - float64(0.14*dmgNorm) - float64(0.07*rejRate))
		secondary = lossRate + float64(0.15*rejRate)
	case 16: // NewspaperMicrofilm
		primary = clamp01(float64(mig)/denom + float64(0.82*float64(salv)/denom))
		secondary = rejRate
	case 17: // ProvenanceRegistry
		primary = clamp01(0.97 - float64(0.13*rejRate) - float64(0.09*dmgNorm))
		secondary = rejRate
	case 18: // LegalRecords
		primary = clamp01(presRatio * (0.94 - float64(0.06*storedRate)))
		secondary = rejRate + storedRate
	case 19: // NaturalHistorySpecimens
		primary = clamp01(0.91 - float64(0.19*lossRate) - float64(0.15*dmgNorm))
		secondary = lossRate
	case 20: // HerbariumSeedbank
		primary = clamp01(presRatio * (0.92 + float64(0.08*capUtil)))
		secondary = lossRate + float64(0.2*dmgNorm)
	case 21: // SoftwareGamePreservation
		primary = clamp01(presRatio * (0.90 + float64(0.10*crossShare)))
		secondary = rejRate + float64(0.25*dmgNorm)
	case 22: // SatelliteImagery
		primary = clamp01(0.96 - float64(0.15*dmgNorm) - float64(0.07*lossRate))
		secondary = lossRate
	case 23: // MusicScoresRecordings
		primary = clamp01(presRatio * (0.88 + float64(0.12*(1.0-rejRate))))
		secondary = rejRate + float64(0.2*storedRate)
	default: // 24: CommunityHeritageItems
		primary = clamp01(salvShare*presRatio + float64(0.40*presRatio))
		secondary = rejRate
	}

	riskImpact := float64(float64(useful)/1000.0)*float64(eco.BaseRiskPerK) +
		float64(float64(rej)/1000.0)*float64(float64(eco.UncoordRiskPerK)*0.65)

	return EcosystemMetricResult{
		EcoID:           ecoID,
		Code:            eco.Code,
		Name:            eco.Name,
		PrimaryName:     eco.PrimaryMetric,
		PrimaryVal:      primary,
		SecondaryName:   eco.SecondaryMetric,
		SecondaryVal:    secondary,
		ObjectsIn:       objIn,
		Salvaged:        salv,
		Migrated:        mig,
		Rejected:        rej,
		RuleLost:        lost,
		Stored:          stored,
		PreserveRatio:   presRatio,
		CapUtil:         capUtil,
		SynthRiskImpact: riskImpact,
		BenchmarkDelta:  presRatio - eco.AlignTarget,
	}
}

func RunEcosystemControlBenchmarks() [registry.NumEcosystems]EcosystemMetricResult {
	var out [registry.NumEcosystems]EcosystemMetricResult
	for e := 0; e < registry.NumEcosystems; e++ {
		eco := &registry.Ecosystems[e]
		dmg := int32(float64(eco.RejectThreshPPM) * 0.40)
		ds := int32(3000 + (e%5)*600)
		l := EvaluateObjectLot(100000, dmg, eco.RejectThreshPPM, eco.BaseYieldBP, eco.BaseDegradeBP, 120000, ds)
		cu := float64(l.SalvagedReplicated+l.Migrated) / 120000.0
		if cu > 1.0 {
			cu = 1.0
		}
		out[e] = ComputeEcosystemMetrics(e, l.ObjectsIn, l.SalvagedReplicated, l.Migrated, l.Rejected, l.RuleLost, l.Stored,
			float64(dmg), cu, 0.25+float64(e%4)*0.05)
	}
	return out
}

func Verify75EcosystemFixtures() bool {
	for e := 0; e < registry.NumEcosystems; e++ {
		eco := &registry.Ecosystems[e]
		ds := int32(3000 + (e%5)*500)
		// 1. Clean lot
		l1 := EvaluateObjectLot(20000, 0, eco.RejectThreshPPM, eco.BaseYieldBP, eco.BaseDegradeBP, 30000, ds)
		if !l1.IsBalanced() || (l1.SalvagedReplicated+l1.Migrated) <= 0 || l1.Stored != 0 {
			return false
		}
		// 2. Partial capacity => stored == 8000
		l2 := EvaluateObjectLot(20000, eco.RejectThreshPPM/4, eco.RejectThreshPPM, eco.BaseYieldBP, eco.BaseDegradeBP, 12000, ds)
		if !l2.IsBalanced() || l2.Stored != 8000 {
			return false
		}
		// 3. Over damage => rejected == 20000
		l3 := EvaluateObjectLot(20000, eco.RejectThreshPPM+300, eco.RejectThreshPPM, eco.BaseYieldBP, eco.BaseDegradeBP, 30000, ds)
		if !l3.IsBalanced() || l3.Rejected != 20000 {
			return false
		}
	}
	return true
}
