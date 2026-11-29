package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/consensus"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/funding"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rolematrix"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
)

func TestFundingConsensusAndRoleMatrix(t *testing.T) {
	reg := &registry.CanonicalRegistry
	jobs := scenario.BuildFactorialJobs(true)
	res := scenario.RunFactorial(jobs, 4)

	fs := funding.SummarizeFundingDistributions(res, reg)
	if len(fs) != config.NumFundingDists || !strings.Contains(funding.FormatFundingDistCSV(fs), "FD0_CONCENTRATED") {
		t.Fatalf("funding summary failed")
	}
	if funding.ComputeJainIndex([]float64{1, 1, 1}) != 1.0 {
		t.Fatalf("jain index failed")
	}

	cs := consensus.SummarizeCoordConsensus(res)
	if len(cs) != config.NumCoordIncent || !strings.Contains(consensus.FormatCoordConsensusCSV(cs), "CI0_NONE") {
		t.Fatalf("consensus summary failed")
	}

	mat := ecosystems.ComputeEcoTransferMatrix(res)
	if !strings.Contains(ecosystems.FormatEcoTransferMatrixCSV(mat), "E0_CLIMATE_SYSTEMS") {
		t.Fatalf("eco transfer matrix failed")
	}

	bd := ecosystems.ComputeEcoChallengeBreakdown(res)
	if len(bd) != config.NumEcosystems*config.NumChallenges {
		t.Fatalf("breakdown len %d", len(bd))
	}
	if !strings.Contains(ecosystems.FormatEcoChallengeBreakdownCSV(bd), "CH0_ZERO_NOISE_CTRL") {
		t.Fatalf("breakdown csv failed")
	}

	rm := rolematrix.BuildFamilyEcoMatrix(reg)
	if rm.ActiveCells == 0 || !strings.Contains(rolematrix.FormatFamilyEcoMatrixCSV(rm), "family_id") {
		t.Fatalf("role matrix failed")
	}

	if interaction.FamilyRulesTable[12][0].WeightBoostFp != 12000 {
		t.Fatalf("family rules table failed")
	}
}
