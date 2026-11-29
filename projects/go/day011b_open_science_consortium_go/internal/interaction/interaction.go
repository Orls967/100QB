package interaction

import (
	"math/bits"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
)

type InteractionType int

const (
	TypeEvidenceSummary InteractionType = iota
	TypeReviewRequest
	TypeReplicationReport
	TypeMetadataAudit
	TypeCorrectionNotice
	TypeConsensusSync
)

func InteractionTypeName(t InteractionType) string {
	switch t {
	case TypeEvidenceSummary:
		return "EVIDENCE_SUMMARY"
	case TypeReviewRequest:
		return "REVIEW_REQUEST"
	case TypeReplicationReport:
		return "REPLICATION_REPORT"
	case TypeMetadataAudit:
		return "METADATA_AUDIT"
	case TypeCorrectionNotice:
		return "CORRECTION_NOTICE"
	case TypeConsensusSync:
		return "CONSENSUS_SYNC"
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

// PairBitmap stores 336*336 = 112,896 bits in 1,764 uint64s (~14.1 KB, zero heap allocs).
type PairBitmap struct {
	bits [1764]uint64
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

func (b *PairBitmap) Audit() PairAudit {
	var res PairAudit
	res.ExpectedPairs = config.DirectedPairs
	for i := 0; i < config.NumEntities; i++ {
		selfIdx := i*config.NumEntities + i
		if (b.bits[selfIdx>>6] & (uint64(1) << uint(selfIdx&63))) != 0 {
			res.SelfPairs++
		}
		for j := 0; j < config.NumEntities; j++ {
			if i == j {
				continue
			}
			idx := i*config.NumEntities + j
			if (b.bits[idx>>6] & (uint64(1) << uint(idx&63))) != 0 {
				res.ObservedPairs++
			}
		}
	}
	res.MissingPairs = res.ExpectedPairs - res.ObservedPairs
	return res
}

// FastAudit counts bits using hardware popcount in O(1764) instead of O(112896).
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
	PayloadFp  int64
	EffectFp   int64
}

type EntityState struct {
	KnowledgeFp   int64
	CredibilityFp int64
	ReviewLoadFp  int64
	TrustFp       int64
	ResourcesFp   int64
	EvidenceQfp   int64
	BeliefFp      int64
	TxCount       int
	RxCount       int
	StateDigest   uint64
}

func ApplyInteraction(
	eventID uint64,
	scenarioID string,
	step int,
	from int,
	to int,
	dataPolicy int,
	coordIncent int,
	noiseFp int64,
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

	src := &states[from]
	dst := &states[to]

	// Data policy openness multiplier: 0.70, 0.85, 1.00, 1.15
	openMult := int64(7000 + dataPolicy*1500)
	if srcSpec.EcosystemID == dstSpec.EcosystemID {
		openMult = 10500
	}
	incentBonus := int64(coordIncent * 450)

	rule := &FamilyRulesTable[srcRole.FamilyID][dstRole.FamilyID]
	itype := InteractionType((int(rule.PreferredType) + step) % 6)

	var payload int64
	var delta int64
	switch itype {
	case TypeEvidenceSummary:
		payload = rng.FpMul(src.EvidenceQfp, rng.FpMul(compat, openMult))
		gain := (payload - rng.FpMul(noiseFp, 1500)) / 64
		delta = gain
		dst.KnowledgeFp = rng.FpClamp(dst.KnowledgeFp+gain/2, 0, config.FpScale)
		dst.BeliefFp = rng.FpClamp(dst.BeliefFp+gain/4, 0, config.FpScale)
	case TypeReviewRequest:
		payload = rng.FpMul(srcRole.ReviewWFp, compat)
		delta = (payload / 64) + incentBonus/32
		dst.ReviewLoadFp = rng.FpClamp(dst.ReviewLoadFp+18, 0, 20000)
		dst.CredibilityFp = rng.FpClamp(dst.CredibilityFp+delta/8, 1000, config.FpScale)
	case TypeReplicationReport:
		payload = rng.FpMul(srcRole.ReplicateWFp, openMult)
		delta = (payload + incentBonus) / 48
		dst.TrustFp = rng.FpClamp(dst.TrustFp+delta/4, 1000, config.FpScale)
		dst.KnowledgeFp = rng.FpClamp(dst.KnowledgeFp+delta/3, 0, config.FpScale)
	case TypeMetadataAudit:
		payload = rng.FpMul(srcRole.CurateWFp, openMult)
		delta = payload / 56
		dst.EvidenceQfp = rng.FpClamp(dst.EvidenceQfp+delta/4, 1000, config.FpScale)
	case TypeCorrectionNotice:
		payload = rng.FpMul(src.CredibilityFp, compat)
		delta = (payload - noiseFp/4) / 64
		dst.BeliefFp = rng.FpClamp(dst.BeliefFp+delta/5, 0, config.FpScale)
	case TypeConsensusSync:
		payload = rng.FpMul(srcRole.CoordWFp, rng.FpClamp(openMult+incentBonus, 6000, 14000))
		delta = payload / 48
		dst.TrustFp = rng.FpClamp(dst.TrustFp+delta/6, 1000, config.FpScale)
		dst.ResourcesFp = rng.FpClamp(dst.ResourcesFp+2, 1000, 15000)
	}

	src.TxCount++
	dst.RxCount++
	mix := (eventID * 0x9e3779b97f4a7c15) ^
		(uint64(from) << 18) ^
		(uint64(to) << 8) ^
		uint64(itype) ^
		uint64(delta&0xFFFF)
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
			PayloadFp:  payload,
			EffectFp:   delta,
		})
	}
}
