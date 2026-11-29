package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/audit"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/crn"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/evidence"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/protocol"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stats"
)

func TestCatalogAndEcosystems(t *testing.T) {
	cat := catalog.BuildEntityCatalog336()
	if len(cat) != config.NumEntities {
		t.Fatalf("catalog len %d != %d", len(cat), config.NumEntities)
	}
	jobs := scenario.BuildFactorialJobs(true)
	res := scenario.RunFactorial(jobs, 4)
	diag := ecosystems.ComputeAllEcosystemDiagnostics(res)
	if len(diag) != config.NumEcosystems {
		t.Fatalf("diag len %d != %d", len(diag), config.NumEcosystems)
	}
	csv := ecosystems.FormatEcosystemDiagnosticsCSV(diag)
	if !strings.Contains(csv, "E0_CLIMATE_SYSTEMS") || !strings.Contains(csv, "E8_DISASTER_RESILIENCE") {
		t.Fatalf("missing ecosystems in csv")
	}
}

func TestEvidenceProtocolAndCrn(t *testing.T) {
	fix := evidence.VerifyHandComputedFixtures()
	for _, f := range fix {
		if !f.WithinBounds {
			t.Fatalf("fixture %s out of bounds", f.ScenarioID)
		}
	}
	ev := interaction.InteractionEvent{
		EventID: 1, ScenarioID: "test", Step: 0, FromEntity: 0, ToEntity: 1,
		Type: interaction.TypeEvidenceSummary, PayloadFp: 5000, EffectFp: 120,
	}
	pkt := protocol.EncodeEvent(ev)
	if !protocol.VerifyPacket(pkt) {
		t.Fatalf("packet verification failed")
	}
	pkt.EffectFp++
	if protocol.VerifyPacket(pkt) {
		t.Fatalf("tampered packet passed verification")
	}

	sent := scenario.BuildSentinels32()
	recs := scenario.RunCrnEnsemble(sent, 4, 4)
	contrasts := crn.AnalyzeCrnContrasts(sent, recs, 4)
	if len(contrasts) != config.NumDataPolicies-1 {
		t.Fatalf("unexpected contrasts len %d", len(contrasts))
	}
	st := stats.ComputeSummary([]float64{1, 2, 3, 4, 5})
	if st.Median != 3.0 || st.Mad != 1.0 {
		t.Fatalf("unexpected stats: %+v", st)
	}
	aud := audit.AuditOutputDirectory("nonexistent_dir_xyz", []benchmark.EcoBenchmarkReport{})
	if aud.Passed {
		t.Fatalf("expected missing dir audit to fail")
	}
}
