package interaction

import (
	"math/bits"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

type InteractionType int

const (
	TypeCdmScreening InteractionType = iota
	TypeCovarianceSync
	TypeRightOfWayBid
	TypeManeuverNotice
	TypeFuelCheckAck
	TypePostCamAudit
)

func InteractionTypeName(t InteractionType) string {
	switch t {
	case TypeCdmScreening:
		return "CDM_SCREENING"
	case TypeCovarianceSync:
		return "COVARIANCE_SYNC"
	case TypeRightOfWayBid:
		return "RIGHT_OF_WAY_BID"
	case TypeManeuverNotice:
		return "MANEUVER_NOTICE"
	case TypeFuelCheckAck:
		return "FUEL_CHECK_ACK"
	case TypePostCamAudit:
		return "POST_CAM_AUDIT"
	default:
		return "UNKNOWN"
	}
}

type PairAudit struct {
	ExpectedPairs int
	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
}

// PairBitmap stores 432*432 = 186,624 bits in 2,916 uint64s (~23.3 KB, zero heap allocs).
type PairBitmap struct {
	bits [2916]uint64
}

func (b *PairBitmap) Reset() {
	for i := range b.bits {
		b.bits[i] = 0
	}
}

func (b *PairBitmap) Mark(from, to int) {
	idx := from*config.NumEntities + to
	b.bits[idx>>6] |= uint64(1) << uint(idx&63)
}

func (b *PairBitmap) FastAudit() PairAudit {
	var res PairAudit
	res.ExpectedPairs = config.DirectedPairs
	totalSet := 0
	for w := range b.bits {
		totalSet += bits.OnesCount64(b.bits[w])
	}
	for i := 0; i < config.NumEntities; i++ {
		selfIdx := i*config.NumEntities + i
		if (b.bits[selfIdx>>6] & (uint64(1) << uint(selfIdx&63))) != 0 {
			res.SelfPairs++
		}
	}
	res.ObservedPairs = totalSet - res.SelfPairs
	res.MissingPairs = res.ExpectedPairs - res.ObservedPairs
	return res
}

type InteractionEvent struct {
	EventID    uint64
	ScenarioID string
	Step       int
	FromEntity int
	ToEntity   int
	Type       InteractionType
	RiskFp     int64
	EffectFp   int64
}

type EntityState struct {
	AltDriftFp     int64
	UncertFp       int64
	FuelRemFp      int64
	RiskAccumFp    int64
	ServiceAvailFp int64
	CoordScoreFp   int64
	ManeuversDone  int
	ManeuversDen   int
	TxCount        int
	RxCount        int
	StateDigest    uint64
}

func ApplyScreening(
	eventID uint64,
	scenarioID string,
	step int,
	from int,
	to int,
	coordPolicy int,
	uncertMultFp int64,
	zeroCtrl bool,
	reg *registry.Registry,
	states *[config.NumEntities]EntityState,
	bitmap *PairBitmap,
	digest *uint64,
	traceOut *[]InteractionEvent,
) {
	bitmap.Mark(from, to)

	srcSpec := &reg.Entities[from]
	dstSpec := &reg.Entities[to]
	srcRole := &reg.Roles[srcSpec.RoleID]
	dstRole := &reg.Roles[dstSpec.RoleID]
	compat := reg.CompatMatrix[srcSpec.RoleID][dstSpec.RoleID]
	rule := &FamilyRulesTable[srcRole.FamilyID][dstRole.FamilyID]

	src := &states[from]
	dst := &states[to]

	itype := InteractionType((int(rule.PreferredType) + step) % 6)
	var riskFp, effectFp int64

	if zeroCtrl {
		effectFp = (compat - 8000) / 64
		dst.CoordScoreFp = rng.FpClamp(dst.CoordScoreFp+effectFp, 5000, config.FpScale)
	} else {
		altDiff := srcSpec.AltKm - dstSpec.AltKm
		if altDiff < 0 {
			altDiff = -altDiff
		}
		proxFp := int64(2500)
		if altDiff < 50 {
			proxFp = 9000 - altDiff*120
		} else if altDiff < 500 {
			proxFp = 3000 - altDiff*4
		}
		riskFp = rng.FpClamp(rng.FpMul(proxFp, uncertMultFp)/10, 0, config.FpScale)
		coordGain := rng.FpMul(compat, int64(7000+coordPolicy*1200)) / 128
		effectFp = coordGain - riskFp/32
		dst.CoordScoreFp = rng.FpClamp(dst.CoordScoreFp+coordGain/16, 2000, config.FpScale)
		if riskFp > 400 {
			dst.RiskAccumFp += riskFp / 64
		}
	}

	src.TxCount++
	dst.RxCount++
	mix := (eventID * 0x9e3779b97f4a7c15) ^
		(uint64(from) << 18) ^
		(uint64(to) << 8) ^
		uint64(itype) ^
		uint64(effectFp&0xFFFF)
	dst.StateDigest ^= mix
	dst.StateDigest *= rng.FnvPrime
	*digest ^= dst.StateDigest
	*digest *= rng.FnvPrime

	if traceOut != nil {
		*traceOut = append(*traceOut, InteractionEvent{
			EventID:    eventID,
			ScenarioID: scenarioID,
			Step:       step,
			FromEntity: from,
			ToEntity:   to,
			Type:       itype,
			RiskFp:     riskFp,
			EffectFp:   effectFp,
		})
	}
}
