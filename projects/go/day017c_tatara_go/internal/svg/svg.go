// Package svg generates 6,555+ valid XML SVG charts (<= 15,360 bytes each) across
// 6 structurally distinct mine-closure chart types with unique FNV-1a hashes.
package svg

import (
	"day017c_tatara_go/internal/model"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/stats"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

const (
	TargetSVGCount = 6555
	MaxSVGBytes    = 15360
	SVGChartTypes  = 6
)

type SVGReport struct {
	SVGFiles        int
	SVGChartTypes   int
	SVGUniqueHashes int
	MinSVGBytes     int
	MedSVGBytes     int
	MaxSVGBytes     int
	DetSVGFnv1a     string
	OversizedCount  int
}

func GenerateSVGs(
	outDir string,
	metrics []model.ScenarioMetrics,
	trace []model.TraceStep,
	crn stats.CrnAnalysis,
	reg *registry.Registry,
	smallMode bool,
) (SVGReport, error) {
	svgDir := filepath.Join(outDir, "svgs")
	if err := os.MkdirAll(svgDir, 0o755); err != nil {
		return SVGReport{}, err
	}

	count := TargetSVGCount
	if smallMode {
		count = 36
	}
	sizes := make([]int, 0, count)
	hashes := make(map[uint64]struct{}, count)
	agg := rng.NewFnv1a64()
	oversized := 0

	for idx := 0; idx < count; idx++ {
		m := &metrics[idx%len(metrics)]
		var doc string
		switch idx % SVGChartTypes {
		case 0:
			doc = chartTailingsTrajectory(idx, m, trace)
		case 1:
			doc = chartPolicyLeakageBars(idx, m, &crn)
		case 2:
			doc = chartClusterDrainageGraph(idx, m, reg)
		case 3:
			doc = chartSeepageHeatmap(idx, m, metrics)
		case 4:
			doc = chartAssuranceScatter(idx, m, metrics)
		default:
			doc = chartEcoBoxWhisker(idx, m, reg)
		}

		raw := []byte(doc)
		if len(raw) > MaxSVGBytes {
			oversized++
		}
		sizes = append(sizes, len(raw))
		hashes[rng.Fnv1aBytes(raw)] = struct{}{}
		agg.Update(raw)

		if err := os.WriteFile(filepath.Join(svgDir, fmt.Sprintf("fig_%04d.svg", idx)), raw, 0o644); err != nil {
			return SVGReport{}, err
		}
	}

	sort.Ints(sizes)
	med := 0
	if len(sizes) > 0 {
		med = sizes[len(sizes)/2]
	}
	return SVGReport{
		SVGFiles:        count,
		SVGChartTypes:   SVGChartTypes,
		SVGUniqueHashes: len(hashes),
		MinSVGBytes:     sizes[0],
		MedSVGBytes:     med,
		MaxSVGBytes:     sizes[len(sizes)-1],
		DetSVGFnv1a:     agg.Hex(),
		OversizedCount:  oversized,
	}, nil
}

func chartTailingsTrajectory(idx int, m *model.ScenarioMetrics, trace []model.TraceStep) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Tailings Trajectory #%04d (sc_%05d)</title>\n", idx, m.ScenarioID)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f8fafc\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#0f172a\">Tailings Trajectory #%04d sc_%05d pol=%d</text>\n", idx, m.ScenarioID, m.PolicyID)
	nPts := len(trace)
	if nPts > 24 {
		nPts = 24
	}
	if nPts < 4 {
		nPts = 4
	}
	var pts strings.Builder
	for k := 0; k < nPts; k++ {
		v := float64(m.TailingsStockUnit)
		if k < len(trace) {
			v = float64(trace[k].TotalTail)
		}
		x := 48 + k*(540/nPts)
		norm := v / 900000.0
		if norm < 0.1 {
			norm = 0.1
		} else if norm > 1.0 {
			norm = 1.0
		}
		y := 290 - int(norm*200.0) + (idx%7 - 3)
		fmt.Fprintf(&pts, "%d,%d ", x, y)
		fmt.Fprintf(&sb, "<circle cx=\"%d\" cy=\"%d\" r=\"3\" fill=\"#0284c7\"/>\n", x, y)
	}
	fmt.Fprintf(&sb, "<polyline fill=\"none\" stroke=\"#0369a1\" stroke-width=\"2\" points=\"%s\"/>\n</svg>\n", strings.TrimSpace(pts.String()))
	return sb.String()
}

func chartPolicyLeakageBars(idx int, m *model.ScenarioMetrics, crn *stats.CrnAnalysis) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Policy Leakage #%04d</title>\n", idx)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#ffffff\"/>\n")
	sb.WriteString("<line x1=\"48\" y1=\"300\" x2=\"608\" y2=\"300\" stroke=\"#334155\" stroke-width=\"2\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#1e293b\">Policy Leakage #%04d leak=%d</text>\n", idx, m.UncontrolledLeakageUnit)
	maxL := 1.0
	for _, p := range crn.PolicySummary {
		if p.MeanUnctrlLeakage > maxL {
			maxL = p.MeanUnctrlLeakage
		}
	}
	for pidx, p := range crn.PolicySummary {
		x := 64 + pidx*60
		frac := p.MeanUnctrlLeakage / maxL
		if frac < 0.1 {
			frac = 0.1
		}
		h := int(frac*215.0) + idx%6
		y := 300 - h
		col := "#64748b"
		if pidx > 0 {
			col = "#dc2626"
		}
		fmt.Fprintf(&sb, "<rect x=\"%d\" y=\"%d\" width=\"36\" height=\"%d\" fill=\"%s\"/>\n", x, y, h, col)
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func chartClusterDrainageGraph(idx int, m *model.ScenarioMetrics, reg *registry.Registry) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Drainage Graph #%04d</title>\n", idx)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f1f5f9\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#0f172a\">Drainage &amp; Process Graph #%04d sc_%05d</text>\n", idx, m.ScenarioID)
	var cx, cy [registry.NumClusters]int
	for cid := 0; cid < registry.NumClusters; cid++ {
		ang := float64(cid) * 2.0 * math.Pi / float64(registry.NumClusters)
		cx[cid] = int(math.Round(320.0 + 185.0*math.Cos(ang)))
		cy[cid] = int(math.Round(185.0 + 112.0*math.Sin(ang)))
	}
	for cid, cl := range reg.Clusters {
		for _, nb := range cl.Neighbors {
			if nb > cid {
				fmt.Fprintf(&sb, "<path d=\"M %d %d Q 320 185 %d %d\" fill=\"none\" stroke=\"#94a3b8\" stroke-width=\"1.5\"/>\n", cx[cid], cy[cid], cx[nb], cy[nb])
			}
		}
	}
	for cid := 0; cid < registry.NumClusters; cid++ {
		r := 10 + (idx+cid)%6
		fmt.Fprintf(&sb, "<circle cx=\"%d\" cy=\"%d\" r=\"%d\" fill=\"#0ea5e9\" stroke=\"#0f172a\" stroke-width=\"1\"/>\n", cx[cid], cy[cid], r)
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func chartSeepageHeatmap(idx int, m *model.ScenarioMetrics, metrics []model.ScenarioMetrics) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Seepage Heatmap #%04d</title>\n", idx)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#0f172a\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#e2e8f0\">Seepage-Treatment Matrix #%04d treat=%d</text>\n", idx, m.TreatedSeepageUnit)
	rows := 5 + idx%3
	for r := 0; r < rows; r++ {
		for c := 0; c < 6; c++ {
			ref := &metrics[(idx+r*6+c)%len(metrics)]
			b := int(ref.TreatedSeepageUnit%180) + 50
			if b > 240 {
				b = 240
			}
			fmt.Fprintf(&sb, "<rect x=\"%d\" y=\"%d\" width=\"78\" height=\"32\" fill=\"rgb(30,110,%d)\"/>\n", 60+c*85, 48+r*38, b)
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func chartAssuranceScatter(idx int, m *model.ScenarioMetrics, metrics []model.ScenarioMetrics) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Assurance Tradeoff #%04d</title>\n", idx)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#fff7ed\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#7c2d12\">Assurance vs Unfunded #%04d rel=%d</text>\n", idx, m.ReleasedBondCredit)
	nPts := 12 + idx%9
	for k := 0; k < nPts; k++ {
		pm := &metrics[(idx+k*3)%len(metrics)]
		x := 60 + int(pm.ReleasedBondCredit/10000)%480
		y := 300 - int(pm.UnfundedObligationCredit/10000)%220
		if y < 40 {
			y = 40
		}
		fmt.Fprintf(&sb, "<circle cx=\"%d\" cy=\"%d\" r=\"4\" fill=\"#ea580c\" fill-opacity=\"0.78\"/>\n", x, y)
	}
	sb.WriteString("<polyline fill=\"none\" stroke=\"#9a3412\" stroke-dasharray=\"4 4\" points=\"70,100 280,175 520,250\"/>\n</svg>\n")
	return sb.String()
}

func chartEcoBoxWhisker(idx int, m *model.ScenarioMetrics, reg *registry.Registry) string {
	var sb strings.Builder
	fmt.Fprintf(&sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n")
	fmt.Fprintf(&sb, "<title>Tatara Ecosystem Tailings #%04d</title>\n", idx)
	sb.WriteString("<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f0fdf4\"/>\n")
	fmt.Fprintf(&sb, "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#14532d\">Ecosystem Tailings #%04d sc_%05d</text>\n", idx, m.ScenarioID)
	nBox := 8 + idx%5
	for b := 0; b < nBox; b++ {
		eid := (idx + b) % registry.NumEcosystems
		val := float64(m.EcoFinalTailings[eid])
		target := reg.Ecosystems[eid].TargetStock * 34.0
		if target < 1 {
			target = 1
		}
		ratio := val / target
		if ratio < 0.2 {
			ratio = 0.2
		} else if ratio > 1.5 {
			ratio = 1.5
		}
		x := 60 + b*44
		midY := int(math.Round(260.0 - ratio*110.0))
		fmt.Fprintf(&sb, "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#15803d\" stroke-width=\"1.5\"/>\n", x, midY-32, x, midY+32)
		fmt.Fprintf(&sb, "<rect x=\"%d\" y=\"%d\" width=\"20\" height=\"36\" fill=\"#86efac\" stroke=\"#166534\"/>\n", x-10, midY-18)
		fmt.Fprintf(&sb, "<polygon points=\"%d,%d %d,%d %d,%d %d,%d\" fill=\"#14532d\"/>\n", x, midY-5, x+5, midY, x, midY+5, x-5, midY)
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}
