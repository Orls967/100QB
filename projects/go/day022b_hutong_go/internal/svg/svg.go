package svg

import (
	"bytes"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
)

const (
	TargetSVGCount = 6555
	MaxSVGBytes    = 15360
)

var chartTypes = [6]string{
	"timeline",
	"lane_heatmap",
	"water_curve",
	"evac_ribbon",
	"burned_bars",
	"recovery_fan",
}

// GenerateSuite generates TargetSVGCount (6,555) distinct valid SVGs across 6 structural chart types,
// each <= 15,360 bytes, and returns (count, distinctTypes).
func GenerateSuite(outDir string, records []model.ScenarioRecord) (int, int) {
	svgDir := filepath.Join(outDir, "svgs")
	_ = os.MkdirAll(svgDir, 0o755)
	if len(records) == 0 {
		return 0, 0
	}

	var buf bytes.Buffer
	buf.Grow(4096)
	typeSeen := make(map[string]struct{}, 6)
	written := 0

	for i := 0; i < TargetSVGCount; i++ {
		rec := &records[(i*13)%len(records)]
		kind := chartTypes[i%6]
		typeSeen[kind] = struct{}{}
		buf.Reset()

		renderSVG(&buf, i, kind, rec)
		if buf.Len() > MaxSVGBytes {
			continue
		}
		name := fmt.Sprintf("hutong_%04d_%s_sc%05d.svg", i, kind, rec.ScenarioID)
		if err := os.WriteFile(filepath.Join(svgDir, name), buf.Bytes(), 0o644); err == nil {
			written++
		}
	}
	return written, len(typeSeen)
}

func renderSVGFrame(b *bytes.Buffer, idx int, kind string, r *model.ScenarioRecord) {
	fmt.Fprintf(b, `<svg xmlns="http://www.w3.org/2000/svg" width="440" height="260" viewBox="0 0 440 260">`)
	fmt.Fprintf(b, `<rect width="440" height="260" fill="#fbf9f4" stroke="#d8d2c5" stroke-width="1"/>`)
	fmt.Fprintf(b, `<line x1="24" y1="36" x2="416" y2="36" stroke="#e2ddd2" stroke-width="1"/>`)
	fmt.Fprintf(b, `<line x1="24" y1="220" x2="416" y2="220" stroke="#999284" stroke-width="1"/>`)
	fmt.Fprintf(b, `<line x1="24" y1="36" x2="24" y2="220" stroke="#999284" stroke-width="1"/>`)
	fmt.Fprintf(b, `<text x="24" y="24" font-family="monospace" font-size="11" fill="#222">Hutong %s #%d SC_%05d POL_%d CAP_%d</text>`,
		kind, idx, r.ScenarioID, r.PolicyID, r.CapacityID)
}

func renderSVG(b *bytes.Buffer, idx int, kind string, r *model.ScenarioRecord) {
	renderSVGFrame(b, idx, kind, r)

	switch kind {
	case "timeline":
		for g := 1; g <= 3; g++ {
			gy := 40 + g*45
			fmt.Fprintf(b, `<line x1="24" y1="%d" x2="416" y2="%d" stroke="#efeae0" stroke-dasharray="3,3"/>`, gy, gy)
		}
		b.WriteString(`<polyline fill="none" stroke="#b93822" stroke-width="2.2" points="`)
		for k := 0; k < 8+(idx%5); k++ {
			x := 30 + k*32
			y := 208 - int(r.TotalBuildingLossRatio*130.0+float64((k*17+idx)%42))
			if y < 44 {
				y = 44
			}
			fmt.Fprintf(b, `%d,%d `, x, y)
		}
		b.WriteString(`"/>`)
		fmt.Fprintf(b, `<text x="300" y="52" font-family="monospace" font-size="9" fill="#b93822">fire_spread</text>`)
	case "lane_heatmap":
		cols := 6 + (idx % 3)
		for row := 0; row < 4; row++ {
			for col := 0; col < cols; col++ {
				val := (r.PolicyID*7 + row*13 + col*11 + idx) % 100
				shade := 220 - val
				fmt.Fprintf(b, `<rect x="%d" y="%d" width="38" height="30" rx="2" fill="rgb(%d,%d,140)"/>`,
					32+col*42, 48+row*36, 238, shade)
			}
		}
		fmt.Fprintf(b, `<text x="310" y="210" font-family="monospace" font-size="9" fill="#444">lane_density</text>`)
	case "water_curve":
		h := 60 + int(r.WaterShortageRatio*115.0) + (idx % 16)
		fmt.Fprintf(b, `<path d="M30,210 Q145,%d 265,%d T405,%d" fill="none" stroke="#1f6b8f" stroke-width="3"/>`,
			210-h, 200-h/2, 185-h/3)
		fmt.Fprintf(b, `<circle cx="145" cy="%d" r="4" fill="#1f6b8f"/>`, 210-h/2)
		fmt.Fprintf(b, `<circle cx="265" cy="%d" r="4" fill="#1f6b8f"/>`, 200-h/2)
		fmt.Fprintf(b, `<text x="310" y="52" font-family="monospace" font-size="9" fill="#1f6b8f">hydrant_draw</text>`)
	case "evac_ribbon":
		w1 := 40 + int(r.TrappedResidentRatio*180.0) + (idx % 20)
		fmt.Fprintf(b, `<polygon points="30,72 %d,92 %d,168 30,188" fill="#2d7a4f" opacity="0.72"/>`, 160+w1%140, 170+w1%120)
		fmt.Fprintf(b, `<line x1="30" y1="130" x2="390" y2="130" stroke="#1d5234" stroke-dasharray="4,2"/>`)
		fmt.Fprintf(b, `<text x="310" y="52" font-family="monospace" font-size="9" fill="#2d7a4f">evac_corridor</text>`)
	case "burned_bars":
		for k := 0; k < 6+(idx%4); k++ {
			bh := 22 + ((int(r.BurnedOutBuildings) + k*23 + idx) % 135)
			fmt.Fprintf(b, `<rect x="%d" y="%d" width="28" height="%d" fill="#c95b1e"/>`,
				32+k*40, 218-bh, bh)
		}
		fmt.Fprintf(b, `<text x="310" y="52" font-family="monospace" font-size="9" fill="#c95b1e">burned_units</text>`)
	default: // recovery_fan
		cx, cy := 220, 130
		for k := 0; k < 5+(idx%4); k++ {
			rad := 18 + k*12 + (idx % 7)
			fmt.Fprintf(b, `<circle cx="%d" cy="%d" r="%d" fill="none" stroke="#6c4b8c" stroke-width="1.6"/>`,
				cx, cy, rad)
		}
		fmt.Fprintf(b, `<circle cx="%d" cy="%d" r="4" fill="#6c4b8c"/>`, cx, cy)
		fmt.Fprintf(b, `<text x="310" y="52" font-family="monospace" font-size="9" fill="#6c4b8c">recovery_fan</text>`)
	}

	fmt.Fprintf(b, `<text x="24" y="244" font-family="monospace" font-size="10" fill="#444">loss=%.4f delay=%.2f trap=%.4f res=%d/%d/%d</text>`,
		r.TotalBuildingLossRatio, r.DispatchDelayTicks, r.TrappedResidentRatio,
		r.BuildingLedgerResidual, r.WaterLedgerResidual, r.ResidentLedgerResidual)
	b.WriteString(`</svg>`)
}
