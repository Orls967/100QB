package reportsvg

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"sort"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/model"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
)

const (
	TargetSVGCount = 6555
	NumChartTypes  = 6
)

// SVGSummary holds aggregate verification metrics over generated SVGs.
type SVGSummary struct {
	Count       int
	ChartTypes  int
	MinBytes    int
	MedBytes    int
	MaxBytes    int
	UniqueHash  int
	DetSVGFNV1a string
}

// GenerateAll creates 6,555 valid, distinct-structure SVGs across 6 chart types and returns their summary.
func GenerateAll(dir string, results []model.ScenarioResult) (SVGSummary, error) {
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return SVGSummary{}, err
	}

	sizes := make([]int, 0, TargetSVGCount)
	hashes := make(map[string]struct{}, TargetSVGCount)
	aggHash := rng.NewFNV1a()

	nRes := len(results)
	for i := 0; i < TargetSVGCount; i++ {
		r := results[(i*13)%nRes]
		kind := i % NumChartTypes
		var content string
		switch kind {
		case 0:
			content = renderBarChart(i, r)
		case 1:
			content = renderLineChart(i, r)
		case 2:
			content = renderScatterPlot(i, r)
		case 3:
			content = renderHeatmap(i, r)
		case 4:
			content = renderRadarChart(i, r)
		default:
			content = renderFanChart(i, r)
		}

		b := []byte(content)
		sizes = append(sizes, len(b))
		h := fmt.Sprintf("%016x", rng.HashBytes(b))
		hashes[h] = struct{}{}
		aggHash.WriteBytes(b)

		fname := fmt.Sprintf("fig_%04d_t%d.svg", i, kind)
		if err := os.WriteFile(filepath.Join(dir, fname), b, 0o644); err != nil {
			return SVGSummary{}, err
		}
	}

	sort.Ints(sizes)
	return SVGSummary{
		Count:       len(sizes),
		ChartTypes:  NumChartTypes,
		MinBytes:    sizes[0],
		MedBytes:    sizes[len(sizes)/2],
		MaxBytes:    sizes[len(sizes)-1],
		UniqueHash:  len(hashes),
		DetSVGFNV1a: aggHash.Hex(),
	}, nil
}

func renderBarChart(idx int, r model.ScenarioResult) string {
	bars := 4 + (idx % 4)
	vals := []float64{
		float64(r.DeliveredHeatUnit % 10000),
		float64(r.PipeLossHeatUnit % 5000),
		float64(r.UnmetHeatUnit % 4000),
		float64(r.PeakHeatLoadUnit % 3000),
		float64(r.CompletedRetrofitUnit % 2000),
		float64(r.NoShowIdleSlotUnit % 1500),
		float64(r.SummerIdleSlotUnit % 1800),
	}
	s := fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="180" viewBox="0 0 320 180">`+
		`<title>Ondol Bar #%d sc_%05d</title><rect x="0" y="0" width="320" height="180" fill="#fafafa"/>`+
		`<text x="12" y="18" font-size="11" fill="#222">Bar #%d sc_%05d pol=%d</text>`,
		idx, r.Spec.ID, idx, r.Spec.ID, r.Spec.Policy)
	for b := 0; b < bars; b++ {
		h := 16 + int(vals[b%len(vals)])%110
		x := 20 + b*38
		y := 160 - h
		s += fmt.Sprintf(`<rect x="%d" y="%d" width="24" height="%d" fill="#2b6cb0"/>`, x, y, h)
	}
	s += `</svg>`
	return s
}

func renderLineChart(idx int, r model.ScenarioResult) string {
	pts := 6 + (idx % 5)
	poly := ""
	circles := ""
	for p := 0; p < pts; p++ {
		x := 20 + p*42
		y := 35 + ((int(r.PeakHeatLoadUnit) + idx*7 + p*29) % 110)
		if p > 0 {
			poly += " "
		}
		poly += fmt.Sprintf("%d,%d", x, y)
		circles += fmt.Sprintf(`<circle cx="%d" cy="%d" r="3" fill="#c53030"/>`, x, y)
	}
	return fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="340" height="170" viewBox="0 0 340 170">`+
		`<title>Ondol Trajectory #%d sc_%05d</title><line x1="16" y1="150" x2="320" y2="150" stroke="#999"/>`+
		`<polyline fill="none" stroke="#c53030" stroke-width="2" points="%s"/>%s`+
		`<text x="16" y="18" font-size="10" fill="#333">Line #%d disr=%d gap=%.3f</text></svg>`,
		idx, r.Spec.ID, poly, circles, idx, r.Spec.Disruption, r.InsulationGapRatio)
}

func renderScatterPlot(idx int, r model.ScenarioResult) string {
	n := 8 + (idx % 6)
	dots := ""
	for k := 0; k < n; k++ {
		cx := 24 + ((idx*19 + k*37 + int(r.DeliveredHeatUnit)) % 270)
		cy := 28 + ((idx*13 + k*43 + int(r.PipeLossHeatUnit)) % 125)
		rad := 2 + (k % 3)
		dots += fmt.Sprintf(`<circle cx="%d" cy="%d" r="%d" fill="#2f855a" opacity="0.8"/>`, cx, cy, rad)
	}
	return fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="175" viewBox="0 0 320 175">`+
		`<title>Ondol Scatter #%d</title><rect x="14" y="22" width="290" height="140" fill="none" stroke="#cbd5e0"/>`+
		`%s<text x="16" y="15" font-size="10" fill="#1a202c">Scatter #%d sc_%05d</text></svg>`,
		idx, dots, idx, r.Spec.ID)
}

func renderHeatmap(idx int, r model.ScenarioResult) string {
	rows := 3 + (idx % 2)
	cols := 5 + (idx % 3)
	tiles := ""
	palette := []string{"#ebf8ff", "#90cdf4", "#4299e1", "#2b6cb0", "#1a365d"}
	for rr := 0; rr < rows; rr++ {
		for cc := 0; cc < cols; cc++ {
			cIdx := (idx + rr*3 + cc*5 + int(r.Spec.Policy)) % len(palette)
			tiles += fmt.Sprintf(`<rect x="%d" y="%d" width="32" height="22" fill="%s"/>`,
				20+cc*34, 30+rr*24, palette[cIdx])
		}
	}
	return fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="300" height="150" viewBox="0 0 300 150">`+
		`<title>Ondol Heatmap #%d</title>%s`+
		`<text x="20" y="18" font-size="10" fill="#222">Heatmap #%d heat=%d</text></svg>`,
		idx, tiles, idx, r.Spec.HeatRegime)
}

func renderRadarChart(idx int, r model.ScenarioResult) string {
	axes := 5 + (idx % 2)
	cx, cy := 120.0, 95.0
	radMax := 60.0
	poly := ""
	spokes := ""
	for a := 0; a < axes; a++ {
		ang := 2.0 * math.Pi * float64(a) / float64(axes)
		ox := cx + radMax*math.Cos(ang)
		oy := cy + radMax*math.Sin(ang)
		spokes += fmt.Sprintf(`<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#a0aec0"/>`, cx, cy, ox, oy)
		frac := 0.35 + 0.55*float64((idx+a*11+int(r.PeakHeatLoadUnit))%100)/100.0
		px := cx + radMax*frac*math.Cos(ang)
		py := cy + radMax*frac*math.Sin(ang)
		if a > 0 {
			poly += " "
		}
		poly += fmt.Sprintf("%.1f,%.1f", px, py)
	}
	return fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="240" height="180" viewBox="0 0 240 180">`+
		`<title>Ondol Radar #%d</title>%s<polygon points="%s" fill="#805ad5" fill-opacity="0.35" stroke="#553c9a"/>`+
		`<text x="10" y="16" font-size="10" fill="#222">Radar #%d sc_%05d</text></svg>`,
		idx, spokes, poly, idx, r.Spec.ID)
}

func renderFanChart(idx int, r model.ScenarioResult) string {
	n := 5 + (idx % 4)
	upper := ""
	lower := ""
	mid := ""
	for k := 0; k < n; k++ {
		x := 20 + k*40
		yMid := 75 + ((idx*5 + k*17 + int(r.CompletedRetrofitUnit)) % 40)
		spread := 12 + ((idx + k*3) % 18)
		upper += fmt.Sprintf("L%d,%d ", x, yMid-spread)
		lower = fmt.Sprintf("L%d,%d ", x, yMid+spread) + lower
		if k > 0 {
			mid += " "
		}
		mid += fmt.Sprintf("%d,%d", x, yMid)
	}
	dPath := fmt.Sprintf("M20,75 %s %s Z", upper, lower)
	return fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="165" viewBox="0 0 320 165">`+
		`<title>Ondol Fan #%d</title><path d="%s" fill="#fbd38d" stroke="none"/>`+
		`<polyline fill="none" stroke="#c05621" stroke-width="2" points="%s"/>`+
		`<text x="16" y="16" font-size="10" fill="#222">Fan #%d sc_%05d</text></svg>`,
		idx, dPath, mid, idx, r.Spec.ID)
}
