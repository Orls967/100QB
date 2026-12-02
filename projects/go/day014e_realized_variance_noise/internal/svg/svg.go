package svg

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strings"
)

type Series struct {
	Label  string
	Color  string
	Dashed bool
	Points [][2]float64
}

func xmlEscape(s string) string {
	r := strings.NewReplacer("&", "&amp;", "<", "&lt;", ">", "&gt;", `"`, "&quot;")
	return r.Replace(s)
}

func RenderLineSVG(title, xLabel, yLabel string, series []Series, yMinForce, yMaxForce *float64) string {
	const w, h = 680.0, 400.0
	const ml, mr, mt, mb = 78.0, 24.0, 48.0, 58.0
	pw := w - ml - mr
	ph := h - mt - mb

	xmin, xmax := math.Inf(1), math.Inf(-1)
	ymin, ymax := math.Inf(1), math.Inf(-1)
	for _, s := range series {
		for _, pt := range s.Points {
			if !math.IsNaN(pt[0]) && !math.IsInf(pt[0], 0) && !math.IsNaN(pt[1]) && !math.IsInf(pt[1], 0) {
				if pt[0] < xmin {
					xmin = pt[0]
				}
				if pt[0] > xmax {
					xmax = pt[0]
				}
				if pt[1] < ymin {
					ymin = pt[1]
				}
				if pt[1] > ymax {
					ymax = pt[1]
				}
			}
		}
	}
	if yMinForce != nil {
		ymin = *yMinForce
	}
	if yMaxForce != nil {
		ymax = *yMaxForce
	}
	if math.IsInf(xmin, 0) || math.Abs(xmax-xmin) < 1e-15 {
		xmin, xmax = 0.0, 1.0
	}
	if math.IsInf(ymin, 0) || math.Abs(ymax-ymin) < 1e-15 {
		ymin -= 1.0
		ymax += 1.0
	} else {
		pad := 0.06 * (ymax - ymin)
		if yMinForce == nil {
			ymin -= pad
		}
		if yMaxForce == nil {
			ymax += pad
		}
	}

	mapX := func(x float64) float64 { return ml + ((x-xmin)/(xmax-xmin))*pw }
	mapY := func(y float64) float64 { return mt + ph - ((y-ymin)/(ymax-ymin))*ph }

	var sb strings.Builder
	fmt.Fprintf(&sb, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %.0f %.0f\" width=\"%.0f\" height=\"%.0f\" font-family=\"system-ui,-apple-system,sans-serif\">\n<rect width=\"%.0f\" height=\"%.0f\" fill=\"#ffffff\"/>\n<text x=\"%.1f\" y=\"26\" text-anchor=\"middle\" font-size=\"14\" font-weight=\"600\" fill=\"#111827\">%s</text>\n", w, h, w, h, w, h, w*0.5, xmlEscape(title))

	for i := 0; i <= 4; i++ {
		frac := float64(i) / 4.0
		yv := ymin + frac*(ymax-ymin)
		yp := mapY(yv)
		fmt.Fprintf(&sb, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"end\" font-size=\"10\" fill=\"#4b5563\">%.3e</text>\n", ml, yp, ml+pw, yp, ml-6.0, yp+3.5, yv)

		xv := xmin + frac*(xmax-xmin)
		xp := mapX(xv)
		fmt.Fprintf(&sb, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-size=\"10\" fill=\"#4b5563\">%.2f</text>\n", xp, mt, xp, mt+ph, xp, mt+ph+16.0, xv)
	}

	fmt.Fprintf(&sb, "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"none\" stroke=\"#374151\" stroke-width=\"1.2\"/>\n<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-size=\"11\" fill=\"#1f2937\">%s</text>\n<text x=\"16\" y=\"%.1f\" text-anchor=\"middle\" font-size=\"11\" fill=\"#1f2937\" transform=\"rotate(-90 16 %.1f)\">%s</text>\n", ml, mt, pw, ph, ml+pw*0.5, h-14.0, xmlEscape(xLabel), mt+ph*0.5, mt+ph*0.5, xmlEscape(yLabel))

	for _, s := range series {
		if len(s.Points) == 0 {
			continue
		}
		var pts strings.Builder
		for _, pt := range s.Points {
			fmt.Fprintf(&pts, "%.1f,%.1f ", mapX(pt[0]), mapY(pt[1]))
		}
		dash := ""
		if s.Dashed {
			dash = " stroke-dasharray=\"5,4\""
		}
		fmt.Fprintf(&sb, "<polyline fill=\"none\" stroke=\"%s\" stroke-width=\"2\"%s points=\"%s\"/>\n", s.Color, dash, strings.TrimSpace(pts.String()))
		for _, pt := range s.Points {
			fmt.Fprintf(&sb, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"2.8\" fill=\"%s\"/>\n", mapX(pt[0]), mapY(pt[1]), s.Color)
		}
	}

	ly := mt + 14.0
	for _, s := range series {
		fmt.Fprintf(&sb, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"%s\" stroke-width=\"2.5\"/>\n<text x=\"%.1f\" y=\"%.1f\" font-size=\"10\" fill=\"#111827\">%s</text>\n", ml+10.0, ly, ml+26.0, ly, s.Color, ml+32.0, ly+3.5, xmlEscape(s.Label))
		ly += 15.0
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

type WinnerCell struct {
	N      int
	Xi     float64
	Winner string
}

// RenderWinnerMapSVG renders the 5x6 (n, xi) exact winner-estimator heatmap.
func RenderWinnerMapSVG(title string, ns []int, xis []float64, cells []WinnerCell) string {
	const w, h = 680.0, 400.0
	const ml, mr, mt, mb = 88.0, 140.0, 48.0, 56.0
	pw := w - ml - mr
	ph := h - mt - mb

	colors := map[string]string{
		"RV":        "#2563eb",
		"RV_sparse": "#7c3aed",
		"TSRV":      "#059669",
		"MSRV":      "#0d9488",
		"PA":        "#d97706",
		"RK_Parzen": "#dc2626",
		"RK_TH":     "#db2777",
	}

	var sb strings.Builder
	fmt.Fprintf(&sb, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %.0f %.0f\" width=\"%.0f\" height=\"%.0f\" font-family=\"system-ui,-apple-system,sans-serif\">\n<rect width=\"%.0f\" height=\"%.0f\" fill=\"#ffffff\"/>\n<text x=\"%.1f\" y=\"26\" text-anchor=\"middle\" font-size=\"14\" font-weight=\"600\" fill=\"#111827\">%s</text>\n", w, h, w, h, w, h, w*0.5, xmlEscape(title))

	cw := pw / float64(len(xis))
	ch := ph / float64(len(ns))
	for _, c := range cells {
		ni, xiIdx := 0, 0
		for i, nv := range ns {
			if nv == c.N {
				ni = i
			}
		}
		for j, xv := range xis {
			if math.Abs(xv-c.Xi) < 1e-9 {
				xiIdx = j
			}
		}
		col := colors[c.Winner]
		if col == "" {
			col = "#6b7280"
		}
		x := ml + float64(xiIdx)*cw
		y := mt + float64(len(ns)-1-ni)*ch
		fmt.Fprintf(&sb, "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"%s\" stroke=\"#ffffff\" stroke-width=\"1.5\"/>\n<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-size=\"10\" font-weight=\"600\" fill=\"#ffffff\">%s</text>\n", x, y, cw, ch, col, x+cw*0.5, y+ch*0.5+3.5, xmlEscape(c.Winner))
	}

	for j, xv := range xis {
		x := ml + (float64(j)+0.5)*cw
		fmt.Fprintf(&sb, "<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-size=\"10\" fill=\"#374151\">xi=%.1f</text>\n", x, mt+ph+18.0, xv)
	}
	for i, nv := range ns {
		y := mt + (float64(len(ns)-1-i)+0.5)*ch + 3.5
		fmt.Fprintf(&sb, "<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"end\" font-size=\"10\" fill=\"#374151\">n=%d</text>\n", ml-8.0, y, nv)
	}

	// Legend
	ly := mt + 14.0
	for _, name := range []string{"RV", "RV_sparse", "TSRV", "MSRV", "PA", "RK_Parzen", "RK_TH"} {
		fmt.Fprintf(&sb, "<rect x=\"%.1f\" y=\"%.1f\" width=\"12\" height=\"12\" fill=\"%s\"/>\n<text x=\"%.1f\" y=\"%.1f\" font-size=\"10\" fill=\"#111827\">%s</text>\n", ml+pw+14.0, ly-10.0, colors[name], ml+pw+32.0, ly, name)
		ly += 20.0
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func WriteGalleryHTML(outDir string, items [][2]string) error {
	var sb strings.Builder
	sb.WriteString(`<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8"/>
<title>Day 014e — Varians Terintegrasi di Bawah Derau Mikrostruktur</title>
<style>
body{font-family:system-ui,-apple-system,sans-serif;max-width:1180px;margin:24px auto;padding:0 16px;background:#f9fafb;color:#111827}
h1{font-size:1.5rem;margin-bottom:6px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(520px,1fr));gap:18px;margin-top:18px}
.card{background:#fff;border:1px solid #e5e7eb;border-radius:8px;padding:12px}
.card h2{font-size:.95rem;margin:0 0 8px 0;color:#1f2937}
.card img{width:100%;height:auto;display:block}
</style>
</head>
<body>
<h1>Day 014e — Estimasi Varians Terintegrasi di Bawah Derau Mikrostruktur (Go Murni)</h1>
<p>Galeri grafik SVG (data sintetis, stdlib Go murni).</p>
<div class="grid">
`)
	for _, it := range items {
		fmt.Fprintf(&sb, "<div class=\"card\"><h2>%s</h2><img src=\"%s\" alt=\"%s\"/></div>\n", xmlEscape(it[1]), it[0], xmlEscape(it[1]))
	}
	sb.WriteString("</div>\n</body>\n</html>\n")
	return os.WriteFile(filepath.Join(outDir, "rv_gallery.html"), []byte(sb.String()), 0644)
}
