package svg

import (
	"bytes"
	"fmt"
	"os"
	"path/filepath"
	"sort"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/model"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

const TargetSVGCount = 6555

// SVGStats summarizes generated SVG counts, sizes, chart types, and determinism hash.
type SVGStats struct {
	Count        int    `json:"svg_files"`
	ChartTypes   int    `json:"svg_chart_types"`
	MinBytes     int    `json:"min_svg_bytes"`
	MedBytes     int    `json:"med_svg_bytes"`
	MaxBytes     int    `json:"max_svg_bytes"`
	UniqueHashes int    `json:"svg_unique_hashes"`
	DetSVGFNV1a  string `json:"det_svg_fnv1a"`
}

func renderBarSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	w1 := 30 + (r.ServedDemandUnit % 90)
	w2 := 20 + (r.LostDemandUnit % 80)
	w3 := 25 + (r.TruckDistanceUnit % 75)
	w4 := 15 + (r.ParkingViolationUnit % 65)
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="180" viewBox="0 0 320 180">`+
			`<title>Meguri Bar %04d sc=%s</title>`+
			`<rect x="0" y="0" width="320" height="180" fill="#f8fafc"/>`+
			`<rect x="28" y="%d" width="44" height="%d" fill="#2563eb"/>`+
			`<rect x="92" y="%d" width="44" height="%d" fill="#dc2626"/>`+
			`<rect x="156" y="%d" width="44" height="%d" fill="#059669"/>`+
			`<rect x="220" y="%d" width="44" height="%d" fill="#d97706"/>`+
			`<text x="16" y="20" font-size="11" fill="#0f172a">Bar #%04d %s pol=%d d=%d</text>`+
			`</svg>`,
		idx, r.Code, 155-w1, w1, 155-w2, w2, 155-w3, w3, 155-w4, w4, idx, r.Code, r.Policy, r.Disruption,
	)
}

func renderPolylineSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	y1 := 40 + (r.ServedDemandUnit % 85)
	y2 := 35 + (r.LostDemandUnit % 95)
	y3 := 45 + (r.EmptyDockTick % 75)
	y4 := 30 + (r.FullDockTick % 90)
	y5 := 40 + (r.TruckDistanceUnit % 80)
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="340" height="180" viewBox="0 0 340 180">`+
			`<title>Meguri Trajectory %04d sc=%s</title>`+
			`<polyline fill="none" stroke="#0284c7" stroke-width="2" points="20,%d 90,%d 160,%d 230,%d 300,%d"/>`+
			`<circle cx="20" cy="%d" r="3" fill="#0369a1"/>`+
			`<circle cx="160" cy="%d" r="3" fill="#0369a1"/>`+
			`<circle cx="300" cy="%d" r="3" fill="#0369a1"/>`+
			`<text x="16" y="20" font-size="11" fill="#1e293b">Line #%04d %s imb=%.4f</text>`+
			`</svg>`,
		idx, r.Code, y1, y2, y3, y4, y5, y1, y3, y5, idx, r.Code, r.DockImbalanceRatio,
	)
}

func renderPolygonRadarSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	dx1 := 15 + (r.ServedDemandUnit % 45)
	dx2 := 15 + (r.LostDemandUnit % 45)
	dy1 := 15 + (r.TruckDistanceUnit % 45)
	dy2 := 15 + (r.BatteryDepletedVehicleUnit % 40)
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="260" height="200" viewBox="0 0 260 200">`+
			`<title>Meguri Radar %04d sc=%s</title>`+
			`<polygon points="130,%d %d,100 130,%d %d,100" fill="rgba(16,185,129,0.35)" stroke="#059669" stroke-width="2"/>`+
			`<line x1="130" y1="30" x2="130" y2="170" stroke="#94a3b8" stroke-width="1"/>`+
			`<line x1="60" y1="100" x2="200" y2="100" stroke="#94a3b8" stroke-width="1"/>`+
			`<text x="14" y="18" font-size="10" fill="#0f172a">Radar #%04d %s f=%d w=%d</text>`+
			`</svg>`,
		idx, r.Code, 100-dy1, 130+dx1, 100+dy2, 130-dx2, idx, r.Code, r.Flow, r.Weather,
	)
}

func renderBezierPathSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	c1y := 30 + (r.EmptyDockTick % 100)
	c2y := 30 + (r.FullDockTick % 100)
	ey := 40 + (r.ServedDemandUnit % 90)
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="320" height="170" viewBox="0 0 320 170">`+
			`<title>Meguri Curve %04d sc=%s</title>`+
			`<path d="M 20 130 C 100 %d, 200 %d, 300 %d" fill="none" stroke="#7c3aed" stroke-width="2.5"/>`+
			`<text x="16" y="20" font-size="11" fill="#334155">Curve #%04d %s chg=%d walk=%.3f</text>`+
			`</svg>`,
		idx, r.Code, c1y, c2y, ey, idx, r.Code, r.ChargeEnergyUnit, r.AverageWalkDistanceUnit,
	)
}

func renderScatterSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	x1 := 30 + (r.TruckDistanceUnit % 220)
	y1 := 30 + (r.LostDemandUnit % 110)
	x2 := 30 + (r.ParkingViolationUnit % 220)
	y2 := 30 + (r.PriceInducedLossUnit % 110)
	rad := 4 + (r.CapLevel % 5)
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="300" height="170" viewBox="0 0 300 170">`+
			`<title>Meguri Scatter %04d sc=%s</title>`+
			`<circle cx="%d" cy="%d" r="%d" fill="#e11d48" opacity="0.75"/>`+
			`<circle cx="%d" cy="%d" r="%d" fill="#2563eb" opacity="0.75"/>`+
			`<line x1="20" y1="150" x2="280" y2="150" stroke="#64748b"/>`+
			`<text x="14" y="18" font-size="10" fill="#0f172a">Scatter #%04d %s rec=%.2f</text>`+
			`</svg>`,
		idx, r.Code, x1, y1, rad, x2, y2, rad+1, idx, r.Code, r.MedianRecoveryTick,
	)
}

func renderHeatmapSVG(idx int, r *model.ScenarioResult, buf *bytes.Buffer) {
	fmt.Fprintf(buf,
		`<svg xmlns="http://www.w3.org/2000/svg" width="280" height="160" viewBox="0 0 280 160">`+
			`<title>Meguri Matrix %04d sc=%s</title>`,
		idx, r.Code,
	)
	for row := 0; row < 3; row++ {
		for col := 0; col < 4; col++ {
			shade := 40 + ((r.ServedDemandUnit + r.LostDemandUnit + row*37 + col*53 + idx) % 180)
			fmt.Fprintf(buf, `<rect x="%d" y="%d" width="52" height="32" fill="rgb(%d,%d,210)"/>`,
				24+col*58, 32+row*38, shade, 220-shade/2)
		}
	}
	fmt.Fprintf(buf, `<text x="20" y="20" font-size="10" fill="#0f172a">Matrix #%04d %s pair=%.5f</text></svg>`,
		idx, r.Code, r.PairInteractionScore)
}

// GenerateAll creates >= 6,555 unique valid SVGs across 6 distinct chart types in outDir/svgs.
func GenerateAll(outDir string, results []model.ScenarioResult, count int) (SVGStats, error) {
	if count < TargetSVGCount {
		count = TargetSVGCount
	}
	svgDir := filepath.Join(outDir, "svgs")
	if err := os.MkdirAll(svgDir, 0o755); err != nil {
		return SVGStats{}, err
	}

	sizes := make([]int, count)
	hashes := make(map[uint64]struct{}, count)
	overall := rng.NewFNV1a()
	var buf bytes.Buffer
	buf.Grow(2048)

	for i := 0; i < count; i++ {
		buf.Reset()
		r := &results[(i*14)%len(results)]
		switch i % 6 {
		case 0:
			renderBarSVG(i, r, &buf)
		case 1:
			renderPolylineSVG(i, r, &buf)
		case 2:
			renderPolygonRadarSVG(i, r, &buf)
		case 3:
			renderBezierPathSVG(i, r, &buf)
		case 4:
			renderScatterSVG(i, r, &buf)
		case 5:
			renderHeatmapSVG(i, r, &buf)
		}

		data := buf.Bytes()
		sizes[i] = len(data)
		h := rng.HashBytes(data)
		hashes[h] = struct{}{}
		overall.WriteBytes(data)

		fname := filepath.Join(svgDir, fmt.Sprintf("fig_%05d.svg", i))
		if err := os.WriteFile(fname, data, 0o644); err != nil {
			return SVGStats{}, err
		}
	}

	sort.Ints(sizes)
	return SVGStats{
		Count:        count,
		ChartTypes:   6,
		MinBytes:     sizes[0],
		MedBytes:     sizes[len(sizes)/2],
		MaxBytes:     sizes[len(sizes)-1],
		UniqueHashes: len(hashes),
		DetSVGFNV1a:  overall.Hex(),
	}, nil
}
