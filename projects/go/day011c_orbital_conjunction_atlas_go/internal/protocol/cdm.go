package protocol

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

type CdmPacket struct {
	EventID    uint64
	ScenarioID string
	Step       int
	FromEntity int
	ToEntity   int
	MsgType    int
	RiskFp     int64
	EffectFp   int64
	Checksum   uint64
}

func computeChecksum(p *CdmPacket) uint64 {
	raw := fmt.Sprintf("%d|%s|%d|%d|%d|%d|%d|%d",
		p.EventID, p.ScenarioID, p.Step, p.FromEntity, p.ToEntity, p.MsgType, p.RiskFp, p.EffectFp)
	return rng.Fnv1aStr(raw, rng.FnvOffset)
}

func EncodeCdm(ev interaction.InteractionEvent) CdmPacket {
	pkt := CdmPacket{
		EventID:    ev.EventID,
		ScenarioID: ev.ScenarioID,
		Step:       ev.Step,
		FromEntity: ev.FromEntity,
		ToEntity:   ev.ToEntity,
		MsgType:    int(ev.Type),
		RiskFp:     ev.RiskFp,
		EffectFp:   ev.EffectFp,
	}
	pkt.Checksum = computeChecksum(&pkt)
	return pkt
}

func VerifyCdm(p CdmPacket) bool {
	return p.FromEntity != p.ToEntity && p.Checksum == computeChecksum(&p)
}
