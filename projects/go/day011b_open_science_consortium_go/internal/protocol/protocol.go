package protocol

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
)

type EvidencePacket struct {
	EventID    uint64
	ScenarioID string
	Step       int
	FromEntity int
	ToEntity   int
	MsgType    int
	PayloadFp  int64
	EffectFp   int64
	Checksum   uint64
}

func computeChecksum(p *EvidencePacket) uint64 {
	raw := fmt.Sprintf("%d|%s|%d|%d|%d|%d|%d|%d",
		p.EventID, p.ScenarioID, p.Step, p.FromEntity, p.ToEntity, p.MsgType, p.PayloadFp, p.EffectFp)
	return rng.Fnv1aStr(raw, rng.FnvOffset)
}

func EncodeEvent(ev interaction.InteractionEvent) EvidencePacket {
	pkt := EvidencePacket{
		EventID:    ev.EventID,
		ScenarioID: ev.ScenarioID,
		Step:       ev.Step,
		FromEntity: ev.FromEntity,
		ToEntity:   ev.ToEntity,
		MsgType:    int(ev.Type),
		PayloadFp:  ev.PayloadFp,
		EffectFp:   ev.EffectFp,
	}
	pkt.Checksum = computeChecksum(&pkt)
	return pkt
}

func VerifyPacket(p EvidencePacket) bool {
	return p.FromEntity != p.ToEntity && p.Checksum == computeChecksum(&p)
}
