package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/integrity"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/peerreview"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/replication"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
)

func TestRoleCatalog104AndModules(t *testing.T) {
	rc := catalog.BuildRoleCatalog104()
	if len(rc) != config.NumRoles {
		t.Fatalf("role catalog len %d != %d", len(rc), config.NumRoles)
	}
	seen := make(map[string]bool)
	for i, r := range rc {
		if r.ID != i || seen[r.Code] || r.Jobdesk == "" {
			t.Fatalf("invalid role entry %d: %+v", i, r)
		}
		seen[r.Code] = true
	}

	jobs := scenario.BuildFactorialJobs(true)
	res := scenario.RunFactorial(jobs, 4)

	pr := peerreview.SummarizeReviewLoads(res)
	if len(pr) != config.NumReviewerLoads || !strings.Contains(peerreview.FormatReviewLoadCSV(pr), "RL0_LIGHT") {
		t.Fatalf("peerreview summary failed")
	}
	if peerreview.ComputeReviewQueueDelay(0, 0) <= 0 {
		t.Fatalf("invalid review queue delay")
	}

	rb := replication.SummarizeReplicationBudgets(res)
	if len(rb) != config.NumReplBudgets || !strings.Contains(replication.FormatReplicationBudgetsCSV(rb), "RB0_MINIMAL") {
		t.Fatalf("replication summary failed")
	}

	ia := integrity.AuditConsortiumIntegrity(res)
	if len(ia) != config.NumDataPolicies || !strings.Contains(integrity.FormatIntegrityAuditCSV(ia), "DP2_FAIR_OPEN") {
		t.Fatalf("integrity audit failed")
	}
}
