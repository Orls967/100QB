package main

import (
	"fmt"
	"math"
	"strings"
)

var svgPalette = []string{"#0284c7", "#0f766e", "#d97706", "#dc2626", "#7c3aed"}

func xmlEsc(s string) string {
	r := strings.NewReplacer("&", "&amp;", "<", "&lt;", ">", "&gt;", `"`, "&quot;")
	return r.Replace(s)
}

func svgHeader(w, h int, title string) string {
	return fmt.Sprintf(
		`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d"><rect width="%d" height="%d" fill="#f8fafc"/><text x="16" y="24" font-family="monospace" font-size="13" font-weight="bold" fill="#0f172a">%s</text>`,
		w, h, w, h, w, h, xmlEsc(title),
	)
}

func dbColor(db float64) string {
	switch {
	case db >= 70.0:
		return "#dc2626"
	case db >= 63.0:
		return "#ea580c"
	case db >= 55.0:
		return "#eab308"
	case db >= 48.0:
		return "#14b8a6"
	default:
		return "#0284c7"
	}
}

func RenderCityNoiseSVG(title, subtitle string, city *CityModel, recvDB [NReceivers]float64, mitigIdx int) string {
	var b strings.Builder
	b.Grow(2800)
	b.WriteString(svgHeader(440, 360, title))
	fmt.Fprintf(&b, `<text x="16" y="40" font-family="monospace" font-size="10" fill="#475569">%s</text>`, xmlEsc(subtitle))
	// Plot box [20, 52] size 280x280 representing 2400x2400 m
	b.WriteString(`<rect x="20" y="52" width="280" height="280" fill="#ffffff" stroke="#cbd5e1"/>`)
	b.WriteString(`<line x1="160" y1="52" x2="160" y2="332" stroke="#e2e8f0" stroke-dasharray="3,3"/><line x1="20" y1="192" x2="300" y2="192" stroke="#e2e8f0" stroke-dasharray="3,3"/>`)
	scale := 280.0 / CitySizeM
	for _, r := range city.Roads {
		col := "#94a3b8"
		sw := "1.6"
		if r.Class == RoadArterial {
			col = "#475569"
			sw = "2.4"
		}
		if (mitigIdx == 3 && r.BarrierID >= 0) || (mitigIdx == 4 && r.BarrierID >= 0 && r.BarrierID < 2) {
			col = "#0f766e"
			sw = "3.0"
		}
		fmt.Fprintf(&b, `<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="%s"/>`,
			20+r.X1*scale, 332-r.Y1*scale, 20+r.X2*scale, 332-r.Y2*scale, col, sw)
	}
	for _, fs := range city.Fixed {
		fmt.Fprintf(&b, `<rect x="%.1f" y="%.1f" width="6" height="6" fill="#7c3aed"/>`, 20+fs.X*scale-3, 332-fs.Y*scale-3)
	}
	for i, rc := range city.Receivers {
		fmt.Fprintf(&b, `<circle cx="%.1f" cy="%.1f" r="3.5" fill="%s"/>`, 20+rc.X*scale, 332-rc.Y*scale, dbColor(recvDB[i]))
	}
	b.WriteString(`<text x="312" y="74" font-family="monospace" font-size="10" fill="#0f172a">Legend (dB)</text>`)
	labels := []string{">=70 dB", "63-70 dB", "55-63 dB", "48-55 dB", "<48 dB"}
	cols := []string{"#dc2626", "#ea580c", "#eab308", "#14b8a6", "#0284c7"}
	for i := 0; i < 5; i++ {
		y := 92 + i*18
		fmt.Fprintf(&b, `<circle cx="318" cy="%d" r="4" fill="%s"/><text x="328" y="%d" font-family="monospace" font-size="10" fill="#334155">%s</text>`, y, cols[i], y+3, xmlEsc(labels[i]))
	}
	b.WriteString(`</svg>`)
	return b.String()
}

func RenderDiurnalSVG(title, subtitle string, series [][NBlocks]float64, names []string) string {
	var b strings.Builder
	b.Grow(2200)
	b.WriteString(svgHeader(460, 270, title))
	fmt.Fprintf(&b, `<text x="16" y="40" font-family="monospace" font-size="10" fill="#475569">%s</text>`, xmlEsc(subtitle))
	b.WriteString(`<rect x="44" y="54" width="396" height="175" fill="#ffffff" stroke="#cbd5e1"/>`)
	yMin, yMax := 35.0, 80.0
	thY := 54 + 175.0*(1.0-(StudyThreshDB-yMin)/(yMax-yMin))
	fmt.Fprintf(&b, `<line x1="44" y1="%.1f" x2="440" y2="%.1f" stroke="#dc2626" stroke-dasharray="4,3"/>`, thY, thY)
	for si, ys := range series {
		var pts strings.Builder
		for k := 0; k < NBlocks; k++ {
			x := 56.0 + float64(k)*(372.0/float64(NBlocks-1))
			v := ys[k]
			if v < yMin {
				v = yMin
			}
			if v > yMax {
				v = yMax
			}
			y := 54.0 + 175.0*(1.0-(v-yMin)/(yMax-yMin))
			if k > 0 {
				pts.WriteByte(' ')
			}
			fmt.Fprintf(&pts, "%.1f,%.1f", x, y)
		}
		fmt.Fprintf(&b, `<polyline fill="none" stroke="%s" stroke-width="2" points="%s"/>`, svgPalette[si%len(svgPalette)], pts.String())
		fmt.Fprintf(&b, `<text x="%d" y="250" font-family="monospace" font-size="10" fill="%s">%s</text>`, 48+si*86, svgPalette[si%len(svgPalette)], xmlEsc(names[si]))
	}
	b.WriteString(`</svg>`)
	return b.String()
}

func RenderBarChartSVG(title, subtitle string, labels []string, vals []float64, unit string) string {
	var b strings.Builder
	b.Grow(1800)
	b.WriteString(svgHeader(440, 260, title))
	fmt.Fprintf(&b, `<text x="16" y="40" font-family="monospace" font-size="10" fill="#475569">%s</text>`, xmlEsc(subtitle))
	b.WriteString(`<rect x="40" y="54" width="380" height="156" fill="#ffffff" stroke="#cbd5e1"/>`)
	maxV := 1e-6
	for _, v := range vals {
		if math.Abs(v) > maxV {
			maxV = math.Abs(v)
		}
	}
	n := len(vals)
	slot := 360.0 / float64(n)
	bw := slot * 0.62
	for i, v := range vals {
		x := 50.0 + float64(i)*slot
		h := (math.Abs(v) / maxV) * 130.0
		y := 204.0 - h
		fmt.Fprintf(&b, `<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s"/>`, x, y, bw, h, svgPalette[i%len(svgPalette)])
		fmt.Fprintf(&b, `<text x="%.1f" y="224" font-family="monospace" font-size="9" fill="#334155">%s</text>`, x, xmlEsc(labels[i]))
		fmt.Fprintf(&b, `<text x="%.1f" y="%.1f" font-family="monospace" font-size="8" fill="#0f172a">%.1f%s</text>`, x, y-3, v, xmlEsc(unit))
	}
	b.WriteString(`</svg>`)
	return b.String()
}

func RenderHeatmapSVG(title, subtitle string, rowLabels, colLabels []string, grid [][]float64, vMin, vMax float64) string {
	var b strings.Builder
	b.Grow(2600)
	b.WriteString(svgHeader(460, 290, title))
	fmt.Fprintf(&b, `<text x="16" y="40" font-family="monospace" font-size="10" fill="#475569">%s</text>`, xmlEsc(subtitle))
	rows := len(grid)
	cols := 0
	if rows > 0 {
		cols = len(grid[0])
	}
	cw := 350.0 / float64(cols)
	ch := 180.0 / float64(rows)
	for r := 0; r < rows; r++ {
		fmt.Fprintf(&b, `<text x="16" y="%.1f" font-family="monospace" font-size="9" fill="#334155">%s</text>`, 62+float64(r)*ch+ch*0.6, xmlEsc(rowLabels[r]))
		for c := 0; c < cols; c++ {
			v := grid[r][c]
			t := 0.5
			if vMax > vMin {
				t = (v - vMin) / (vMax - vMin)
			}
			if t < 0 {
				t = 0
			} else if t > 1 {
				t = 1
			}
			red := int(30 + 195*t)
			grn := int(185 - 110*t)
			blu := int(215 - 175*t)
			x := 82.0 + float64(c)*cw
			y := 58.0 + float64(r)*ch
			fmt.Fprintf(&b, `<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="rgb(%d,%d,%d)" stroke="#f8fafc"/>`, x, y, cw, ch, red, grn, blu)
			fmt.Fprintf(&b, `<text x="%.1f" y="%.1f" font-family="monospace" font-size="8" fill="#0f172a">%.1f</text>`, x+4, y+ch*0.6, v)
		}
	}
	for c := 0; c < cols; c++ {
		fmt.Fprintf(&b, `<text x="%.1f" y="256" font-family="monospace" font-size="9" fill="#334155">%s</text>`, 86+float64(c)*cw, xmlEsc(colLabels[c]))
	}
	b.WriteString(`</svg>`)
	return b.String()
}

func RenderCISVG(title, subtitle string, labels []string, means, los, his []float64) string {
	var b strings.Builder
	b.Grow(1800)
	b.WriteString(svgHeader(440, 260, title))
	fmt.Fprintf(&b, `<text x="16" y="40" font-family="monospace" font-size="10" fill="#475569">%s</text>`, xmlEsc(subtitle))
	b.WriteString(`<rect x="48" y="54" width="372" height="162" fill="#ffffff" stroke="#cbd5e1"/>`)
	loAll, hiAll := 1e9, -1e9
	for i := range means {
		if los[i] < loAll {
			loAll = los[i]
		}
		if his[i] > hiAll {
			hiAll = his[i]
		}
	}
	if hiAll <= loAll {
		hiAll = loAll + 1.0
	}
	loAll -= 0.5
	hiAll += 0.5
	slot := 350.0 / float64(len(means))
	for i := range means {
		x := 64.0 + float64(i)*slot
		yM := 54 + 162.0*(1.0-(means[i]-loAll)/(hiAll-loAll))
		yL := 54 + 162.0*(1.0-(los[i]-loAll)/(hiAll-loAll))
		yH := 54 + 162.0*(1.0-(his[i]-loAll)/(hiAll-loAll))
		col := svgPalette[i%len(svgPalette)]
		fmt.Fprintf(&b, `<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="2"/>`, x, yL, x, yH, col)
		fmt.Fprintf(&b, `<circle cx="%.1f" cy="%.1f" r="4" fill="%s"/>`, x, yM, col)
		fmt.Fprintf(&b, `<text x="%.1f" y="234" font-family="monospace" font-size="9" fill="#334155">%s</text>`, x-10, xmlEsc(labels[i]))
	}
	b.WriteString(`</svg>`)
	return b.String()
}
