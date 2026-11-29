package main

import (
	"fmt"
	"strings"
)

type SelftestOutcome struct {
	RngRefU64       uint64
	MaxMassBalErrFp int64
	ZeroHarvBioFp   int64
	HeavyHarvBioFp  int64
	BudgetUnitsFp   int64
	JainBalancedFp  int64
	JainSkewedFp    int64
	AllOK           bool
}

func RunSelftest() (SelftestOutcome, error) {
	var out SelftestOutcome
	// 1. Cross-language RNG vector
	rng := NewXoshiro256pp(MasterSeed)
	u1 := rng.NextU64()
	u2 := rng.NextU64()
	out.RngRefU64 = u1
	if u1 == 0 || u2 == 0 || u1 == u2 {
		return out, fmt.Errorf("rng degenerate")
	}

	// 2. Registry & Wa-Tor baseline check: 16 roles, 128 entities, 4 ecosystems
	var usedRoles uint16
	var ecoCounts [NEcos]int
	for id, ent := range Entities {
		if ent.ID != id || ent.HomeEco < 0 || ent.HomeEco >= NEcos || ent.RoleID < 0 || ent.RoleID >= NRoles {
			return out, fmt.Errorf("invalid entity %d", id)
		}
		usedRoles |= uint16(1) << uint(ent.RoleID)
		ecoCounts[ent.HomeEco]++
	}
	if usedRoles != 0xFFFF {
		return out, fmt.Errorf("not all 16 roles used: %x", usedRoles)
	}
	for e := 0; e < NEcos; e++ {
		if ecoCounts[e] != EntitiesPerEco {
			return out, fmt.Errorf("eco %d count=%d != 32", e, ecoCounts[e])
		}
	}
	if Roles[RolePrey].Code != "PREY" || !Roles[RolePrey].IsWaTorBaseline || Roles[RolePredator].Code != "PREDATOR" || !Roles[RolePredator].IsWaTorBaseline {
		return out, fmt.Errorf("wator baseline mismatch")
	}
	if !AllowedInteraction(RolePredator, RolePrey) || AllowedInteraction(RoleProducer, RolePredator) {
		return out, fmt.Errorf("role interaction rule mismatch")
	}
	for r := 0; r < NRoles; r++ {
		role := Roles[r]
		if role.GrowthFp <= 0 || role.MortFp <= 0 || role.FeedEffFp <= 0 || role.Jobdesk == "" {
			return out, fmt.Errorf("invalid role parameters for %s", role.Code)
		}
	}

	// 3. Mass balance & harvest monotonicity & zero-disturbance control
	r0 := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 0, 0))
	r2 := RunEcosystemSim(DefaultSimParams(0, 0, 0, 2, 2, 0))
	out.MaxMassBalErrFp = Max64(r0.MassBalanceErrFp, r2.MassBalanceErrFp)
	out.ZeroHarvBioFp = r0.TotalBiomassFp
	out.HeavyHarvBioFp = r2.TotalBiomassFp
	if r0.MassBalanceErrFp != 0 || r2.MassBalanceErrFp != 0 || r0.NegativeStates > 0 || r2.NegativeStates > 0 {
		return out, fmt.Errorf("mass balance or negative state error")
	}
	if r2.TotalBiomassFp >= r0.TotalBiomassFp {
		return out, fmt.Errorf("heavy harvest should reduce biomass: %d >= %d", r2.TotalBiomassFp, r0.TotalBiomassFp)
	}

	// 4. Budget parity & Jain equity
	for m := 1; m <= 4; m++ {
		s := Strategies[m]
		sum := s.HabitatCostFp + s.KeystoneCostFp + s.CorridorCostFp
		if sum != 1200000 || s.CostUnitsFp != 1200000 {
			return out, fmt.Errorf("budget mismatch for %s", s.Code)
		}
	}
	out.BudgetUnitsFp = 1200000
	out.JainBalancedFp = JainEquityFp([]int64{10000, 10000, 10000, 10000})
	out.JainSkewedFp = JainEquityFp([]int64{10000, 4000, 4000, 4000})
	if out.JainBalancedFp <= out.JainSkewedFp {
		return out, fmt.Errorf("jain equity ordering failed")
	}

	// 5. Hand-calc fixtures for all 4 ecosystems
	_, fixErr, err := VerifyAllEcoFixtures()
	if err != nil || fixErr != 0 {
		return out, fmt.Errorf("eco fixtures failed: %v", err)
	}

	// 6. SVG XML & FmtFp4 check
	if FmtFp4(-12345) != "-1.2345" || FmtFp4(50) != "0.0050" {
		return out, fmt.Errorf("FmtFp4 mismatch")
	}
	svg := RenderBarSVG("Test", "Sub", []string{"A", "B"}, []int64{5000, 8000}, "u")
	if !ValidateSVGXML(svg) || !strings.Contains(svg, "<rect") {
		return out, fmt.Errorf("svg validation failed")
	}

	out.AllOK = true
	return out, nil
}
