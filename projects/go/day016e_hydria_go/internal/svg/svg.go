package svg

import (
	"bytes"
	"fmt"
	"os"
	"path/filepath"
	"sort"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/rng"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/stats"
)

const (
	TargetSVGCount = 6555
	MaxSVGBytes    = 15360
	NumChartTypes  = 6
)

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
	writeHeader(b, "Hydria Policy Net Export", idx)
	colors := [9]string{"#64748b", "#0284c7", "#059669", "#d97706", "#7c3aed", "#db2777", "#0891b2", "#dc2626", "#0f766e"}
	maxExp := 1.0
	for p := 0; p < 9; p++ {
		if crn.Policies[p].MeanExport > maxExp {
			maxExp = crn.Policies[p].MeanExport
		}
	}
	for p := 0; p < 9; p++ {
		val := crn.Policies[p].MeanExport
		if p == int(sc.ScID%9) {
			val = 0.5*val + 0.5*sc.NetExportEnergy
		}
		h := 180.0 * (val / (maxExp * 1.15))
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

func renderTidalWaveCurve(b *bytes.Buffer, idx int, sc *scenarios.ScenarioResult) {
	writeHeader(b, "Hydria Tidal & Corrosion", idx)
	var pts, poly bytes.Buffer
	poly.WriteString("30,245 ")
	nPts := 16 + (idx % 5)
	for k := 0; k < nPts; k++ {
		x := 30.0 + float64(k)*(420.0/float64(nPts-1))
		y := 220.0 - 130.0*sc.AvailabilityRatio*(0.65+0.35*float64(k%4)/3.0) + float64((k+idx)%7)*2.2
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
	fmt.Fprintf(b, `<polygon points="%s" fill="#bae6fd" fill-opacity="0.45"/>`+"\n", poly.String())
	fmt.Fprintf(b, `<polyline points="%s" fill="none" stroke="#0369a1" stroke-width="2.2"/>`+"\n", pts.String())
	fmt.Fprintf(b, `<line x1="30" y1="245" x2="450" y2="245" stroke="#334155" stroke-width="1"/>`+"\n")
	fmt.Fprintf(b, `<text x="16" y="284" font-family="monospace" font-size="10" fill="#475569">corr=%.2f avail=%.4f</text>`+"\n", sc.CorrosionPoints, sc.AvailabilityRatio)
	b.WriteString("</svg>\n")
}

func renderScatterTradeoff(b *bytes.Buffer, idx int, res []scenarios.ScenarioResult) {
	writeHeader(b, "Hydria Ramp vs Loss", idx)
	fmt.Fprintf(b, `<line x1="36" y1="250" x2="452" y2="250" stroke="#475569" stroke-width="1"/>`+"\n")
	fmt.Fprintf(b, `<line x1="36" y1="44" x2="36" y2="250" stroke="#475569" stroke-width="1"/>`+"\n")
	nDots := 17 + (idx % 8)
	for k := 0; k < nDots; k++ {
		s := &res[(idx*13+k*7)%len(res)]
		cx := 44.0 + (s.GridRampP95/25.0)*380.0
		if cx > 446 {
			cx = 446
		}
		cy := 242.0 - (s.ConvLossUnit/25000.0)*180.0
		if cy < 48 {
			cy = 48
		}
		r := 3.0 + float64(k%4)*0.8
		fmt.Fprintf(b, `<circle cx="%.1f" cy="%.1f" r="%.1f" fill="#0d9488" fill-opacity="0.72"/>`+"\n", cx, cy, r)
	}
	b.WriteString("</svg>\n")
}

func renderAssetGraph(b *bytes.Buffer, idx int, eco registry.Ecosystem, sc *scenarios.ScenarioResult) {
	writeHeader(b, "Hydria Asset Flow Graph", idx)
	nodes := [6][2]float64{{80, 90}, {80, 200}, {240, 90}, {240, 200}, {400, 145}, {240, 265}}
	edges := [7][2]int{{0, 2}, {1, 3}, {2, 4}, {3, 4}, {0, 3}, {2, 5}, {4, 5}}
	for eIdx, ed := range edges {
		n0, n1 := nodes[ed[0]], nodes[ed[1]]
		sw := 1.2 + 0.5*float64((idx+eIdx)%4)
		fmt.Fprintf(b, `<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#64748b" stroke-width="%.1f"/>`+"\n", n0[0], n0[1], n1[0], n1[1], sw)
	}
	for nIdx, nd := range nodes {
		col := "#0284c7"
		if nIdx >= 4 {
			col = "#059669"
		}
		fmt.Fprintf(b, `<circle cx="%.1f" cy="%.1f" r="14" fill="%s"/>`+"\n", nd[0], nd[1], col)
	}
	fmt.Fprintf(b, `<path d="M 95 90 Q 160 %d 225 90" fill="none" stroke="#d97706" stroke-width="1.6"/>`+"\n", 45+(idx%30))
	fmt.Fprintf(b, `<text x="16" y="286" font-family="monospace" font-size="10" fill="#334155">%s exp=%.0f</text>`+"\n", eco.Name, sc.NetExportEnergy)
	b.WriteString("</svg>\n")
}

func renderWhiskerCI(b *bytes.Buffer, idx int, crn *stats.CRNSummary) {
	writeHeader(b, "Hydria CRN Outage CI", idx)
	for p := 0; p < 9; p++ {
		e := crn.Policies[p]
		y := 52 + p*23
		cx := 80.0 + (e.MeanOutageTick/40.0)*260.0 + float64(idx%5)*0.8
		if cx > 400 {
			cx = 400
		}
		hw := 14.0 + (e.CI95/1000.0)*18.0
		if hw > 70 {
			hw = 70
		}
		fmt.Fprintf(b, `<line x1="%.1f" y1="%d" x2="%.1f" y2="%d" stroke="#0f172a" stroke-width="1.8"/>`+"\n", cx-hw, y, cx+hw, y)
		fmt.Fprintf(b, `<rect x="%.1f" y="%d" width="8" height="8" fill="#2563eb"/>`+"\n", cx-4, y-4)
	}
	b.WriteString("</svg>\n")
}

func renderHeatmap(b *bytes.Buffer, idx int, res []scenarios.ScenarioResult) {
	writeHeader(b, "Hydria Curtailment Heatmap", idx)
	palette := [4]string{"#dcfce7", "#fef08a", "#fdba74", "#f87171"}
	rows := 5 + (idx % 3)
	for r := 0; r < rows; r++ {
		for c := 0; c < 8; c++ {
			s := &res[(idx+r*8+c)%len(res)]
			lvl := int(s.CurtailedUnit / 18000.0)
			if lvl > 3 {
				lvl = 3
			}
			fmt.Fprintf(b, `<rect x="%d" y="%d" width="44" height="22" fill="%s" stroke="#cbd5e1"/>`+"\n", 36+c*50, 46+r*28, palette[lvl])
		}
	}
	b.WriteString("</svg>\n")
}

// GenerateAll creates 6,555 unique, valid XML SVGs across 6 distinct chart types.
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
		switch i % NumChartTypes {
		case 0:
			renderBarChart(&buf, i, crn, sc)
		case 1:
			renderTidalWaveCurve(&buf, i, sc)
		case 2:
			renderScatterTradeoff(&buf, i, res)
		case 3:
			renderAssetGraph(&buf, i, reg.Ecosystems[i%registry.NumEcosystems], sc)
		case 4:
			renderWhiskerCI(&buf, i, crn)
		default:
			renderHeatmap(&buf, i, res)
		}
		raw := buf.Bytes()
		if len(raw) > MaxSVGBytes {
			return st, fmt.Errorf("svg %d exceeds MaxSVGBytes (%d > %d)", i, len(raw), MaxSVGBytes)
		}
		hashes[rng.Fnv1aBytes(raw, rng.FnvOffset64)] = struct{}{}
		detHash = rng.Fnv1aBytes(raw, detHash)
		sizes[i] = len(raw)
		if err := os.WriteFile(filepath.Join(svgDir, fmt.Sprintf("fig_%05d.svg", i)), raw, 0o644); err != nil {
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
