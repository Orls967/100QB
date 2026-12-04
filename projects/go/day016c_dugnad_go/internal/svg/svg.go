package svg

import (
	"bytes"
	"fmt"
	"os"
	"path/filepath"
	"sort"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/stats"
)

const (
	TargetSVGCount = 6555
	MaxSVGBytes    = 15360
	NumChartTypes  = 6
)

// SVGStats summarizes the generated SVG corpus.
type SVGStats struct {
	Count       int
	ChartTypes  int
	UniqueHash  int
	MinBytes    int
	MedBytes    int
	MaxBytes    int
	DetSVGFnv1a string
}

func writeHeader(b *bytes.Buffer, title string, idx int) {
	b.WriteString(`<?xml version="1.0" encoding="UTF-8"?>` + "\n")
	fmt.Fprintf(b, `<svg xmlns="http://www.w3.org/2000/svg" width="480" height="300" viewBox="0 0 480 300">`+"\n")
	fmt.Fprintf(b, `<rect x="0" y="0" width="480" height="300" fill="#f8fafc"/>`+"\n")
	fmt.Fprintf(b, `<text x="16" y="24" font-family="monospace" font-size="13" fill="#0f172a">%s #%04d</text>`+"\n", title, idx)
}

func renderBarChart(b *bytes.Buffer, idx int, crn *stats.CRNSummary, sc *scenarios.ScenarioResult) {
	writeHeader(b, "Dugnad Policy Completion", idx)
	colors := [9]string{"#64748b", "#2563eb", "#059669", "#d97706", "#7c3aed", "#db2777", "#0891b2", "#dc2626", "#0f766e"}
	for p := 0; p < 9; p++ {
		val := crn.Policies[p].MeanCompletion
		if p == int(sc.ScID%9) {
			val = 0.5*val + 0.5*sc.CompletionRatio
		}
		h := 190.0 * val
		if h < 12.0 {
			h = 12.0
		}
		x := 28 + p*48
		y := 250.0 - h
		fmt.Fprintf(b, `<rect x="%d" y="%.1f" width="34" height="%.1f" fill="%s"/>`+"\n", x, y, h, colors[p])
		fmt.Fprintf(b, `<text x="%d" y="268" font-family="monospace" font-size="9" fill="#334155">P%d</text>`+"\n", x+9, p)
	}
	fmt.Fprintf(b, `<text x="16" y="288" font-family="monospace" font-size="10" fill="#475569">sc=%05d dis=%s</text>`+"\n", sc.ScID, sc.DisCode)
	b.WriteString("</svg>\n")
}

func renderPolylineTrend(b *bytes.Buffer, idx int, sc *scenarios.ScenarioResult) {
	writeHeader(b, "Dugnad Fatigue Trajectory", idx)
	var pts bytes.Buffer
	var poly bytes.Buffer
	poly.WriteString("30,245 ")
	nPts := 16 + (idx % 5)
	for k := 0; k < nPts; k++ {
		x := 30.0 + float64(k)*(420.0/float64(nPts-1))
		phase := float64((idx%17)+1) * 0.25
		y := 230.0 - 150.0*(0.35+0.45*sc.MeanFatigue)*(0.6+0.4*float64(k%4)/3.0) + float64((k+idx)%7)*2.2 - phase
		if y < 45 {
			y = 45
		}
		if y > 240 {
			y = 240
		}
		fmt.Fprintf(&pts, "%.1f,%.1f ", x, y)
		fmt.Fprintf(&poly, "%.1f,%.1f ", x, y)
	}
	poly.WriteString("450,245")
	fmt.Fprintf(b, `<polygon points="%s" fill="#bfdbfe" fill-opacity="0.45"/>`+"\n", poly.String())
	fmt.Fprintf(b, `<polyline points="%s" fill="none" stroke="#1d4ed8" stroke-width="2.2"/>`+"\n", pts.String())
	fmt.Fprintf(b, `<line x1="30" y1="245" x2="450" y2="245" stroke="#334155" stroke-width="1"/>`+"\n")
	fmt.Fprintf(b, `<text x="16" y="284" font-family="monospace" font-size="10" fill="#475569">fat=%.4f rest=%.4f</text>`+"\n", sc.MeanFatigue, sc.RestMinRatio)
	b.WriteString("</svg>\n")
}

func renderScatterTradeoff(b *bytes.Buffer, idx int, res []scenarios.ScenarioResult) {
	writeHeader(b, "Dugnad Activation vs Fatigue", idx)
	fmt.Fprintf(b, `<line x1="36" y1="250" x2="452" y2="250" stroke="#475569" stroke-width="1"/>`+"\n")
	fmt.Fprintf(b, `<line x1="36" y1="44" x2="36" y2="250" stroke="#475569" stroke-width="1"/>`+"\n")
	nDots := 18 + (idx % 9)
	for k := 0; k < nDots; k++ {
		s := &res[(idx*13+k*7)%len(res)]
		cx := 44.0 + (s.ActivationMedTick/18.0)*390.0
		if cx > 446 {
			cx = 446
		}
		cy := 242.0 - s.FatigueUnavailRat*420.0
		if cy < 48 {
			cy = 48
		}
		r := 3.2 + float64(k%4)*0.8
		fmt.Fprintf(b, `<circle cx="%.1f" cy="%.1f" r="%.1f" fill="#0284c7" fill-opacity="0.72"/>`+"\n", cx, cy, r)
	}
	b.WriteString("</svg>\n")
}

func renderDirectedGraph(b *bytes.Buffer, idx int, eco registry.Ecosystem, sc *scenarios.ScenarioResult) {
	writeHeader(b, "Dugnad Tier Dispatch Graph", idx)
	nodes := [6][2]float64{
		{80, 90}, {80, 200},
		{240, 90}, {240, 200},
		{400, 145}, {240, 265},
	}
	edges := [7][2]int{{0, 2}, {1, 3}, {2, 4}, {3, 4}, {0, 3}, {2, 5}, {4, 5}}
	for eIdx, ed := range edges {
		n0, n1 := nodes[ed[0]], nodes[ed[1]]
		sw := 1.2 + 0.5*float64((idx+eIdx)%4)
		fmt.Fprintf(b, `<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#64748b" stroke-width="%.1f"/>`+"\n", n0[0], n0[1], n1[0], n1[1], sw)
	}
	for nIdx, nd := range nodes {
		col := "#2563eb"
		if nIdx >= 4 {
			col = "#dc2626"
		}
		fmt.Fprintf(b, `<circle cx="%.1f" cy="%.1f" r="14" fill="%s"/>`+"\n", nd[0], nd[1], col)
	}
	fmt.Fprintf(b, `<path d="M 95 90 Q 160 %d 225 90" fill="none" stroke="#059669" stroke-width="1.6"/>`+"\n", 45+(idx%30))
	fmt.Fprintf(b, `<text x="16" y="286" font-family="monospace" font-size="10" fill="#334155">%s inter=%.4f</text>`+"\n", eco.Name, sc.InterClusterShare)
	b.WriteString("</svg>\n")
}

func renderWhiskerCI(b *bytes.Buffer, idx int, crn *stats.CRNSummary) {
	writeHeader(b, "Dugnad CRN 95% CI", idx)
	for p := 0; p < 9; p++ {
		e := crn.Policies[p]
		y := 52 + p*23
		cx := 80.0 + e.MeanCompletion*320.0 + float64(idx%5)*0.8
		hw := 14.0 + e.CI95*900.0
		if hw > 75 {
			hw = 75
		}
		fmt.Fprintf(b, `<line x1="%.1f" y1="%d" x2="%.1f" y2="%d" stroke="#0f172a" stroke-width="1.8"/>`+"\n", cx-hw, y, cx+hw, y)
		fmt.Fprintf(b, `<rect x="%.1f" y="%d" width="8" height="8" fill="#0d9488"/>`+"\n", cx-4, y-4)
	}
	b.WriteString("</svg>\n")
}

func renderHeatmap(b *bytes.Buffer, idx int, res []scenarios.ScenarioResult) {
	writeHeader(b, "Dugnad Backlog Heatmap", idx)
	palette := [4]string{"#dcfce7", "#fef08a", "#fdba74", "#f87171"}
	cols := 8
	rows := 5 + (idx % 3)
	for r := 0; r < rows; r++ {
		for c := 0; c < cols; c++ {
			s := &res[(idx+r*cols+c)%len(res)]
			lvl := int(s.QueuedRatio * 12.0)
			if lvl > 3 {
				lvl = 3
			}
			x := 36 + c*50
			y := 46 + r*28
			fmt.Fprintf(b, `<rect x="%d" y="%d" width="44" height="22" fill="%s" stroke="#cbd5e1"/>`+"\n", x, y, palette[lvl])
		}
	}
	b.WriteString("</svg>\n")
}

// GenerateAll creates 6,555 unique, valid XML SVGs across 6 distinct chart types in outDir/svgs.
func GenerateAll(svgDir string, reg *registry.Registry, res []scenarios.ScenarioResult, crn *stats.CRNSummary) (SVGStats, error) {
	var st SVGStats
	if err := os.MkdirAll(svgDir, 0o755); err != nil {
		return st, err
	}

	sizes := make([]int, TargetSVGCount)
	hashes := make(map[uint64]struct{}, TargetSVGCount)
	detHash := rng.FnvOffset64
	var buf bytes.Buffer

	for i := 0; i < TargetSVGCount; i++ {
		buf.Reset()
		sc := &res[i%len(res)]
		chartType := i % NumChartTypes
		switch chartType {
		case 0:
			renderBarChart(&buf, i, crn, sc)
		case 1:
			renderPolylineTrend(&buf, i, sc)
		case 2:
			renderScatterTradeoff(&buf, i, res)
		case 3:
			renderDirectedGraph(&buf, i, reg.Ecosystems[i%registry.NumEcosystems], sc)
		case 4:
			renderWhiskerCI(&buf, i, crn)
		default:
			renderHeatmap(&buf, i, res)
		}

		raw := buf.Bytes()
		if len(raw) > MaxSVGBytes {
			return st, fmt.Errorf("svg %d exceeds MaxSVGBytes (%d > %d)", i, len(raw), MaxSVGBytes)
		}
		h := rng.Fnv1aBytes(raw, rng.FnvOffset64)
		hashes[h] = struct{}{}
		detHash = rng.Fnv1aBytes(raw, detHash)
		sizes[i] = len(raw)

		fname := filepath.Join(svgDir, fmt.Sprintf("fig_%05d.svg", i))
		if err := os.WriteFile(fname, raw, 0o644); err != nil {
			return st, err
		}
	}

	sort.Ints(sizes)
	st.Count = TargetSVGCount
	st.ChartTypes = NumChartTypes
	st.UniqueHash = len(hashes)
	st.MinBytes = sizes[0]
	st.MedBytes = sizes[len(sizes)/2]
	st.MaxBytes = sizes[len(sizes)-1]
	st.DetSVGFnv1a = fmt.Sprintf("%016x", detHash)
	return st, nil
}
