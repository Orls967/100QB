package pairs

import (
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
)

const (
	BitmapBits  = registry.NumEntities * registry.NumEntities
	BitmapWords = (BitmapBits + 63) / 64
)

// PairReason classifies every directed pair (i, j) in Antikythera.
type PairReason uint8

const (
	ReasonNoProcessRoute PairReason = iota
	ReasonPowerPath
	ReasonHeatPath
	ReasonMigrationLink
	ReasonScheduleDep
	ReasonTariffWindow
)

// ReasonName returns the canonical label for PairReason.
func ReasonName(r PairReason) string {
	switch r {
	case ReasonPowerPath:
		return "power_path"
	case ReasonHeatPath:
		return "heat_path"
	case ReasonMigrationLink:
		return "migration_link"
	case ReasonScheduleDep:
		return "schedule_dependency"
	case ReasonTariffWindow:
		return "tariff_window"
	default:
		return "no_process_route"
	}
}

// PairAuditResult holds bitmap-verified all-pairs coverage and interaction summary.
type PairAuditResult struct {
	ExpectedPairs  int64
	ObservedPairs  int64
	MissingPairs   int64
	SelfPairs      int64
	PowerCount     int64
	HeatCount      int64
	MigrationCount int64
	ScheduleCount  int64
	TariffCount    int64
	NoRouteCount   int64
	ScoreSum       float64
}

// Workspace holds pre-allocated per-worker buffers for zero hot-loop allocations.
type Workspace struct {
	Bitmap       [BitmapWords]uint64
	ClusterTemp  [registry.NumClusters]float64
	ClusterLoad  [registry.NumClusters]float64
	EcoBenchmark [registry.NumEcosystems]float64
}

// ResetBitmap clears the 1020x1020 bitset without allocating.
func (w *Workspace) ResetBitmap() {
	for k := range w.Bitmap {
		w.Bitmap[k] = 0
	}
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i, j), i != j, using pre-allocated bitmap.
func EvaluateAllPairs(
	w *Workspace,
	reg *registry.Registry,
	scID uint32,
	pol tariff.PolicyConfig,
	disruption uint8,
	injectHoleIdx int,
) PairAuditResult {
	w.ResetBitmap()
	var res PairAuditResult
	res.ExpectedPairs = registry.DirectedPairs

	polMult := 1.0 + 0.015*float64(pol.PolicyID)
	if pol.IsPlacebo {
		polMult = 1.0
	}
	disMult := 1.0 - 0.01*float64(disruption)

	for i := 0; i < registry.NumEntities; i++ {
		entI := &reg.Entities[i]
		ecoI := entI.EcosystemID
		tempI := w.ClusterTemp[entI.ClusterID]
		baseIdx := i * registry.NumEntities

		for j := 0; j < registry.NumEntities; j++ {
			if i == j {
				continue
			}
			flatIdx := baseIdx + j
			if flatIdx == injectHoleIdx {
				continue
			}
			w.Bitmap[flatIdx>>6] |= 1 << uint(flatIdx&63)
			res.ObservedPairs++

			entJ := &reg.Entities[j]
			ecoJ := entJ.EcosystemID
			route := PairReason(reg.EcoRoute[ecoI][ecoJ])
			h := rng.PairHash(scID, uint16(i), uint16(j))
			noise := float64(h&0xFFFF) * (1.0 / 65536.0)

			switch route {
			case ReasonPowerPath:
				res.PowerCount++
			case ReasonHeatPath:
				res.HeatCount++
			case ReasonMigrationLink:
				res.MigrationCount++
			case ReasonScheduleDep:
				res.ScheduleCount++
			case ReasonTariffWindow:
				res.TariffCount++
			default:
				res.NoRouteCount++
			}

			if route != ReasonNoProcessRoute {
				fit := rng.MulNoFMA(entI.Efficiency*entJ.Efficiency, (entI.ComputeCap+entJ.CoolingCap)*0.01)
				thermFactor := 1.0 - 0.002*(tempI-30.0)
				res.ScoreSum += rng.AddMulNoFMA(fit*thermFactor, polMult*disMult, noise*0.02)
			} else {
				res.ScoreSum += (entI.Efficiency - entJ.Efficiency) * 0.001 + noise*0.0005
			}
		}
	}

	for i := 0; i < registry.NumEntities; i++ {
		baseIdx := i * registry.NumEntities
		for j := 0; j < registry.NumEntities; j++ {
			flatIdx := baseIdx + j
			bitSet := (w.Bitmap[flatIdx>>6] & (1 << uint(flatIdx&63))) != 0
			if i == j {
				if bitSet {
					res.SelfPairs++
				}
			} else if !bitSet {
				res.MissingPairs++
			}
		}
	}

	return res
}
