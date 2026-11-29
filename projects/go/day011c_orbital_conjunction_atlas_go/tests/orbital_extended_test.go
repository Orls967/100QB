package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/debris"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/fuel"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/launch"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/protocol"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rolematrix"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/service"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/servicing"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/stages"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/traffic"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/uncertainty"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/weather"
)

func TestFamilyRulesAndCdmProtocol(t *testing.T) {
	if len(interaction.FamilyRulesTable) != config.NumRoleFamilies || len(interaction.FamilyRulesTable[0]) != config.NumRoleFamilies {
		t.Fatalf("expected 17x17 family rules, got %dx%d", len(interaction.FamilyRulesTable), len(interaction.FamilyRulesTable[0]))
	}
	ev := interaction.InteractionEvent{
		EventID:    101,
		ScenarioID: "SC_TEST",
		Step:       12,
		FromEntity: 1,
		ToEntity:   42,
		Type:       interaction.TypeCdmScreening,
		RiskFp:     6400,
		EffectFp:   3200,
	}
	pkt := protocol.EncodeCdm(ev)
	if !protocol.VerifyCdm(pkt) {
		t.Fatalf("CDM packet failed checksum verification")
	}
	pkt.RiskFp++
	if protocol.VerifyCdm(pkt) {
		t.Fatalf("tampered CDM packet unexpectedly passed verification")
	}
}

func TestRoleMatrixAndEcosystemProfiles(t *testing.T) {
	if err := rolematrix.ValidateMatrix(); err != nil {
		t.Fatalf("rolematrix invalid: %v", err)
	}
	for f := 0; f < config.NumRoleFamilies; f++ {
		for e := 0; e < config.NumEcosystems; e++ {
			w := rolematrix.AuthorityWeightFp(f, e)
			if w < 5000 || w > config.FpScale {
				t.Fatalf("unexpected weight at (%d,%d): %d", f, e, w)
			}
		}
	}
	if !strings.Contains(rolematrix.FormatMatrixCSV(), "E0_VLEO_DRAG") {
		t.Fatalf("rolematrix CSV missing E0_VLEO_DRAG")
	}
	for e := 0; e < config.NumEcosystems; e++ {
		p := ecosystems.GetProfile(e)
		if p.ID != e {
			t.Fatalf("profile mismatch at %d: got %d", e, p.ID)
		}
		sLow := ecosystems.ComputeRegimeStressFp(e, 0, 0)
		sHigh := ecosystems.ComputeRegimeStressFp(e, 4, 3)
		if sHigh <= sLow {
			t.Fatalf("eco %d stress did not increase under storm/degraded uncert: %d <= %d", e, sHigh, sLow)
		}
		if ecosystems.GetTransferCouplingFp(e, e) < 9000 {
			t.Fatalf("diagonal transfer coupling too low for eco %d", e)
		}
	}
	if len(stages.CanonicalStages64) != 64 {
		t.Fatalf("expected 64 canonical stages, got %d", len(stages.CanonicalStages64))
	}
	if !strings.Contains(stages.FormatStageManifestCSV(), "S64") {
		t.Fatalf("stage manifest CSV missing S64")
	}
}

func TestDomainSummariesFromSampleScenarios(t *testing.T) {
	reg := registry.BuildCanonicalRegistry()
	var scratch sim.SimScratch
	results := make([]sim.ScenarioResult, 0, 32)
	for i := 0; i < 32; i++ {
		params := sim.ScenarioParams{
			ScNum:       i,
			ScenarioID:  "TEST_SC",
			EncProfile:  i % config.NumEncProfiles,
			WeatherReg:  i % config.NumWeatherReg,
			UncertLevel: i % config.NumUncertLevels,
			FuelBudget:  i % config.NumFuelBudgets,
			CoordPolicy: i % config.NumCoordPolicies,
			TrafficMix:  i % config.NumTrafficMixes,
			Seed:        uint64(1000 + i),
		}
		results = append(results, sim.SimulateScenario(params, &reg, &scratch, nil))
	}

	if len(traffic.SummarizeTrafficMixes(results)) != config.NumTrafficMixes {
		t.Fatalf("unexpected traffic summary length")
	}
	if len(fuel.SummarizeFuelBudgets(results)) != config.NumFuelBudgets {
		t.Fatalf("unexpected fuel summary length")
	}
	if len(weather.SummarizeWeatherImpacts(results)) != config.NumWeatherReg {
		t.Fatalf("unexpected weather summary length")
	}
	if len(service.SummarizeServiceContinuity(results)) != config.NumCoordPolicies {
		t.Fatalf("unexpected service summary length")
	}
	if len(uncertainty.SummarizeUncertainty(results)) != config.NumUncertLevels {
		t.Fatalf("unexpected uncertainty summary length")
	}
	if len(debris.SummarizeDisposal(results)) != config.NumCoordPolicies {
		t.Fatalf("unexpected debris summary length")
	}
	if len(launch.SummarizeLaunchCola(results)) != config.NumWeatherReg {
		t.Fatalf("unexpected launch summary length")
	}
	if len(servicing.SummarizeServicing(results)) != config.NumFuelBudgets {
		t.Fatalf("unexpected servicing summary length")
	}
	suite := ecosystems.ComputeEcoProfileSuite(results)
	if len(suite) != config.NumEcosystems*config.NumEncProfiles {
		t.Fatalf("expected 96 eco-profile cells, got %d", len(suite))
	}
}
