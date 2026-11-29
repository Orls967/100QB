package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/crn"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/svg"
)

func TestCrnContrastsAndSvgCharts(t *testing.T) {
	recs := make([]scenario.CrnRecord, 0, 16)
	for rep := 0; rep < 4; rep++ {
		for cp := 0; cp < config.NumCoordPolicies; cp++ {
			recs = append(recs, scenario.CrnRecord{
				SentinelIdx: 0,
				CoordPolicy: cp,
				Rep:         rep,
				RiskFp:      8000,
				FuelFp:      int64(1200 + cp*150),
				PostCamFp:   int64(4500 - cp*800),
				NavAvailFp:  int64(8200 + cp*300),
			})
		}
	}
	sentinels := scenario.BuildSentinels32()[:1]
	contrasts := crn.AnalyzeCrnContrasts(sentinels, recs, 4)
	if len(contrasts) != config.NumCoordPolicies-1 {
		t.Fatalf("expected %d CRN contrasts, got %d", config.NumCoordPolicies-1, len(contrasts))
	}
	csv := crn.FormatPolicyContrastsCSV(contrasts)
	if !strings.Contains(csv, "CP3") && !strings.Contains(csv, "policy") {
		t.Fatalf("unexpected CRN contrasts CSV: %s", csv)
	}

	lineSvg := svg.RenderLineSVG(
		"Risk Trajectory",
		"Synthetic",
		"Step",
		"Risk",
		[][]float64{{0.9, 0.7, 0.5}, {0.9, 0.85, 0.8}},
		[]string{"FED", "UNCOORD"},
		[]string{"#16a34a", "#dc2626"},
	)
	if !strings.Contains(lineSvg, "<svg") || len(lineSvg) > 15360 {
		t.Fatalf("invalid line SVG length=%d", len(lineSvg))
	}

	matSvg := svg.RenderMatrixSVG(
		"Role Matrix",
		"4x4",
		[]string{"F0", "F1"},
		[]string{"E0", "E1"},
		[][]float64{{1.0, 2.0}, {3.0, 4.0}},
	)
	if !strings.Contains(matSvg, "<svg") || len(matSvg) > 15360 {
		t.Fatalf("invalid matrix SVG length=%d", len(matSvg))
	}
}
