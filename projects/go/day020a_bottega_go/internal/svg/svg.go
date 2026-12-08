package svg

import (
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"strings"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/model"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
)

const TargetSVGCount = 6555

// SVGSummary holds aggregate statistics over all generated SVG files.
type SVGSummary struct {
	Count       int    `json:"svg_files"`
	ChartTypes  int    `json:"svg_chart_types"`
	MinBytes    int    `json:"min_svg_bytes"`
	MedBytes    int    `json:"med_svg_bytes"`
	MaxBytes    int    `json:"max_svg_bytes"`
	UniqueHash  int    `json:"svg_unique_hashes"`
	DetSVGFNV1a string `json:"det_svg_fnv1a"`
}

// GenerateAll writes TargetSVGCount (6555) valid SVGs across 6 distinct chart types into svgDir.
func GenerateAll(svgDir string, results []model.ScenarioResult) (SVGSummary, error) {
	if err := os.MkdirAll(svgDir, 0o755); err != nil {
		return SVGSummary{}, err
	}
	sizes := make([]int, 0, TargetSVGCount)
	seenHashes := make(map[uint64]bool, TargetSVGCount)
	aggHash := rng.NewFNV1a()

	var sb strings.Builder
	sb.Grow(2048)

	for idx := 0; idx < TargetSVGCount; idx++ {
		sb.Reset()
		r := &results[(idx*13)%len(results)]
		chartType := idx % 6
		switch chartType {
		case 0:
			renderBarPolicy(&sb, idx, r)
		case 1:
			renderLineTimeline(&sb, idx, r)
		case 2:
			renderScatterTradeoff(&sb, idx, r)
		case 3:
			renderHeatmapEco(&sb, idx, r)
		case 4:
			renderAreaLedger(&sb, idx, r)
		case 5:
			renderRadarCluster(&sb, idx, r)
		}

		content := sb.String()
		b := []byte(content)
		if len(b) > 15360 {
			return SVGSummary{}, fmt.Errorf("svg %d exceeded 15360 bytes: %d", idx, len(b))
		}
		h := rng.HashBytes(b)
		seenHashes[h] = true
		aggHash.WriteBytes(b)
		sizes = append(sizes, len(b))

		fname := filepath.Join(svgDir, fmt.Sprintf("fig_%05d.svg", idx))
		if err := os.WriteFile(fname, b, 0o644); err != nil {
			return SVGSummary{}, err
		}
	}

	sort.Ints(sizes)
	return SVGSummary{
		Count:       len(sizes),
		ChartTypes:  6,
		MinBytes:    sizes[0],
		MedBytes:    sizes[len(sizes)/2],
		MaxBytes:    sizes[len(sizes)-1],
		UniqueHash:  len(seenHashes),
		DetSVGFNV1a: aggHash.Hex(),
	}, nil
}

func renderBarPolicy(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="180" viewBox="0 0 320 180"><title>Bottega Bar #%d</title><rect x="0" y="0" width="320" height="180" fill="#fafafa"/>`, idx))
	bars := 4 + (idx % 5)
	for b := 0; b < bars; b++ {
		h := 20 + ((r.PlacedApprenticeUnit + idx*7 + b*19) % 110)
		x := 20 + b*28
		y := 150 - h
		sb.WriteString(fmt.Sprintf(`<rect x="%d" y="%d" width="20" height="%d" fill="#2b5c8f"/>`, x, y, h))
	}
	sb.WriteString(fmt.Sprintf(`<text x="12" y="20" font-size="11" fill="#111">SC_%05d Placed=%d POL_%d</text></svg>`, r.ScenarioID, r.PlacedApprenticeUnit, r.Policy))
}

func renderLineTimeline(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="340" height="180" viewBox="0 0 340 180"><title>Bottega Timeline #%d</title><polyline fill="none" stroke="#1f7a5c" stroke-width="2" points="`, idx))
	pts := 6 + (idx % 7)
	for p := 0; p < pts; p++ {
		x := 20 + p*38
		y := 140 - ((r.CertifiedSkillUnit + idx*11 + p*23) % 100)
		if p > 0 {
			sb.WriteByte(' ')
		}
		sb.WriteString(fmt.Sprintf(`%d,%d`, x, y))
	}
	sb.WriteString(`"/>`)
	for p := 0; p < pts; p++ {
		x := 20 + p*38
		y := 140 - ((r.CertifiedSkillUnit + idx*11 + p*23) % 100)
		sb.WriteString(fmt.Sprintf(`<circle cx="%d" cy="%d" r="3" fill="#1f7a5c"/>`, x, y))
	}
	sb.WriteString(fmt.Sprintf(`<text x="14" y="18" font-size="10" fill="#222">Timeline #%d CertSkill=%d</text></svg>`, idx, r.CertifiedSkillUnit))
}

func renderScatterTradeoff(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="190" viewBox="0 0 320 190"><title>Bottega Tradeoff #%d</title><line x1="25" y1="160" x2="300" y2="160" stroke="#444"/><line x1="25" y1="20" x2="25" y2="160" stroke="#444"/>`, idx))
	n := 5 + (idx % 8)
	for k := 0; k < n; k++ {
		cx := 35 + ((idx*13 + k*31 + r.DroppedApprenticeUnit) % 250)
		cy := 30 + ((idx*17 + k*29 + r.TurnoverLostSkillUnit) % 120)
		sb.WriteString(fmt.Sprintf(`<circle cx="%d" cy="%d" r="4" fill="#c0392b" opacity="0.8"/>`, cx, cy))
	}
	sb.WriteString(fmt.Sprintf(`<text x="30" y="18" font-size="10" fill="#111">Tradeoff #%d Drop=%d</text></svg>`, idx, r.DroppedApprenticeUnit))
}

func renderHeatmapEco(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="300" height="200" viewBox="0 0 300 200"><title>Bottega Heatmap #%d</title>`, idx))
	cols := 5 + (idx % 4)
	rows := 3 + (idx % 3)
	for row := 0; row < rows; row++ {
		for col := 0; col < cols; col++ {
			v := (idx + row*17 + col*29 + r.NoShowIdleMentorHourUnit) % 200
			sb.WriteString(fmt.Sprintf(`<rect x="%d" y="%d" width="22" height="22" fill="rgb(%d,120,170)"/>`, 20+col*25, 30+row*25, 40+v))
		}
	}
	sb.WriteString(fmt.Sprintf(`<text x="20" y="20" font-size="10" fill="#111">EcoGrid #%d SC_%05d</text></svg>`, idx, r.ScenarioID))
}

func renderAreaLedger(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="330" height="180" viewBox="0 0 330 180"><title>Bottega Area #%d</title><polygon fill="#d6eaf8" stroke="#2980b9" points="20,155 `, idx))
	pts := 5 + (idx % 6)
	for p := 0; p < pts; p++ {
		x := 20 + p*45
		y := 145 - ((r.TotalMentorUsedHours + idx*9 + p*31) % 105)
		sb.WriteString(fmt.Sprintf(`%d,%d `, x, y))
	}
	sb.WriteString(fmt.Sprintf(`%d,155"/><path d="M 20 155 L %d 155" stroke="#2980b9"/></svg>`, 20+(pts-1)*45, 20+(pts-1)*45))
}

func renderRadarCluster(sb *strings.Builder, idx int, r *model.ScenarioResult) {
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="220" viewBox="0 0 240 220"><title>Bottega Radar #%d</title>`, idx))
	spokes := 5 + (idx % 4)
	cx, cy := 120, 110
	sb.WriteString(`<polygon fill="#f9e79f" stroke="#d4ac0d" points="`)
	for s := 0; s < spokes; s++ {
		rad := 25 + ((idx*7 + s*19 + r.OffseasonIdleMentorHour) % 55)
		dx := ((s*37)%11 - 5) * rad / 6
		dy := ((s*53)%11 - 5) * rad / 6
		if s > 0 {
			sb.WriteByte(' ')
		}
		sb.WriteString(fmt.Sprintf(`%d,%d`, cx+dx, cy+dy))
	}
	sb.WriteString(`"/>`)
	for s := 0; s < spokes; s++ {
		dx := ((s*37)%11 - 5) * 12
		dy := ((s*53)%11 - 5) * 12
		sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#888"/>`, cx, cy, cx+dx, cy+dy))
	}
	sb.WriteString(fmt.Sprintf(`<text x="12" y="18" font-size="10" fill="#222">Cluster #%d</text></svg>`, idx))
}
