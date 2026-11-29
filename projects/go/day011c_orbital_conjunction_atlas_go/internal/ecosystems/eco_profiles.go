package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

// EcosystemProfile captures the synthetic physical and operational parameters
// of each of the 12 orbital ecosystems.
type EcosystemProfile struct {
	ID                   int
	Code                 string
	RegimeClass          string
	DragSensitivityFp    int64
	CrossingDensityFp    int64
	SlotRigidityFp       int64
	DisposalStrictnessFp int64
	ServicingAffinityFp  int64
	WeatherCouplingFp    int64
	TargetPostCamDropFp  int64
	MaxFuelBudgetRatioFp int64
}

var Profiles12 = [config.NumEcosystems]EcosystemProfile{
	{0, "E0_VLEO_DRAG", "VLEO", 9800, 6200, 1800, 3500, 2400, 9600, 4500, 7200},
	{1, "E1_LEO_EQUATORIAL", "LEO", 4100, 7800, 3200, 5200, 4100, 6400, 5200, 6000},
	{2, "E2_LEO_POLAR", "LEO", 3600, 9600, 2900, 6100, 3800, 7800, 5800, 6800},
	{3, "E3_LEO_SSO", "LEO", 3900, 9900, 5400, 6800, 4500, 7200, 6000, 7000},
	{4, "E4_LEO_MID_INC", "LEO", 2800, 8800, 3600, 5800, 4200, 5900, 5500, 6400},
	{5, "E5_LEO_TRANSFER", "TRANSFER", 6500, 9100, 1200, 4900, 3200, 8200, 6200, 7800},
	{6, "E6_MEO_LOWER", "MEO", 900, 5400, 4800, 6400, 2800, 4400, 4800, 5200},
	{7, "E7_MEO_NAV", "MEO", 400, 4800, 8900, 7200, 3100, 3800, 6500, 4900},
	{8, "E8_GEO_OPS", "GEO", 100, 6200, 9800, 7600, 5600, 3200, 7000, 4500},
	{9, "E9_GEO_GRAVEYARD", "DISPOSAL", 100, 5100, 4200, 9800, 6800, 2900, 5400, 4200},
	{10, "E10_HEO_ECCENTRIC", "HEO", 3100, 7600, 2100, 5900, 1900, 6900, 5100, 6900},
	{11, "E11_SERVICING_CORR", "SERVICING", 4200, 8400, 6100, 7400, 9800, 6700, 6800, 7500},
}

// GetProfile returns the EcosystemProfile for a given ecosystem index.
func GetProfile(ecoID int) EcosystemProfile {
	if ecoID < 0 || ecoID >= config.NumEcosystems {
		return Profiles12[0]
	}
	return Profiles12[ecoID]
}

// ComputeRegimeStressFp returns a deterministic synthetic stress score for an
// ecosystem under the given weather regime and uncertainty level.
func ComputeRegimeStressFp(ecoID, weatherReg, uncertLevel int) int64 {
	p := GetProfile(ecoID)
	wFactor := int64(7500 + weatherReg*1800)
	uFactor := int64(8000 + uncertLevel*1600)
	weatherTerm := (p.WeatherCouplingFp * wFactor) / config.FpScale
	crossTerm := (p.CrossingDensityFp * uFactor) / config.FpScale
	return (weatherTerm + crossTerm) / 2
}

// FormatProfilesCSV formats all 12 ecosystem profiles as CSV.
func FormatProfilesCSV() string {
	var sb strings.Builder
	sb.WriteString("eco_id,code,regime_class,drag_sens_fp,crossing_density_fp,slot_rigidity_fp,disposal_strict_fp,servicing_affinity_fp,weather_coupling_fp,target_post_cam_drop_fp,max_fuel_ratio_fp\n")
	for _, p := range Profiles12 {
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",
			p.ID, p.Code, p.RegimeClass,
			p.DragSensitivityFp, p.CrossingDensityFp, p.SlotRigidityFp,
			p.DisposalStrictnessFp, p.ServicingAffinityFp, p.WeatherCouplingFp,
			p.TargetPostCamDropFp, p.MaxFuelBudgetRatioFp))
	}
	return sb.String()
}
