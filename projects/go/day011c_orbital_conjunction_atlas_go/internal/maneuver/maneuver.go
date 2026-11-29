package maneuver

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

type ManeuverDecision struct {
	Executed         bool
	Denied           bool
	FuelUsedFp       int64
	ServicePenaltyFp int64
	PostCamRiskFp    int64
}

func EvaluateManeuver(fuelRemFp, dvCostFp, priorityFp int64, coordPolicy int, zeroCtrl bool) ManeuverDecision {
	if zeroCtrl {
		return ManeuverDecision{Executed: false, Denied: false, FuelUsedFp: 0, ServicePenaltyFp: 0, PostCamRiskFp: 0}
	}
	if fuelRemFp < dvCostFp {
		return ManeuverDecision{Executed: false, Denied: true, FuelUsedFp: 0, ServicePenaltyFp: 350, PostCamRiskFp: 1200}
	}
	effCost := dvCostFp
	if coordPolicy >= 2 {
		effCost = rng.FpMul(dvCostFp, int64(9200-coordPolicy*600))
	}
	svcPen := rng.FpClamp(rng.FpMul(priorityFp, 1800)/10, 50, 2500)
	if coordPolicy == 3 {
		svcPen = svcPen * 7 / 10
	}
	postRisk := rng.FpClamp(420-int64(coordPolicy*85), 80, 1000)
	return ManeuverDecision{
		Executed:         true,
		Denied:           false,
		FuelUsedFp:       effCost,
		ServicePenaltyFp: svcPen,
		PostCamRiskFp:    postRisk,
	}
}

func FormatPolicyTableCSV() string {
	var sb strings.Builder
	sb.WriteString("policy_id,code,coord_efficiency,service_protection\n")
	for p := 0; p < config.NumCoordPolicies; p++ {
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%s\n", p, config.CoordPolicyNames[p],
			rng.FmtFp4(int64(7000+p*1000)), rng.FmtFp4(int64(6500+p*1100))))
	}
	return sb.String()
}
