package main

import (
	"encoding/xml"
	"fmt"
	"math"
	"strings"
)

func ValidateSVGXML(s string) error {
	if len(s) > 30720 {
		return fmt.Errorf("oversize_%d", len(s))
	}
	dec := xml.NewDecoder(strings.NewReader(s))
	for {
		_, err := dec.Token()
		if err != nil {
			if err.Error() == "EOF" {
				break
			}
			return err
		}
	}
	return nil
}

type XYSeries struct {
	Name  string
	Color string
	Vals  []float64
}

func RenderXY(title, subtitle, xLabel, yLabel string, series []XYSeries, refY *float64) string {
	const (
		w, h   = 720.0, 380.0
		ml, mr = 58.0, 18.0
		mt, mb = 50.0, 52.0
		pw     = w - ml - mr
		ph     = h - mt - mb
	)
	yMin, yMax := math.Inf(1), math.Inf(-1)
	for _, sr := range series {
		for _, v := range sr.Vals {
			if v < yMin {
				yMin = v
			}
			if v > yMax {
				yMax = v
			}
		}
	}
	if refY != nil {
		if *refY < yMin {
			yMin = *refY
		}
		if *refY > yMax {
			yMax = *refY
		}
	}
	if math.IsInf(yMin, 0) || math.IsInf(yMax, 0) {
		yMin, yMax = 0, 1
	}
	if math.Abs(yMax-yMin) < 1e-9 {
		yMin -= 1.0
		yMax += 1.0
	}
	pad := 0.06 * (yMax - yMin)
	yMin -= pad
	yMax += pad

	var sb strings.Builder
	sb.Grow(4096)
	sb.WriteString(fmt.Sprintf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", int(w), int(h), int(w), int(h)))
	sb.WriteString("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n")
	sb.WriteString(fmt.Sprintf("<text x=\"%d\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">%s</text>\n", int(ml), EscapeXML(title)))
	sb.WriteString(fmt.Sprintf("<text x=\"%d\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">%s</text>\n", int(ml), EscapeXML(subtitle)))
	sb.WriteString(fmt.Sprintf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#f8fafc\" stroke=\"#cbd5e1\"/>\n", ml, mt, pw, ph))

	for k := 0; k <= 4; k++ {
		frac := float64(k) / 4.0
		gy := mt + ph*(1.0-frac)
		gv := yMin + frac*(yMax-yMin)
		sb.WriteString(fmt.Sprintf("<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#e2e8f0\" stroke-width=\"1\"/>\n", ml, gy, ml+pw, gy))
		sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#475569\">%.1f</text>\n", ml-5.0, gy+3.0, gv))
	}

	if refY != nil {
		py := mt + ph*(1.0-(*refY-yMin)/(yMax-yMin))
		sb.WriteString(fmt.Sprintf("<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#dc2626\" stroke-width=\"1.2\" stroke-dasharray=\"5,4\"/>\n", ml, py, ml+pw, py))
	}

	for si, sr := range series {
		if len(sr.Vals) == 0 {
			continue
		}
		var d strings.Builder
		denom := float64(len(sr.Vals) - 1)
		if denom < 1 {
			denom = 1
		}
		for i, v := range sr.Vals {
			px := ml + pw*(float64(i)/denom)
			py := mt + ph*(1.0-(v-yMin)/(yMax-yMin))
			if i == 0 {
				d.WriteString(fmt.Sprintf("M%.1f,%.1f", px, py))
			} else {
				d.WriteString(fmt.Sprintf(" L%.1f,%.1f", px, py))
			}
		}
		sb.WriteString(fmt.Sprintf("<path d=\"%s\" fill=\"none\" stroke=\"%s\" stroke-width=\"1.8\"/>\n", d.String(), sr.Color))
		lx := ml + 12.0 + float64(si)*155.0
		ly := h - 12.0
		sb.WriteString(fmt.Sprintf("<rect x=\"%.1f\" y=\"%.1f\" width=\"10\" height=\"3\" fill=\"%s\"/><text x=\"%.1f\" y=\"%.1f\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#1e293b\">%s</text>\n", lx, ly-5.0, sr.Color, lx+14.0, ly-1.5, EscapeXML(sr.Name)))
	}

	sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">%s</text>\n", ml+pw*0.5, mt+ph+22.0, EscapeXML(xLabel)))
	sb.WriteString(fmt.Sprintf("<text x=\"15\" y=\"%.1f\" transform=\"rotate(-90 15 %.1f)\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">%s</text>\n", mt+ph*0.5, mt+ph*0.5, EscapeXML(yLabel)))
	sb.WriteString("</svg>\n")
	return sb.String()
}

type BarItem struct {
	Label string
	Val   float64
	Color string
}

func RenderBars(title, subtitle, yLabel string, items []BarItem) string {
	const (
		w, h   = 680.0, 360.0
		ml, mr = 62.0, 20.0
		mt, mb = 52.0, 58.0
		pw     = w - ml - mr
		ph     = h - mt - mb
	)
	yMax := 1e-9
	for _, it := range items {
		if it.Val > yMax {
			yMax = it.Val
		}
	}
	yMax *= 1.12

	var sb strings.Builder
	sb.Grow(2400)
	sb.WriteString(fmt.Sprintf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", int(w), int(h), int(w), int(h)))
	sb.WriteString("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n")
	sb.WriteString(fmt.Sprintf("<text x=\"%d\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">%s</text>\n", int(ml), EscapeXML(title)))
	sb.WriteString(fmt.Sprintf("<text x=\"%d\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">%s</text>\n", int(ml), EscapeXML(subtitle)))
	sb.WriteString(fmt.Sprintf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#f8fafc\" stroke=\"#cbd5e1\"/>\n", ml, mt, pw, ph))

	slot := pw / float64(len(items))
	bw := slot * 0.62
	for i, it := range items {
		v := it.Val
		if v < 0 {
			v = 0
		}
		bh := (v / yMax) * ph
		bx := ml + float64(i)*slot + (slot-bw)*0.5
		by := mt + ph - bh
		sb.WriteString(fmt.Sprintf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"%s\" rx=\"2\"/>\n", bx, by, bw, bh, it.Color))
		ty := by - 4.0
		if ty < mt+10.0 {
			ty = mt + 10.0
		}
		sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#0f172a\">%.1f</text>\n", bx+bw*0.5, ty, it.Val))
		sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">%s</text>\n", bx+bw*0.5, mt+ph+16.0, EscapeXML(it.Label)))
	}
	sb.WriteString(fmt.Sprintf("<text x=\"16\" y=\"%.1f\" transform=\"rotate(-90 16 %.1f)\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">%s</text>\n", mt+ph*0.5, mt+ph*0.5, EscapeXML(yLabel)))
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderHeatmap(title, subtitle string, rowLabels, colLabels []string, matrix [][]float64, highIsGood bool) string {
	const (
		w, h   = 680.0, 380.0
		ml, mr = 92.0, 24.0
		mt, mb = 54.0, 52.0
		pw     = w - ml - mr
		ph     = h - mt - mb
	)
	vmin, vmax := math.Inf(1), math.Inf(-1)
	for _, row := range matrix {
		for _, v := range row {
			if v < vmin {
				vmin = v
			}
			if v > vmax {
				vmax = v
			}
		}
	}
	if math.Abs(vmax-vmin) < 1e-12 {
		vmax = vmin + 1.0
	}
	cw := pw / float64(len(colLabels))
	ch := ph / float64(len(rowLabels))

	var sb strings.Builder
	sb.Grow(3200)
	sb.WriteString(fmt.Sprintf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", int(w), int(h), int(w), int(h)))
	sb.WriteString("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n")
	sb.WriteString(fmt.Sprintf("<text x=\"20\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">%s</text>\n", EscapeXML(title)))
	sb.WriteString(fmt.Sprintf("<text x=\"20\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">%s</text>\n", EscapeXML(subtitle)))

	for ri, rlbl := range rowLabels {
		y := mt + float64(ri)*ch
		sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#1e293b\">%s</text>\n", ml-6.0, y+ch*0.55, EscapeXML(rlbl)))
		for ci := range colLabels {
			v := matrix[ri][ci]
			t := (v - vmin) / (vmax - vmin)
			if t < 0 {
				t = 0
			}
			if t > 1 {
				t = 1
			}
			frac := t
			if highIsGood {
				frac = 1.0 - t
			}
			r := int(34.0 + 205.0*frac)
			g := int(180.0 - 110.0*frac)
			b := int(110.0 - 65.0*frac)
			x := ml + float64(ci)*cw
			sb.WriteString(fmt.Sprintf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"rgb(%d,%d,%d)\" stroke=\"#ffffff\"/>\n", x, y, cw, ch, r, g, b))
			tc := "#0f172a"
			if frac > 0.58 {
				tc = "#ffffff"
			}
			sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"%s\">%.1f</text>\n", x+cw*0.5, y+ch*0.55, tc, v))
		}
	}
	for ci, clbl := range colLabels {
		x := ml + float64(ci)*cw + cw*0.5
		sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#1e293b\">%s</text>\n", x, mt+ph+18.0, EscapeXML(clbl)))
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}

func RenderOrbitSchematic(title, subtitle string, archIdx, incIdx, layoutIdx int, siteSvc [NSites]float64) string {
	const w, h = 720.0, 380.0
	cx, cy := 220.0, 200.0
	arch := Constellations[archIdx]
	inc := Inclinations[incIdx].IncDeg
	layout := GroundLayouts[layoutIdx]

	var sb strings.Builder
	sb.Grow(3600)
	sb.WriteString(fmt.Sprintf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", int(w), int(h), int(w), int(h)))
	sb.WriteString("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n")
	sb.WriteString(fmt.Sprintf("<text x=\"20\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">%s</text>\n", EscapeXML(title)))
	sb.WriteString(fmt.Sprintf("<text x=\"20\" y=\"40\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">%s</text>\n", EscapeXML(subtitle)))

	// Orbital planes
	rx := 135.0
	ry := 55.0 + 75.0*math.Sin(inc*DegToRad)
	for pl := 0; pl < arch.Planes; pl++ {
		ang := 180.0 * float64(pl) / float64(arch.Planes)
		sb.WriteString(fmt.Sprintf("<ellipse cx=\"%.1f\" cy=\"%.1f\" rx=\"%.1f\" ry=\"%.1f\" transform=\"rotate(%.1f %.1f %.1f)\" fill=\"none\" stroke=\"#94a3b8\" stroke-width=\"1\" stroke-dasharray=\"4,3\"/>\n", cx, cy, rx, ry, ang, cx, cy))
	}
	// Spherical Earth disc
	sb.WriteString(fmt.Sprintf("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"76\" fill=\"#dbeafe\" stroke=\"#0284c7\" stroke-width=\"2\"/>\n", cx, cy))
	sb.WriteString(fmt.Sprintf("<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#0369a1\">Kepulauan Sagara</text>\n", cx, cy+4.0))

	// Site summary panel on right
	for k := 0; k < NSites; k++ {
		by := 74.0 + float64(k)*56.0
		pct := siteSvc[k]
		bw := 210.0 * (pct / 100.0)
		col := "#0d9488"
		if pct < 75.0 {
			col = "#dc2626"
		} else if pct < 92.0 {
			col = "#f59e0b"
		}
		sb.WriteString(fmt.Sprintf("<rect x=\"415\" y=\"%.1f\" width=\"280\" height=\"44\" fill=\"#f8fafc\" stroke=\"#cbd5e1\" rx=\"5\"/>\n", by))
		sb.WriteString(fmt.Sprintf("<text x=\"424\" y=\"%.1f\" font-family=\"sans-serif\" font-size=\"10\" font-weight=\"bold\" fill=\"#0f172a\">%s (%.1f, %.1f)</text>\n", by+16.0, EscapeXML(layout.Sites[k].Name), layout.Sites[k].LatDeg, layout.Sites[k].LonDeg))
		sb.WriteString(fmt.Sprintf("<rect x=\"424\" y=\"%.1f\" width=\"210\" height=\"10\" fill=\"#e2e8f0\" rx=\"2\"/>\n", by+24.0))
		sb.WriteString(fmt.Sprintf("<rect x=\"424\" y=\"%.1f\" width=\"%.1f\" height=\"10\" fill=\"%s\" rx=\"2\"/>\n", by+24.0, bw, col))
		sb.WriteString(fmt.Sprintf("<text x=\"642\" y=\"%.1f\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#0f172a\">%.1f%%</text>\n", by+33.0, pct))
	}
	sb.WriteString("</svg>\n")
	return sb.String()
}
