package pairs

import (
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/resource"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
)

const (
	BitmapBits  = registry.NumEntities * registry.NumEntities
	BitmapWords = (BitmapBits + 63) / 64
)

// PairReason classifies every directed asset pair (i, j) in Hydria.
type PairReason uint8

const (
	ReasonActiveFlowLink PairReason = iota
	ReasonNotConnectedCluster
	ReasonWrongAssetTier
	ReasonCorrosionOutage
	ReasonCableCongestion
	ReasonMaintWindow
)

// ReasonName returns the canonical string label for a PairReason.
func ReasonName(r PairReason) string {
	switch r {
	case ReasonActiveFlowLink:
		return "active_flow_link"
	case ReasonNotConnectedCluster:
		return "not_connected_cluster"
	case ReasonWrongAssetTier:
		return "wrong_asset_tier"
	case ReasonCorrosionOutage:
		return "corrosion_outage"
	case ReasonCableCongestion:
		return "cable_congestion"
	case ReasonMaintWindow:
		return "maintenance_window"
	default:
		return "unknown"
	}
}

// PairAuditResult holds bitmap-verified all-pairs coverage and interaction summary.
type PairAuditResult struct {
	ExpectedPairs     int64
	ObservedPairs     int64
	MissingPairs      int64
	SelfPairs         int64
	ActiveFlowCount   int64
	NotConnCount      int64
	WrongTierCount    int64
	CorrOutageCount   int64
	CableCongCount    int64
	MaintWindowCount  int64
	ScoreSum          float64
}

// Workspace holds pre-allocated per-worker buffers for zero hot-loop allocations.
type Workspace struct {
	Bitmap       [BitmapWords]uint64
	EntCorr      [registry.NumEntities]float64
	EntAvail     [registry.NumEntities]float64
	EntInMaint   [registry.NumEntities]uint8
	EcoCorr      [registry.NumEcosystems]float64
	EcoAvail     [registry.NumEcosystems]float64
	EcoBufSoC    [registry.NumEcosystems]int64
	EcoPrevExp   [registry.NumEcosystems]int64
	EcoWaveClust [registry.NumEcosystems]bool
	EcoInMaint   [registry.NumEcosystems]uint8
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
	pol model.PolicyConfig,
	dis resource.Disruption,
	injectHoleIdx int,
) PairAuditResult {
	w.ResetBitmap()
	var res PairAuditResult
	res.ExpectedPairs = registry.DirectedPairs

	for i := 0; i < registry.NumEntities; i++ {
		entI := &reg.Entities[i]
		cI := w.EntCorr[i]
		aI := w.EntAvail[i]
		mI := w.EntInMaint[i]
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
			h := rng.PairHash(scID, uint16(i), uint16(j))
			noise := float64(h&0xFFFF) * (1.0 / 65536.0)

			var reason PairReason
			if entI.ClusterID != entJ.ClusterID && !pol.BackupCableRoute {
				reason = ReasonNotConnectedCluster
				res.NotConnCount++
			} else if entJ.AssetTier < entI.AssetTier || (entI.AssetTier == 0 && entJ.AssetTier == 2) {
				reason = ReasonWrongAssetTier
				res.WrongTierCount++
			} else if mI == 1 || w.EntInMaint[j] == 1 {
				reason = ReasonMaintWindow
				res.MaintWindowCount++
			} else if aI < 0.35 || w.EntAvail[j] < 0.35 {
				reason = ReasonCorrosionOutage
				res.CorrOutageCount++
			} else if dis.CableCapMult < 0.70 && ((i+j)%4 == 0) {
				reason = ReasonCableCongestion
				res.CableCongCount++
			} else {
				reason = ReasonActiveFlowLink
			}

			if reason == ReasonActiveFlowLink {
				res.ActiveFlowCount++
				fit := rng.MulNoFMA(entI.Efficiency*entJ.Efficiency, 1.0-0.004*(cI+w.EntCorr[j]))
				res.ScoreSum += rng.MulAddNoFMA(fit, 0.25, noise*0.04)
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
