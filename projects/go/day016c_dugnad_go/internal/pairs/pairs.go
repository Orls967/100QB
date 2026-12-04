package pairs

import (
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
)

const (
	BitmapBits  = registry.NumEntities * registry.NumEntities
	BitmapWords = (BitmapBits + 63) / 64
)

// PairReason classifies every directed pair (i, j) evaluated in a scenario.
type PairReason uint8

const (
	ReasonAssignedCandidate PairReason = iota
	ReasonWrongRole
	ReasonNotConnected
	ReasonOffShift
	ReasonFatigueUnavail
	ReasonCapacityConflict
)

// ReasonName returns the canonical string label for a PairReason.
func ReasonName(r PairReason) string {
	switch r {
	case ReasonAssignedCandidate:
		return "assigned_candidate"
	case ReasonWrongRole:
		return "wrong_role"
	case ReasonNotConnected:
		return "not_connected"
	case ReasonOffShift:
		return "off_shift"
	case ReasonFatigueUnavail:
		return "fatigue_unavailable"
	case ReasonCapacityConflict:
		return "capacity_conflict"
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
	AssignedCount     int64
	WrongRoleCount    int64
	NotConnectedCount int64
	OffShiftCount     int64
	FatigueUnavailCnt int64
	CapacityConfCount int64
	ScoreSum          float64
}

// Workspace holds pre-allocated per-worker buffers to guarantee 0 hot-loop allocations.
type Workspace struct {
	Bitmap      [BitmapWords]uint64
	EntFatigue  [registry.NumEntities]float64
	EntOnShift  [registry.NumEntities]uint8
	EntEffCap   [registry.NumEntities]int16
	EcoMarkov   [registry.NumEcosystems]uint8
	EcoQueued   [registry.NumEcosystems]int32
	EcoLocalCap [registry.NumEcosystems]int32
	EcoCoordCap [registry.NumEcosystems]int32
	EcoInterCap [registry.NumEcosystems]int32
}

// ResetBitmap clears the 1020x1020 bitset without allocating.
func (w *Workspace) ResetBitmap() {
	for k := range w.Bitmap {
		w.Bitmap[k] = 0
	}
}

// EvaluateAllPairs evaluates all 1,039,380 directed pairs (i, j), i != j, using pre-allocated bitmap.
// injectHoleIdx >= 0 skips setting that flat pair index (for selftest negative hole control).
func EvaluateAllPairs(
	w *Workspace,
	reg *registry.Registry,
	scID uint32,
	pol dispatch.PolicyConfig,
	dis dispatch.Disruption,
	injectHoleIdx int,
) PairAuditResult {
	w.ResetBitmap()
	var res PairAuditResult
	res.ExpectedPairs = registry.DirectedPairs

	// Precompute compact per-entity scalars for fast inner loop
	for i := 0; i < registry.NumEntities; i++ {
		entI := &reg.Entities[i]
		fI := w.EntFatigue[i]
		onI := w.EntOnShift[i]
		capI := w.EntEffCap[i]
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
			// Deterministic pair hash noise
			h := rng.PairHash(scID, uint16(i), uint16(j))
			noise := float64(h&0xFFFF) * (1.0 / 65536.0)

			var reason PairReason
			if (entI.SkillMask & entJ.SkillMask) == 0 {
				if pol.CrossSkillBonus <= 0 || ((entI.EcoID + entJ.EcoID) % 3 != 0) {
					reason = ReasonWrongRole
					res.WrongRoleCount++
				} else {
					reason = ReasonAssignedCandidate
				}
			} else if entI.ClusterID != entJ.ClusterID && entI.Tier == 0 && entJ.Tier == 0 && pol.InterClusterCapBoost <= 0.05 {
				reason = ReasonNotConnected
				res.NotConnectedCount++
			} else if onI == 0 || w.EntOnShift[j] == 0 {
				reason = ReasonOffShift
				res.OffShiftCount++
			} else if fI >= pol.FatigueCap || w.EntFatigue[j] >= pol.FatigueCap {
				reason = ReasonFatigueUnavail
				res.FatigueUnavailCnt++
			} else if capI <= 0 || w.EntEffCap[j] <= 0 || (dis.EquipMult < 0.75 && ((i+j)%5 == 0)) {
				reason = ReasonCapacityConflict
				res.CapacityConfCount++
			} else {
				reason = ReasonAssignedCandidate
			}

			if reason == ReasonAssignedCandidate {
				res.AssignedCount++
				fJ := w.EntFatigue[j]
				pairFit := rng.MulNoFMA(1.0-0.5*(fI+fJ), entI.BaseSpeed+entJ.BaseSpeed)
				res.ScoreSum += rng.MulAddNoFMA(pairFit, 0.25, noise*0.05)
			}
		}
	}

	// Verify bitmap coverage independently for missing_pairs and self_pairs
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
