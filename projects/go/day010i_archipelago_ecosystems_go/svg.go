package main

import (
	"fmt"
	"strings"
)

func EscapeXML(s string) string {
	var b strings.Builder
	b.Grow(len(s))
	for i := 0; i < len(s); i++ {
		switch s[i] {
		case '&':
			b.WriteString("&amp;")
		case '<':
			b.WriteString("&lt;")
		case '>':
			b.WriteString("&gt;")
		case '"':
			b.WriteString("&quot;")
		default:
			b.WriteByte(s[i])
		}
	}
	return b.String()
}

func ValidateSVGXML(s string) bool {
	return strings.HasPrefix(s, "<?xml") &&
		strings.Contains(s, "<svg ") &&
		strings.Contains(s, "</svg>") &&
		len(s) <= 15360
}

var svgPalette = []string{"#0b6e4f", "#2a9d8f", "#264653", "#e76f51", "#f4a261"}

func RenderBarSVG(title, subtitle string, labels []string, valsFp []int64, unit string) string {
	w, h := 640, 320
	padL, padR, padT, padB := 64, 24, 52, 48
	plotW := w - padL - padR
	plotH := h - padT - padB
	maxV := int64(FpScale)
	for _, v := range valsFp {
		if v > maxV {
			maxV = v
		}
	}
	if maxV <= 0 {
		maxV = FpScale
	}
	var sb strings.Builder
	sb.Grow(2048)
	sb.WriteString(`<?xml version="1.0" encoding="UTF-8"?>` + "\n")
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", w, h, w, h))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#f8fafc"/>`+"\n", w, h))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", EscapeXML(title)))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">%s (%s)</text>`+"\n", EscapeXML(subtitle), EscapeXML(unit)))
	sb.WriteString(fmt.Sprintf(`<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#334155" stroke-width="1"/>`+"\n", padL, padT+plotH, padL+plotW, padT+plotH))

	n := len(labels)
	if n > 0 {
		slot := plotW / n
		barW := slot * 65 / 100
		if barW < 8 {
			barW = 8
		}
		for i, lbl := range labels {
			v := Max64(0, valsFp[i])
			bh := int(FpMulDiv(v, int64(plotH), maxV))
			if bh > plotH {
				bh = plotH
			}
			x := padL + i*slot + (slot-barW)/2
			y := padT + plotH - bh
			col := svgPalette[i%len(svgPalette)]
			sb.WriteString(fmt.Sprintf(`<rect x="%d" y="%d" width="%d" height="%d" fill="%s"/>`+"\n", x, y, barW, bh, col))
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="10" text-anchor="middle" fill="#1e293b">%s</text>`+"\n", x+barW/2, padT+plotH+16, EscapeXML(lbl)))
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="9" text-anchor="middle" fill="#334155">%s</text>`+"\n", x+barW/2, Max64(int64(padT+10), int64(y-4)), FmtFp2(v)))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderSeriesSVG(title, subtitle string, series [][]int64, names []string) string {
	w, h := 640, 320
	padL, padR, padT, padB := 64, 24, 52, 42
	plotW := w - padL - padR
	plotH := h - padT - padB
	maxV := int64(FpScale)
	for _, s := range series {
		for _, v := range s {
			if v > maxV {
				maxV = v
			}
		}
	}
	var sb strings.Builder
	sb.Grow(3072)
	sb.WriteString(`<?xml version="1.0" encoding="UTF-8"?>` + "\n")
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", w, h, w, h))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#f8fafc"/>`+"\n", w, h))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", EscapeXML(title)))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">%s</text>`+"\n", EscapeXML(subtitle)))
	sb.WriteString(fmt.Sprintf(`<rect x="%d" y="%d" width="%d" height="%d" fill="#ffffff" stroke="#cbd5e1"/>`+"\n", padL, padT, plotW, plotH))

	for si, s := range series {
		if len(s) < 2 {
			continue
		}
		col := svgPalette[si%len(svgPalette)]
		sb.WriteString(fmt.Sprintf(`<polyline fill="none" stroke="%s" stroke-width="2" points="`, col))
		for i, v := range s {
			x := padL + (i*plotW)/(len(s)-1)
			y := padT + plotH - int(FpMulDiv(Clamp64(v, 0, maxV), int64(plotH), maxV))
			if i > 0 {
				sb.WriteByte(' ')
			}
			sb.WriteString(fmt.Sprintf("%d,%d", x, y))
		}
		sb.WriteString(`"/>` + "\n")
		if si < len(names) {
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="10" fill="%s">%s</text>`+"\n", padL+10+si*120, h-14, col, EscapeXML(names[si])))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderHeatmapSVG(title, subtitle string, rowLabels, colLabels []string, grid [][]int64, minV, maxV int64) string {
	w, h := 640, 360
	padL, padT := 88, 60
	cellW, cellH := 92, 46
	if len(colLabels) > 0 {
		cellW = (w - padL - 24) / len(colLabels)
	}
	if len(rowLabels) > 0 {
		cellH = (h - padT - 36) / len(rowLabels)
	}
	var sb strings.Builder
	sb.Grow(3072)
	sb.WriteString(`<?xml version="1.0" encoding="UTF-8"?>` + "\n")
	sb.WriteString(fmt.Sprintf(`<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">`+"\n", w, h, w, h))
	sb.WriteString(fmt.Sprintf(`<rect width="%d" height="%d" fill="#f8fafc"/>`+"\n", w, h))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">%s</text>`+"\n", EscapeXML(title)))
	sb.WriteString(fmt.Sprintf(`<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">%s</text>`+"\n", EscapeXML(subtitle)))

	span := Max64(1, maxV-minV)
	for c, cl := range colLabels {
		sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="10" text-anchor="middle" fill="#1e293b">%s</text>`+"\n", padL+c*cellW+cellW/2, padT-6, EscapeXML(cl)))
	}
	for r, rl := range rowLabels {
		sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="10" text-anchor="end" fill="#1e293b">%s</text>`+"\n", padL-8, padT+r*cellH+cellH/2+4, EscapeXML(rl)))
		for c := range colLabels {
			v := grid[r][c]
			t := Clamp64(FpMulDiv(v-minV, 255, span), 0, 255)
			red := 230 - int(t)*170/255
			grn := 90 + int(t)*120/255
			blu := 90 + int(t)*40/255
			x := padL + c*cellW
			y := padT + r*cellH
			sb.WriteString(fmt.Sprintf(`<rect x="%d" y="%d" width="%d" height="%d" fill="rgb(%d,%d,%d)" stroke="#ffffff"/>`+"\n", x, y, cellW, cellH, red, grn, blu))
			sb.WriteString(fmt.Sprintf(`<text x="%d" y="%d" font-family="monospace" font-size="10" text-anchor="middle" fill="#0f172a">%s</text>`+"\n", x+cellW/2, y+cellH/2+4, FmtFp2(v)))
		}
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}
