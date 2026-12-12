package ioout

import (
	"bufio"
	"compress/gzip"
	"day024c_hanok_psa/internal/convergence"
	"day024c_hanok_psa/internal/eval"
	"day024c_hanok_psa/internal/grid"
	"day024c_hanok_psa/internal/rng"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"time"
)

// RuntimeInfo records hardware, Go version, per-layer timings, peak memory, and loop allocations.
type RuntimeInfo struct {
	ElapsedSec  float64 `json:"elapsed_sec"`
	LayerASec   float64 `json:"layer_a_sec"`
	LayerBSec   float64 `json:"layer_b_sec"`
	LayerCSec   float64 `json:"layer_c_sec"`
	AnchorsSec  float64 `json:"anchors_sec"`
	PeakRSSMB   float64 `json:"peak_rss_mb"`
	GoVersion   string  `json:"go_version"`
	Arch        string  `json:"arch"`
	Workers     int     `json:"workers"`
	LoopAllocs  uint64  `json:"loop_allocs"`
	ParityHash  string  `json:"parity_hash_1_2_4_8"`
}

// ArchiveInfo records tracked archive filenames and sizes.
type ArchiveInfo struct {
	PSASummaryBytes  int64 `json:"psa_summary_bytes"`
	PSASampleBytes   int64 `json:"psa_sample_bytes"`
	OASBytes         int64 `json:"oas_bytes"`
	ConvergenceBytes int64 `json:"convergence_bytes"`
}

// ResultsDoc matches the complete QNT-09/QNT-15/QNT-17 results.json schema.
type ResultsDoc struct {
	Project                  string                    `json:"project"`
	Seed                     uint64                    `json:"seed"`
	Workers                  int                       `json:"workers"`
	TestsCount               int                       `json:"tests_count"`
	RunCompletedWithoutErr   bool                      `json:"run_completed_without_errors"`
	SpecSHA256               string                    `json:"spec_sha256"`
	GridChecksumFNV1A        string                    `json:"grid_checksum_fnv1a"`
	LayerADigest             string                    `json:"layer_a_digest"`
	LayerBDigest             string                    `json:"layer_b_digest"`
	LayerCDigest             string                    `json:"layer_c_digest"`
	CellsLayerA              int                       `json:"cells_layer_a"`
	SeriesLayerA             int                       `json:"series_layer_a"`
	CellsLayerB              int                       `json:"cells_layer_b"`
	CellsLayerC              int                       `json:"cells_layer_c"`
	SizeMultipleVsLargestSim int                       `json:"size_multiple_vs_largest_sim"`
	Archives                 ArchiveInfo               `json:"archives"`
	UniqueSection            eval.UniqueSectionSummary `json:"unique_section"`
	Anchors                  []eval.AnchorResult       `json:"anchors"`
	Hypotheses               []eval.HypothesisResult   `json:"hypotheses"`
	CriteriaSummary          eval.CriteriaSummary      `json:"criteria_summary"`
	Criteria                 []eval.CriterionResult    `json:"criteria"`
	Runtime                  RuntimeInfo               `json:"runtime"`
	VacuousFlags             []eval.VacuousFlag        `json:"vacuous_flags"`
	LogicLinesTotal          int                       `json:"logic_lines_total"`
	LogicLinesCatalog        int                       `json:"logic_lines_catalog"`
	LogicLinesNonCatalog     int                       `json:"logic_lines_non_catalog"`
	TheoryItemsTotal         int                       `json:"theory_items_total"`
	TheoryItemsUnique        int                       `json:"theory_items_unique"`
	DataSource               string                    `json:"data_source"`
}

func openDeterministicGZ(path string) (*os.File, *gzip.Writer, *bufio.Writer, error) {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return nil, nil, nil, err
	}
	f, err := os.Create(path)
	if err != nil {
		return nil, nil, nil, err
	}
	gz := gzip.NewWriter(f)
	gz.ModTime = time.Unix(0, 0)
	bw := bufio.NewWriterSize(gz, 64*1024)
	return f, gz, bw, nil
}

func closeDeterministicGZ(f *os.File, gz *gzip.Writer, bw *bufio.Writer) (int64, error) {
	if err := bw.Flush(); err != nil {
		_ = gz.Close()
		_ = f.Close()
		return 0, err
	}
	if err := gz.Close(); err != nil {
		_ = f.Close()
		return 0, err
	}
	st, err := f.Stat()
	sz := int64(0)
	if err == nil {
		sz = st.Size()
	}
	if err := f.Close(); err != nil {
		return 0, err
	}
	return sz, nil
}

// WritePSASummaryGZ writes deterministic gzip CSV of Layer A (term, age, PSA, group) aggregates.
func WritePSASummaryGZ(path string, summary []grid.SummaryBucket) (int64, error) {
	f, gz, bw, err := openDeterministicGZ(path)
	if err != nil {
		return 0, err
	}
	_, _ = bw.WriteString("term,age,psa,group,count,price_mean,price_min,price_max,wal_mean,wal_min,wal_max,mod_dur_mean,mod_dur_min,mod_dur_max,eff_conv_mean,eff_conv_min,eff_conv_max\n")
	for _, b := range summary {
		cf := float64(b.Count)
		fmt.Fprintf(bw, "%d,%d,%d,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
			b.Term, b.Age, b.PSA, b.Group, b.Count,
			rng.FormatFloat(b.SumPrice/cf), rng.FormatFloat(b.MinPrice), rng.FormatFloat(b.MaxPrice),
			rng.FormatFloat(b.SumWAL/cf), rng.FormatFloat(b.MinWAL), rng.FormatFloat(b.MaxWAL),
			rng.FormatFloat(b.SumModDur/cf), rng.FormatFloat(b.MinModDur), rng.FormatFloat(b.MaxModDur),
			rng.FormatFloat(b.SumEffConv/cf), rng.FormatFloat(b.MinEffConv), rng.FormatFloat(b.MaxEffConv),
		)
	}
	return closeDeterministicGZ(f, gz, bw)
}

// WritePSASampleGZ writes deterministic gzip CSV of every 243rd Layer A cell (20,000 rows in full).
func WritePSASampleGZ(path string, samples []grid.SampleRow) (int64, error) {
	f, gz, bw, err := openDeterministicGZ(path)
	if err != nil {
		return 0, err
	}
	_, _ = bw.WriteString("cell_id,c_bp,term,y_bp,age,s_bp,psa,group,price,wal,mac_dur,mod_dur,eff_conv,yield_rt,principal_sum,min_balance\n")
	for _, s := range samples {
		fmt.Fprintf(bw, "%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
			s.CellID, s.CBP, s.Term, s.YBP, s.Age, s.SBP, s.PSA, s.Group,
			rng.FormatFloat(s.Price), rng.FormatFloat(s.WAL), rng.FormatFloat(s.MacDur),
			rng.FormatFloat(s.ModDur), rng.FormatFloat(s.EffConv), rng.FormatFloat(s.YieldRT),
			rng.FormatFloat(s.PrincipalSum), rng.FormatFloat(s.MinBalance),
		)
	}
	return closeDeterministicGZ(f, gz, bw)
}

// WriteOASGZ writes deterministic gzip CSV of all 810 Layer B OAS/Hull–White cells.
func WriteOASGZ(path string, cells []grid.LayerBCellResult) (int64, error) {
	f, gz, bw, err := openDeterministicGZ(path)
	if err != nil {
		return 0, err
	}
	_, _ = bw.WriteString("cell_id,c_bp,L_bp,sigma,a,model,price_pt,price_io,price_po,oas_rt,z_spread,option_cost,se_spread,eff_dur_pt,eff_conv_pt,eff_dur_io,eff_dur_po,incentive,m0_rate\n")
	for _, c := range cells {
		fmt.Fprintf(bw, "%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
			c.Spec.ID, c.Spec.CBP, c.Spec.LBP,
			rng.FormatFloat(c.Spec.Sigma), rng.FormatFloat(c.Spec.A), string(c.Spec.Model),
			rng.FormatFloat(c.PricePT), rng.FormatFloat(c.PriceIO), rng.FormatFloat(c.PricePO),
			rng.FormatFloat(c.OASRT), rng.FormatFloat(c.ZSpread), rng.FormatFloat(c.OptionCost),
			rng.FormatFloat(c.SESpread), rng.FormatFloat(c.EffDurPT), rng.FormatFloat(c.EffConvPT),
			rng.FormatFloat(c.EffDurIO), rng.FormatFloat(c.EffDurPO),
			rng.FormatFloat(c.Incentive), rng.FormatFloat(c.M0Rate),
		)
	}
	return closeDeterministicGZ(f, gz, bw)
}

// WriteConvergenceGZ writes deterministic gzip CSV of Layer C (12 x 3 x 16 = 576 rows).
func WriteConvergenceGZ(path string, cells []convergence.CellResult) (int64, error) {
	f, gz, bw, err := openDeterministicGZ(path)
	if err != nil {
		return 0, err
	}
	_, _ = bw.WriteString("cell_id,L_bp,a,sigma,n_paths,stream,price_pt,sd_n,slope\n")
	for _, c := range cells {
		for _, rec := range c.Records {
			if rec.NPaths == 0 {
				continue
			}
			sdVal := c.SD[0]
			if rec.NPaths == convergence.Sizes[1] || rec.NPaths == 64 {
				sdVal = c.SD[1]
			} else if rec.NPaths == convergence.Sizes[2] || rec.NPaths == 128 {
				sdVal = c.SD[2]
			}
			fmt.Fprintf(bw, "%s,%d,%s,%s,%d,%d,%s,%s,%s\n",
				rec.CellID, c.Spec.LBP, rng.FormatFloat(c.Spec.A), rng.FormatFloat(c.Spec.Sigma),
				rec.NPaths, rec.Stream, rng.FormatFloat(rec.Price), rng.FormatFloat(sdVal), rng.FormatFloat(c.Slope),
			)
		}
	}
	return closeDeterministicGZ(f, gz, bw)
}

// WriteResultsJSON writes results.json with deterministic indentation.
func WriteResultsJSON(path string, doc ResultsDoc) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	if doc.VacuousFlags == nil {
		doc.VacuousFlags = []eval.VacuousFlag{}
	}
	b, err := json.MarshalIndent(doc, "", "  ")
	if err != nil {
		return err
	}
	b = append(b, '\n')
	return os.WriteFile(path, b, 0o644)
}
