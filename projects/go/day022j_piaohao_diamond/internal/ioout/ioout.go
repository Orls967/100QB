package ioout

import (
	"bufio"
	"compress/gzip"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"piaohao/internal/branches"
	"piaohao/internal/eval"
	"piaohao/internal/grid"
	"piaohao/internal/rng"
	"time"
)

func WriteResultsJSON(outDir string, rep eval.ResultsReport) error {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return err
	}
	b, err := json.MarshalIndent(rep, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(filepath.Join(outDir, "results.json"), b, 0o644)
}

func writeGZ(path string, fn func(*bufio.Writer)) (int64, error) {
	f, err := os.Create(path)
	if err != nil {
		return 0, err
	}
	gw := gzip.NewWriter(f)
	gw.Header.ModTime = time.Unix(0, 0).UTC()
	gw.Header.OS = 255
	bw := bufio.NewWriterSize(gw, 1<<20)
	fn(bw)
	if err := bw.Flush(); err != nil {
		_ = gw.Close()
		_ = f.Close()
		return 0, err
	}
	if err := gw.Close(); err != nil {
		_ = f.Close()
		return 0, err
	}
	if err := f.Close(); err != nil {
		return 0, err
	}
	st, err := os.Stat(path)
	if err != nil {
		return 0, err
	}
	return st.Size(), nil
}

func WriteGridAndConfigs(outDir string, results []grid.CellResult) (int64, int64, error) {
	if err := os.MkdirAll(outDir, 0o755); err != nil {
		return 0, 0, err
	}
	gBytes, err := writeGZ(filepath.Join(outDir, "grid.csv.gz"), func(bw *bufio.Writer) {
		_, _ = bw.WriteString("cell_id,N,c1,R,L,cap_w,regime,n_strict_counts_min,n_strict_counts_max,frac_cfg_uniq_norun,frac_cfg_uniq_run,frac_cfg_multi,frac_cfg_none_strict,frac_cfg_fullrun_strict,mixed_roots_total,v0_pi05,v1_pi05,sunspot_pi05,s_star_pi05,v0_pi20,v1_pi20,sunspot_pi20,s_star_pi20,v0_pi50,v1_pi50,sunspot_pi50,s_star_pi50\n")
		for _, r := range results {
			line := fmt.Sprintf("%s,%d,%s,%s,%s,%d,%s,%d,%d,%s,%s,%s,%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
				r.Spec.ID, r.Spec.C.N,
				rng.FormatFloatDet(r.Spec.C.C1), rng.FormatFloatDet(r.Spec.C.R), rng.FormatFloatDet(r.Spec.C.L),
				r.CapW, branches.BranchNames[r.Regime], r.NStrictMin, r.NStrictMax,
				rng.FormatFloatDet(r.FracUniqNoRun), rng.FormatFloatDet(r.FracUniqRun),
				rng.FormatFloatDet(r.FracMulti), rng.FormatFloatDet(r.FracNoneStrict),
				rng.FormatFloatDet(r.FracFullRunStrict), r.MixedRootsTotal,
				rng.FormatFloatDet(r.Sunspots[0].V0), rng.FormatFloatDet(r.Sunspots[0].V1), branches.BranchNames[r.Sunspots[0].Branch], rng.FormatFloatDet(r.Sunspots[0].SStar),
				rng.FormatFloatDet(r.Sunspots[2].V0), rng.FormatFloatDet(r.Sunspots[2].V1), branches.BranchNames[r.Sunspots[2].Branch], rng.FormatFloatDet(r.Sunspots[2].SStar),
				rng.FormatFloatDet(r.Sunspots[5].V0), rng.FormatFloatDet(r.Sunspots[5].V1), branches.BranchNames[r.Sunspots[5].Branch], rng.FormatFloatDet(r.Sunspots[5].SStar),
			)
			_, _ = bw.WriteString(line)
		}
	})
	if err != nil {
		return 0, 0, err
	}
	cBytes, err := writeGZ(filepath.Join(outDir, "configs.csv.gz"), func(bw *bufio.Writer) {
		_, _ = bw.WriteString("cfg_id,cell_id,N,ne,np,cap_w,eq_class,strict_counts,mixed_branch,mixed_roots\n")
		for _, r := range results {
			for _, cfg := range r.Configs {
				line := fmt.Sprintf("%s,%s,%d,%d,%d,%d,%s,%s,%s,%d\n",
					cfg.CfgID, cfg.CellID, cfg.N, cfg.NE, cfg.NP, cfg.CapW,
					branches.BranchNames[cfg.EqClass], cfg.StrictStr,
					branches.BranchNames[cfg.MixedBranch], cfg.MixedRoots,
				)
				_, _ = bw.WriteString(line)
			}
		}
	})
	return gBytes, cBytes, err
}
