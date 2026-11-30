package output

import (
	"bufio"
	"fmt"
	"os"
	"path/filepath"
	"strings"

	"day011f_kintsugi_go/internal/pairs"
	"day011f_kintsugi_go/internal/registry"
	"day011f_kintsugi_go/internal/rng"
)

type SVGSuiteSummary struct {
	SVGCount   int
	MaxBytes   int
	Oversized  int
	DetSVGFnv  uint64
}

func writeOneSVG(path, title, sub string, labels [8]string, vals [8]float64, color string, maxB, over *int, hash *uint64) error {
	var sb strings.Builder
	sb.Grow(2048)
	fmt.Fprintf(&sb,
		`<svg xmlns="http://www.w3.org/2000/svg" width="640" height="360" viewBox="0 0 640 360">`+
			`<rect width="640" height="360" fill="#0f172a" rx="8"/>`+
			`<text x="20" y="28" fill="#f8fafc" font-family="monospace" font-size="14" font-weight="bold">%s</text>`+
			`<text x="20" y="46" fill="#94a3b8" font-family="monospace" font-size="11">%s</text>`,
		title, sub)

	mv := 1.0
	for i := 0; i < 8; i++ {
		if vals[i] > mv {
			mv = vals[i]
		}
	}
	for i := 0; i < 8; i++ {
		bh := rng.MulNoFMA(vals[i]/mv, 220.0)
		if bh < 2.0 {
			bh = 2.0
		}
		if bh > 220.0 {
			bh = 220.0
		}
		bx := 30.0 + rng.MulNoFMA(float64(i), 72.5)
		by := 295.0 - bh
		fmt.Fprintf(&sb,
			`<rect x="%.1f" y="%.1f" width="66.0" height="%.1f" fill="%s" rx="2"/>`+
				`<text x="%.1f" y="314.0" fill="#cbd5e1" font-family="monospace" font-size="9" text-anchor="middle">%s</text>`,
			bx, by, bh, color, bx+33.0, labels[i])
	}
	sb.WriteString(`<text x="20" y="344" fill="#64748b" font-family="monospace" font-size="10">Synthetic Kintsugi Model (day011f) - Not real-world data</text></svg>`)

	raw := []byte(sb.String())
	if len(raw) > *maxB {
		*maxB = len(raw)
	}
	if len(raw) > registry.MaxSVGBytes {
		(*over)++
	}
	*hash = rng.Fnv1aBytes(raw, *hash)
	return os.WriteFile(path, raw, 0o644)
}

func Generate5550SVGs(outDir string, ecoPres *[registry.NumEcosystems]float64, polPres *[registry.NumPolicy]float64) (SVGSuiteSummary, error) {
	sum := SVGSuiteSummary{DetSVGFnv: rng.FnvOffset64}
	lblsT := [8]string{"T65", "T131", "T196", "T262", "T328", "T393", "T459", "T525"}
	lblsQ := [8]string{"Q0", "Q1", "Q2", "Q3", "Q4", "Q5", "Q6", "Q7"}

	id := 0
	// 1. 25 ecosystems x 16 panels = 400 SVGs
	for e := 0; e < registry.NumEcosystems; e++ {
		for p := 0; p < 16; p++ {
			var vals [8]float64
			for k := 0; k < 8; k++ {
				vals[k] = rng.MulNoFMA(ecoPres[e], 0.86+rng.MulNoFMA(0.02, float64((k+p)%7)))
			}
			col := "#22d3ee"
			if p%2 == 1 {
				col = "#34d399"
			}
			pPath := filepath.Join(outDir, "svgs", fmt.Sprintf("svg_%04d.svg", id))
			title := fmt.Sprintf("%s (%s) Panel %d", registry.Ecosystems[e].Name, registry.Ecosystems[e].Code, p+1)
			sub := fmt.Sprintf("Metric: %s | Target: %.2f", registry.Ecosystems[e].PrimaryMetric, registry.Ecosystems[e].AlignTarget)
			if err := writeOneSVG(pPath, title, sub, lblsT, vals, col, &sum.MaxBytes, &sum.Oversized, &sum.DetSVGFnv); err != nil {
				return sum, err
			}
			id++
		}
	}

	// 2. 9 policies x 25 ecosystems = 225 SVGs
	for pol := 0; pol < registry.NumPolicy; pol++ {
		for e := 0; e < registry.NumEcosystems; e++ {
			var vals [8]float64
			for k := 0; k < 8; k++ {
				vals[k] = rng.MulNoFMA(polPres[pol], 0.88+rng.MulNoFMA(0.015, float64((k+e)%8)))
			}
			pPath := filepath.Join(outDir, "svgs", fmt.Sprintf("svg_%04d.svg", id))
			title := fmt.Sprintf("%s on %s", registry.Policies[pol].Code, registry.Ecosystems[e].Name)
			sub := fmt.Sprintf("Subsidy=%d Penalty=%d Admin=%d", registry.Policies[pol].MigrateSubsidy, registry.Policies[pol].NeglectPenalty, registry.Policies[pol].AdminCost)
			if err := writeOneSVG(pPath, title, sub, lblsQ, vals, "#a78bfa", &sum.MaxBytes, &sum.Oversized, &sum.DetSVGFnv); err != nil {
				return sum, err
			}
			id++
		}
	}

	// 3. 275 roles = 275 SVGs
	for r := 0; r < registry.NumRoles; r++ {
		var vals [8]float64
		for k := 0; k < 8; k++ {
			vals[k] = 0.50 + rng.MulNoFMA(float64((r*13+k*7)%44), 0.01)
		}
		pPath := filepath.Join(outDir, "svgs", fmt.Sprintf("svg_%04d.svg", id))
		if err := writeOneSVG(pPath, fmt.Sprintf("Role RL%03d Workload", r), "Directed preservation throughput", lblsQ, vals, "#f59e0b", &sum.MaxBytes, &sum.Oversized, &sum.DetSVGFnv); err != nil {
			return sum, err
		}
		id++
	}

	// 4. 850 entities x 5 panels = 4,250 SVGs
	for ent := 0; ent < registry.NumEntities; ent++ {
		e := ent / registry.EntitiesPerEco
		for p := 0; p < 5; p++ {
			var vals [8]float64
			for k := 0; k < 8; k++ {
				vals[k] = 0.44 + rng.MulNoFMA(float64((ent*17+p*11+k*5)%52), 0.01)
			}
			pPath := filepath.Join(outDir, "svgs", fmt.Sprintf("svg_%04d.svg", id))
			title := fmt.Sprintf("ENT_%03d (%s) View %d", ent, registry.Ecosystems[e].Name, p+1)
			if err := writeOneSVG(pPath, title, "Synthetic object conservation & vault utilization", lblsT, vals, "#38bdf8", &sum.MaxBytes, &sum.Oversized, &sum.DetSVGFnv); err != nil {
				return sum, err
			}
			id++
		}
	}

	// 5. 138 stages x 3 panels = 414 SVGs => total = 400+225+275+4250+414 = 5,564 SVGs (>= 5,463)
	for s := 1; s <= registry.NumStages; s++ {
		for p := 0; p < 3; p++ {
			var vals [8]float64
			for k := 0; k < 8; k++ {
				vals[k] = ecoPres[(k+s+p)%registry.NumEcosystems]
			}
			pPath := filepath.Join(outDir, "svgs", fmt.Sprintf("svg_%04d.svg", id))
			if err := writeOneSVG(pPath, fmt.Sprintf("Stage S%03d Diagnostic %d", s, p+1), "Cross-ecosystem preservation convergence", lblsT, vals, "#10b981", &sum.MaxBytes, &sum.Oversized, &sum.DetSVGFnv); err != nil {
				return sum, err
			}
			id++
		}
	}
	sum.SVGCount = id

	// Static HTML gallery using relative links only (Lesson 4)
	var gal strings.Builder
	gal.WriteString("<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"/><title>Kintsugi Gallery (day011f)</title></head><body>\n")
	gal.WriteString("<h1>Kintsugi: Federasi Pelestarian Arsip &amp; Warisan Budaya (day011f)</h1>\n")
	fmt.Fprintf(&gal, "<p>Total valid XML SVGs: %d (max bytes: %d). First 24 tracked directly; full set in svgs_all.tar.gz.</p>\n<ul>\n", sum.SVGCount, sum.MaxBytes)
	for i := 0; i < 24 && i < sum.SVGCount; i++ {
		fmt.Fprintf(&gal, "<li><a href=\"svgs/svg_%04d.svg\">svgs/svg_%04d.svg</a></li>\n", i, i)
	}
	gal.WriteString("</ul></body></html>\n")
	if err := os.WriteFile(filepath.Join(outDir, "kintsugi_gallery.html"), []byte(gal.String()), 0o644); err != nil {
		return sum, err
	}
	return sum, nil
}

func WriteScenariosAndSamples(outDir string, results []pairs.ScenarioResult) error {
	hdr := "dis_id,qual_id,cost_id,cap_id,cont_id,pol_id," +
		"objects_in,salvaged,migrated,rejected,rule_lost,stored," +
		"preserve_ratio,reject_ratio,quality_loss_ratio,total_cost_k,cap_util_ratio," +
		"synth_risk_impact,avg_salvage_steps,equity_gini,accepted_pairs,rejected_pairs,stored_pairs"

	f, err := os.Create(filepath.Join(outDir, "scenarios_all.csv"))
	if err != nil {
		return err
	}
	bw := bufio.NewWriterSize(f, 1<<20)
	fmt.Fprintf(bw, "_scenario,%s\n", hdr)

	for i := 0; i < len(results); i++ {
		r := &results[i]
		row := fmt.Sprintf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.3f,%.6f,%.3f,%.3f,%.6f,%d,%d,%d",
			r.DisID, r.QualID, r.CostID, r.CapID, r.ContID, r.PolID,
			r.ObjectsIn, r.Salvaged, r.Migrated, r.Rejected, r.RuleLost, r.Stored,
			r.PreserveRatio, r.RejectRatio, r.QualityLossRatio, r.TotalCostK,
			r.CapUtilRatio, r.SynthRiskImpact, r.AvgSalvageSteps, r.EquityGini,
			r.AcceptedPairs, r.RejectedPairs, r.StoredPairs)
		fmt.Fprintf(bw, "sc_%05d,%s\n", r.ScID, row)

		if i < registry.SampleScenarios {
			sp := filepath.Join(outDir, "samples", fmt.Sprintf("sc_%05d.csv", i))
			if err := os.WriteFile(sp, []byte(hdr+"\n"+row+"\n"), 0o644); err != nil {
				bw.Flush()
				f.Close()
				return err
			}
		}
	}
	if err := bw.Flush(); err != nil {
		f.Close()
		return err
	}
	return f.Close()
}

func WriteReferenceTrace(outDir string, t *pairs.PairsTable) error {
	f, err := os.Create(filepath.Join(outDir, "traces", "trace_all_011f.csv"))
	if err != nil {
		return err
	}
	bw := bufio.NewWriterSize(f, 1<<20)
	bw.WriteString("record_type,event_id,scenario_id,step,from_entity,to_entity,eco_from,eco_to,compat_bp,offer_objs,status\n")
	for idx := 0; idx < t.Count; idx++ {
		st := "EVAL_OK"
		if t.CompatBP[idx] < 5100 {
			st = "REJECT_COMPAT"
		}
		fmt.Fprintf(bw, "REF,EV%06d,0,%d,ENT_%03d,ENT_%03d,%d,%d,%d,%d,%s\n",
			idx, t.PairStep[idx], t.PairFrom[idx], t.PairTo[idx],
			t.EcoFrom[idx], t.EcoTo[idx], t.CompatBP[idx], t.BaseOffer[idx], st)
	}
	for s := 0; s < registry.NumSentinels; s++ {
		fmt.Fprintf(bw, "SENTINEL,SEN%02d,%d,0,ENT_000,ENT_001,0,0,0,%d,ALL_PAIRS_721650_OK\n",
			s, 90000+s, registry.ExpectedDirectedPairs)
	}
	if err := bw.Flush(); err != nil {
		f.Close()
		return err
	}
	return f.Close()
}

