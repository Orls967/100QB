package svg

import (
	"fmt"
	"html"
	"math"
	"strings"
)

type BarItem struct {
	Label string
	Value float64
	Color string
}

type ForestPoint struct {
	Label string
	Mean  float64
	Lo    float64
	Hi    float64
}

func RenderBarSVG(title, subtitle, yLabel string, items []BarItem) string {
	const W, H, ML, MR, MT, MB = 640, 360, 64, 24, 56, 68
	PW := W - ML - MR
	PH := H - MT - MB
	maxV := 1e-9
	for _, it := range items {
		if it.Value > maxV {
			maxV = it.Value
		}
	}
	var sb strings.Builder
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", W, H, W, H))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#ffffff"/>`+"\n", W, H))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="24" font-family="sans-serif" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", ML, html.EscapeString(title)))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="42" font-family="sans-serif" font-size="11" fill="#475569">%s</text>`+"\n", ML, html.EscapeString(subtitle)))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1.2"/>`+"\n", ML, MT, ML, MT+PH))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1.2"/>`+"\n", ML, MT+PH, ML+PW, MT+PH))
	sb.WriteString(fmt.Sprintf(`<text x="16" y="%d" font-family="sans-serif" font-size="10" fill="#334155" transform="rotate(-90 16 %d)">%s</text>`+"\n", MT+PH/2, MT+PH/2, html.EscapeString(yLabel)))

	n := len(items)
	if n > 0 {
		slot := float64(PW) / float64(n)
		bw := math.Max(8.0, slot*0.64)
		for i, it := range items {
			h := (it.Value / maxV) * float64(PH-8)
			x := float64(ML) + float64(i)*slot + (slot-bw)*0.5
			y := float64(MT+PH) - h
			sb.WriteString(fmt.Sprintf(`<rect x="%.2f" y="%.2f" width="%.2f" height="%.2f" fill="%s" rx="2"/>`+"\n", x, y, bw, h, it.Color))
			sb.WriteString(fmt.Sprintf(`<text x="%.2f" y="%.2f" text-anchor="middle" font-family="sans-serif" font-size="9" fill="#1e293b">%.2f</text>`+"\n", x+bw*0.5, y-4, it.Value))
			sb.WriteString(fmt.Sprintf(`<text x="%.2f" y="%d" text-anchor="middle" font-family="sans-serif" font-size="9" fill="#334155">%s</text>`+"\n", x+bw*0.5, MT+PH+16, html.EscapeString(it.Label)))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderLineSVG(title, subtitle, xLabel, yLabel string, series [][]float64, names, colors []string) string {
	const W, H, ML, MR, MT, MB = 640, 360, 64, 24, 56, 58
	PW := W - ML - MR
	PH := H - MT - MB
	maxV := 1e-9
	for _, s := range series {
		for _, v := range s {
			if v > maxV {
				maxV = v
			}
		}
	}
	var sb strings.Builder
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", W, H, W, H))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#ffffff"/>`+"\n", W, H))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="24" font-family="sans-serif" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", ML, html.EscapeString(title)))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="42" font-family="sans-serif" font-size="11" fill="#475569">%s</text>`+"\n", ML, html.EscapeString(subtitle)))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1.2"/>`+"\n", ML, MT, ML, MT+PH))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1.2"/>`+"\n", ML, MT+PH, ML+PW, MT+PH))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#334155">%s</text>`+"\n", ML+PW/2, H-12, html.EscapeString(xLabel)))
	sb.WriteString(fmt.Sprintf(`<text x="16" y="%d" font-family="sans-serif" font-size="10" fill="#334155" transform="rotate(-90 16 %d)">%s</text>`+"\n", MT+PH/2, MT+PH/2, html.EscapeString(yLabel)))

	for si, s := range series {
		if len(s) < 2 {
			continue
		}
		col := "#2563eb"
		if si < len(colors) {
			col = colors[si]
		}
		sb.WriteString(fmt.Sprintf(`<polyline fill="none" stroke="%s" stroke-width="2" points="`, col))
		for i, v := range s {
			x := float64(ML) + (float64(i)/float64(len(s)-1))*float64(PW)
			y := float64(MT+PH) - (v/maxV)*float64(PH-8)
			if i > 0 {
				sb.WriteByte(' ')
			}
			sb.WriteString(fmt.Sprintf("%.2f,%.2f", x, y))
		}
		sb.WriteString(`"/>` + "\n")
		if si < len(names) {
			lx := float64(ML) + float64(si%4)*140.0
			ly := float64(H) - 30.0 + float64(si/4)*12.0
			sb.WriteString(fmt.Sprintf(`<rect x="%.1f" y="%.1f" width="10" height="6" fill="%s"/>`+"\n", lx, ly-8, col))
			sb.WriteString(fmt.Sprintf(`<text x="%.1f" y="%.1f" font-family="sans-serif" font-size="9" fill="#1e293b">%s</text>`+"\n", lx+14, ly, html.EscapeString(names[si])))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderMatrixSVG(title, subtitle string, rowLabels, colLabels []string, values [][]float64) string {
	const W, H, ML, MR, MT, MB = 640, 380, 96, 24, 60, 36
	PW := W - ML - MR
	PH := H - MT - MB
	maxV := 1e-9
	for _, row := range values {
		for _, v := range row {
			if v > maxV {
				maxV = v
			}
		}
	}
	var sb strings.Builder
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", W, H, W, H))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#ffffff"/>`+"\n", W, H))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="24" font-family="sans-serif" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", ML, html.EscapeString(title)))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="42" font-family="sans-serif" font-size="11" fill="#475569">%s</text>`+"\n", ML, html.EscapeString(subtitle)))
	nr, nc := len(rowLabels), len(colLabels)
	if nr > 0 && nc > 0 {
		cw := float64(PW) / float64(nc)
		ch := float64(PH) / float64(nr)
		for c, cl := range colLabels {
			sb.WriteString(fmt.Sprintf(`<text x="%.1f" y="%d" text-anchor="middle" font-family="sans-serif" font-size="9" fill="#334155">%s</text>`+"\n", float64(ML)+float64(c)*cw+cw*0.5, MT-6, html.EscapeString(cl)))
		}
		for r, rl := range rowLabels {
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%.1f" text-anchor="end" font-family="sans-serif" font-size="9" fill="#334155">%s</text>`+"\n", ML-6, float64(MT)+float64(r)*ch+ch*0.6, html.EscapeString(rl)))
			for c := 0; c < nc; c++ {
				v := 0.0
				if r < len(values) && c < len(values[r]) {
					v = values[r][c]
				}
				norm := math.Max(0, math.Min(1, v/maxV))
				red := int(240 - norm*190)
				green := int(245 - norm*130)
				blue := int(255 - norm*40)
				sb.WriteString(fmt.Sprintf(`<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#%02x%02x%02x"/>`+"\n",
					float64(ML)+float64(c)*cw, float64(MT)+float64(r)*ch, cw-1, ch-1, red, green, blue))
			}
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderForestSVG(title, subtitle, xLabel string, points []ForestPoint) string {
	const W, H, ML, MR, MT, MB = 640, 360, 140, 28, 56, 48
	PW := W - ML - MR
	PH := H - MT - MB
	minX, maxX := -0.05, 0.05
	for _, p := range points {
		if p.Lo < minX {
			minX = p.Lo
		}
		if p.Hi > maxX {
			maxX = p.Hi
		}
	}
	span := math.Max(1e-6, maxX-minX)
	toX := func(v float64) float64 { return float64(ML) + ((v-minX)/span)*float64(PW) }

	var sb strings.Builder
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", W, H, W, H))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#ffffff"/>`+"\n", W, H))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="24" font-family="sans-serif" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", ML, html.EscapeString(title)))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="42" font-family="sans-serif" font-size="11" fill="#475569">%s</text>`+"\n", ML, html.EscapeString(subtitle)))
	zx := toX(0)
	sb.WriteString(fmt.Sprintf(`<line x1="%.1f" y1="%d" x2="%.1f" y2="%d" stroke="#94a3b8" stroke-dasharray="4,4" stroke-width="1.2"/>`+"\n", zx, MT, zx, MT+PH))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1.2"/>`+"\n", ML, MT+PH, ML+PW, MT+PH))
	sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#334155">%s</text>`+"\n", ML+PW/2, H-12, html.EscapeString(xLabel)))

	n := len(points)
	if n > 0 {
		rowH := float64(PH) / float64(n)
		for i, p := range points {
			y := float64(MT) + float64(i)*rowH + rowH*0.5
			col := "#16a34a"
			if p.Mean < 0 {
				col = "#dc2626"
			}
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%.1f" text-anchor="end" font-family="sans-serif" font-size="10" fill="#1e293b">%s</text>`+"\n", ML-8, y+3, html.EscapeString(p.Label)))
			sb.WriteString(fmt.Sprintf(`<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="2"/>`+"\n", toX(p.Lo), y, toX(p.Hi), y, col))
			sb.WriteString(fmt.Sprintf(`<circle cx="%.1f" cy="%.1f" r="4" fill="%s"/>`+"\n", toX(p.Mean), y, col))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func ValidateSVGXML(xml string) bool {
	if len(xml) > 15360 || len(xml) < 64 {
		return false
	}
	return strings.Contains(xml, "<svg ") && strings.Contains(xml, "</svg>")
}
