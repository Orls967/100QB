package ephemeris

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/orbit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
)

// BulletinCheckpoint stores a synthetic ephemeris checkpoint for one entity.
type BulletinCheckpoint struct {
	EntityID    string
	EcosystemID int
	Step        int
	AltKm       int64
	MeanMotion  int64
	DragDriftFp int64
}

// GenerateSampleBulletins produces deterministic synthetic ephemeris
// checkpoints for the first 12 sentinel entities (one per ecosystem).
func GenerateSampleBulletins(reg *registry.Registry, step int) []BulletinCheckpoint {
	out := make([]BulletinCheckpoint, 0, config.NumEcosystems)
	for e := 0; e < config.NumEcosystems; e++ {
		idx := e * config.EntitiesPerEco
		es := reg.Entities[idx]
		el := orbit.OrbitElements{
			AltKm:     float64(es.AltKm),
			IncRad:    float64(es.IncDegFp) / float64(config.FpScale) * 0.017453292519943295,
			Ecc:       0.002,
			Phase0Rad: float64(e) * 0.4,
			OmegaRad:  0.045,
			DragCoeff: 1.0,
		}
		pos := orbit.PropagateSynthetic(el, step, 1.0)
		mm := int64(pos.X*pos.X+pos.Y*pos.Y+pos.Z*pos.Z) % 100000
		drag := int64(0)
		if es.AltKm < 700 {
			drag = int64(step) * (750 - es.AltKm) / 10
		}
		out = append(out, BulletinCheckpoint{
			EntityID:    es.EntityID,
			EcosystemID: es.EcosystemID,
			Step:        step,
			AltKm:       es.AltKm,
			MeanMotion:  mm,
			DragDriftFp: drag,
		})
	}
	return out
}

// FormatBulletinsCSV formats ephemeris checkpoints as CSV.
func FormatBulletinsCSV(items []BulletinCheckpoint) string {
	var sb strings.Builder
	sb.WriteString("entity_id,eco_id,step,alt_km,mean_motion_mrad_min,drag_drift_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%s,%d,%d,%d,%d,%d\n",
			it.EntityID, it.EcosystemID, it.Step, it.AltKm, it.MeanMotion, it.DragDriftFp))
	}
	return sb.String()
}
