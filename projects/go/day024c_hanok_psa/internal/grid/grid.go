package grid

import (
	"bufio"
	"compress/gzip"
	"day024c_hanok_psa/internal/annuity"
	"day024c_hanok_psa/internal/convergence"
	"day024c_hanok_psa/internal/hullwhite"
	"day024c_hanok_psa/internal/mbs"
	"day024c_hanok_psa/internal/prepay"
	"day024c_hanok_psa/internal/psa"
	"day024c_hanok_psa/internal/risk"
	"day024c_hanok_psa/internal/rng"
	"day024c_hanok_psa/internal/spread"
	"day024c_hanok_psa/internal/treehash"
	"fmt"
	"math"
	"os"
	"strconv"
	"sync"
	"time"
)

const (
	// Seed is the fixed synthetic seed for day024c Hanok (Q40).
	Seed uint64 = 2026121340
	// LargestSimScenarios is the benchmark sim scenario count (97,200); Layer A is 50x = 4,860,000.
	LargestSimScenarios = 97200
	// SampleStride selects every 243rd Layer A cell (4,860,000 / 243 = 20,000 rows).
	SampleStride = 243
	// FullPairsB is the Layer B antithetic pair count (1,024 pairs = 2,048 paths).
	FullPairsB = 1024
	// SmallPairsB is the mini/small mode pair count (32 pairs = 64 paths).
	SmallPairsB = 32
	// LayerAChunkSeries is the number of series processed per parallel chunk for bounded memory.
	LayerAChunkSeries = 1080
)

var (
	// CBPGrid holds 40 WAC coupon values from 300 bp (3.00%) to 1275 bp (12.75%) step 25 bp.
	CBPGrid = makeIntRange(300, 1275, 25)
	// TermGrid holds the 2 mortgage terms in months.
	TermGrid = []int{180, 360}
	// YBPGrid holds 45 yield values from 200 bp (2.00%) to 1300 bp (13.00%) step 25 bp.
	YBPGrid = makeIntRange(200, 1300, 25)
	// AgeGrid holds the 6 initial pool ages in months.
	AgeGrid = []int{0, 12, 24, 36, 60, 120}
	// SBPGrid holds the 5 servicing fees in basis points.
	SBPGrid = []int{0, 25, 50, 75, 100}
	// PSAGrid holds 45 PSA speeds from 0 to 1100 step 25.
	PSAGrid = makeIntRange(0, 1100, 25)

	// LayerB_CBP holds the 5 Layer B coupons in bp (4%..8%).
	LayerBCBP = []int{400, 500, 600, 700, 800}
	// LayerB_LBP holds the 9 Layer B level shifts in bp (-200..+200 step 50).
	LayerBLBP = []int{-200, -150, -100, -50, 0, 50, 100, 150, 200}
	// LayerB_Sigma holds the 3 Hull–White volatility levels.
	LayerBSigma = []float64{0.005, 0.010, 0.015}
	// LayerB_A holds the 2 Hull–White mean reversion speeds.
	LayerBA = []float64{0.03, 0.10}
	// LayerB_Models holds the 3 prepayment models.
	LayerBModels = []prepay.Model{prepay.M0, prepay.M1, prepay.M2}
)

func makeIntRange(start, end, step int) []int {
	n := (end-start)/step + 1
	out := make([]int, n)
	for i := 0; i < n; i++ {
		out[i] = start + i*step
	}
	return out
}

// SeriesSpec defines one Layer A series (c, term, y, age, s) containing 45 consecutive PSA cells.
type SeriesSpec struct {
	SeriesID int
	CIdx     int
	TermIdx  int
	YIdx     int
	AgeIdx   int
	SIdx     int
	CBP      int
	Term     int
	YBP      int
	Age      int
	SBP      int
	GroupIdx int // 0=premium (c-s>y), 1=par (c-s==y), 2=discount (c-s<y)
}

// GroupName maps GroupIdx to its canonical label.
func GroupName(g int) string {
	switch g {
	case 0:
		return "premium"
	case 1:
		return "par"
	default:
		return "discount"
	}
}

// BuildLayerASpecs builds all 108,000 Layer A series in canonical ID order.
func BuildLayerASpecs() []SeriesSpec {
	total := len(CBPGrid) * len(TermGrid) * len(YBPGrid) * len(AgeGrid) * len(SBPGrid)
	specs := make([]SeriesSpec, 0, total)
	sid := 0
	for ci, cbp := range CBPGrid {
		for ti, term := range TermGrid {
			for yi, ybp := range YBPGrid {
				for ai, age := range AgeGrid {
					for si, sbp := range SBPGrid {
						netBP := cbp - sbp
						grp := 1
						if netBP > ybp {
							grp = 0
						} else if netBP < ybp {
							grp = 2
						}
						specs = append(specs, SeriesSpec{
							SeriesID: sid,
							CIdx:     ci,
							TermIdx:  ti,
							YIdx:     yi,
							AgeIdx:   ai,
							SIdx:     si,
							CBP:      cbp,
							Term:     term,
							YBP:      ybp,
							Age:      age,
							SBP:      sbp,
							GroupIdx: grp,
						})
						sid++
					}
				}
			}
		}
	}
	return specs
}

// SummaryBucket holds exact streaming aggregates for one (term, age, PSA, group) bucket.
type SummaryBucket struct {
	Term        int
	Age         int
	PSA         int
	Group       string
	Count       int
	SumPrice    float64
	MinPrice    float64
	MaxPrice    float64
	SumWAL      float64
	MinWAL      float64
	MaxWAL      float64
	SumModDur   float64
	MinModDur   float64
	MaxModDur   float64
	SumEffConv  float64
	MinEffConv  float64
	MaxEffConv  float64
}

func (b *SummaryBucket) add(m psa.CellMetrics) {
	if b.Count == 0 {
		b.MinPrice, b.MaxPrice = m.Price, m.Price
		b.MinWAL, b.MaxWAL = m.WAL, m.WAL
		b.MinModDur, b.MaxModDur = m.ModDur, m.ModDur
		b.MinEffConv, b.MaxEffConv = m.EffConv, m.EffConv
	} else {
		if m.Price < b.MinPrice {
			b.MinPrice = m.Price
		}
		if m.Price > b.MaxPrice {
			b.MaxPrice = m.Price
		}
		if m.WAL < b.MinWAL {
			b.MinWAL = m.WAL
		}
		if m.WAL > b.MaxWAL {
			b.MaxWAL = m.WAL
		}
		if m.ModDur < b.MinModDur {
			b.MinModDur = m.ModDur
		}
		if m.ModDur > b.MaxModDur {
			b.MaxModDur = m.ModDur
		}
		if m.EffConv < b.MinEffConv {
			b.MinEffConv = m.EffConv
		}
		if m.EffConv > b.MaxEffConv {
			b.MaxEffConv = m.EffConv
		}
	}
	b.Count++
	b.SumPrice += m.Price
	b.SumWAL += m.WAL
	b.SumModDur += m.ModDur
	b.SumEffConv += m.EffConv
}

// SampleRow holds one sampled Layer A cell (every 243rd cell by ID).
type SampleRow struct {
	CellID       int
	CBP          int
	Term         int
	YBP          int
	Age          int
	SBP          int
	PSA          int
	Group        string
	Price        float64
	WAL          float64
	MacDur       float64
	ModDur       float64
	EffConv      float64
	YieldRT      float64
	PrincipalSum float64
	MinBalance   float64
}

// LayerAResult aggregates all Layer A streaming results, anchor diagnostics, and tree digest.
type LayerAResult struct {
	SeriesCount     int
	CellCount       int
	ParCellCount    int
	AnnuityCount    int
	Digest          uint64
	MaxAnnuityErr   float64
	MaxParErr       float64
	MaxPrinErr      float64
	GlobalMinBal    float64
	MaxYieldRTErr   float64
	NewtonFailCount int
	ViolH1          int
	ViolH2          int
	ViolH3          int
	NonFiniteCount  int
	BoundsViolCount int
	Summary         []SummaryBucket
	Samples         []SampleRow
	ElapsedSec      float64
}

type seriesOutcome struct {
	digest          uint64
	cells           [45]psa.CellMetrics
	maxAnnuityErr   float64
	annuityCnt      int
	maxParErr       float64
	parCnt          int
	maxPrinErr      float64
	minBal          float64
	maxYieldRTErr   float64
	newtonFail      int
	violH1          int
	violH2          int
	violH3          int
	nonFinite       int
	boundsViol      int
}

func evalOneSeries(tbl *psa.Tables, sp SeriesSpec, ws *psa.Workspace) seriesOutcome {
	var out seriesOutcome
	out.minBal = 1.0
	h := treehash.Offset64
	nPSA := len(tbl.PSAGrid)
	y := float64(sp.YBP) * 1e-4
	n := sp.Term - sp.Age
	baseCellID := sp.SeriesID * nPSA

	for pi := 0; pi < nPSA; pi++ {
		m := psa.EvalCell(tbl, sp.CIdx, sp.Term, sp.YIdx, sp.Age, sp.SBP, pi, ws)
		out.cells[pi] = m
		if m.NonFinite {
			out.nonFinite++
		}
		if m.BoundsViol {
			out.boundsViol++
		}
		if !m.NewtonOK {
			out.newtonFail++
		}

		// A1: annuity closed form on PSA=0, s=0
		if pi == 0 && sp.SBP == 0 {
			out.annuityCnt++
			pay := tbl.Annuity.Factors[sp.CIdx][n]
			pvClosed := annuity.AnnuityPVClosed(pay, y, n)
			if err := math.Abs(m.Price - pvClosed); err > out.maxAnnuityErr {
				out.maxAnnuityErr = err
			}
		}
		// A2: exact par identity y_bp == c_bp - s_bp
		if sp.GroupIdx == 1 {
			out.parCnt++
			if err := math.Abs(m.Price - 1.0); err > out.maxParErr {
				out.maxParErr = err
			}
		}
		// A3: principal conservation & min_balance
		if err := math.Abs(m.PrincipalSum - 1.0); err > out.maxPrinErr {
			out.maxPrinErr = err
		}
		if m.MinBalance < out.minBal {
			out.minBal = m.MinBalance
		}
		// A4: yield round-trip
		if err := math.Abs(m.YieldRT - y); err > out.maxYieldRTErr {
			out.maxYieldRTErr = err
		}
		// H3: deterministic mod_dur > 0 and eff_conv > 0
		if !(m.ModDur > 0.0) || !(m.EffConv > 0.0) {
			out.violH3++
		}
		// H1 & H2 monotonicity along PSA axis
		if pi > 0 {
			prev := out.cells[pi-1]
			if m.WAL > prev.WAL+1e-12 || m.MacDur > prev.MacDur+1e-12 {
				out.violH1++
			}
			if sp.GroupIdx == 0 && m.Price > prev.Price+1e-12 {
				out.violH2++
			}
			if sp.GroupIdx == 2 && m.Price < prev.Price-1e-12 {
				out.violH2++
			}
		}

		// Canonical row digest (zero heap allocation via ws.HashBuf)
		buf := ws.HashBuf[:0]
		buf = strconv.AppendInt(buf, int64(baseCellID+pi), 10)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.Price)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.WAL)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.MacDur)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.ModDur)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.EffConv)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.YieldRT)
		buf = append(buf, '|')
		buf = rng.AppendFloat(buf, m.PrincipalSum)
		buf = append(buf, '\n')
		ws.HashBuf = buf
		h = treehash.UpdateBytes(h, buf)
	}
	out.digest = h
	return out
}

// RunLayerA streams all Layer A series in bounded chunks across workers and reduces in canonical ID order.
// If order != nil (for A10 order placebo), series are evaluated in order[] and combined in canonical ID order.
// If dumpFullPath != "", all cells are streamed into a gzip CSV file at dumpFullPath.
func RunLayerA(tbl *psa.Tables, specs []SeriesSpec, workers int, order []int, dumpFullPath string) (LayerAResult, error) {
	t0 := time.Now()
	if workers < 1 {
		workers = 1
	}
	nSeries := len(specs)
	nPSA := len(tbl.PSAGrid)

	var dumpFile *os.File
	var dumpGZ *gzip.Writer
	var dumpBW *bufio.Writer
	if dumpFullPath != "" {
		var err error
		dumpFile, err = os.Create(dumpFullPath)
		if err != nil {
			return LayerAResult{}, err
		}
		dumpGZ = gzip.NewWriter(dumpFile)
		dumpGZ.ModTime = time.Unix(0, 0)
		dumpBW = bufio.NewWriterSize(dumpGZ, 256*1024)
		_, _ = dumpBW.WriteString("cell_id,c_bp,term,y_bp,age,s_bp,psa,group,price,wal,mac_dur,mod_dur,eff_conv,yield_rt,principal_sum,min_balance\n")
	}

	// Preallocate summary buckets: 2 terms x 6 ages x 45 PSA x 3 groups = 1,620 buckets.
	nTerm, nAge, nGrp := len(TermGrid), len(AgeGrid), 3
	summary := make([]SummaryBucket, nTerm*nAge*nPSA*nGrp)
	for ti, term := range TermGrid {
		for ai, age := range AgeGrid {
			for pi, speed := range tbl.PSAGrid {
				for gi := 0; gi < nGrp; gi++ {
					bIdx := ((ti*nAge+ai)*nPSA+pi)*nGrp + gi
					summary[bIdx] = SummaryBucket{
						Term:  term,
						Age:   age,
						PSA:   speed,
						Group: GroupName(gi),
					}
				}
			}
		}
	}

	seriesDigests := make([]uint64, nSeries)
	samples := make([]SampleRow, 0, (nSeries*nPSA)/SampleStride+2)
	res := LayerAResult{
		SeriesCount:  nSeries,
		CellCount:    nSeries * nPSA,
		GlobalMinBal: 1.0,
	}

	foldOutcome := func(sp SeriesSpec, o *seriesOutcome) {
		seriesDigests[sp.SeriesID] = o.digest
		if o.maxAnnuityErr > res.MaxAnnuityErr {
			res.MaxAnnuityErr = o.maxAnnuityErr
		}
		res.AnnuityCount += o.annuityCnt
		if o.maxParErr > res.MaxParErr {
			res.MaxParErr = o.maxParErr
		}
		res.ParCellCount += o.parCnt
		if o.maxPrinErr > res.MaxPrinErr {
			res.MaxPrinErr = o.maxPrinErr
		}
		if o.minBal < res.GlobalMinBal {
			res.GlobalMinBal = o.minBal
		}
		if o.maxYieldRTErr > res.MaxYieldRTErr {
			res.MaxYieldRTErr = o.maxYieldRTErr
		}
		res.NewtonFailCount += o.newtonFail
		res.ViolH1 += o.violH1
		res.ViolH2 += o.violH2
		res.ViolH3 += o.violH3
		res.NonFiniteCount += o.nonFinite
		res.BoundsViolCount += o.boundsViol

		baseCellID := sp.SeriesID * nPSA
		grpStr := GroupName(sp.GroupIdx)
		for pi := 0; pi < nPSA; pi++ {
			m := o.cells[pi]
			bIdx := ((sp.TermIdx*nAge+sp.AgeIdx)*nPSA+pi)*nGrp + sp.GroupIdx
			summary[bIdx].add(m)
			cid := baseCellID + pi
			if cid%SampleStride == 0 {
				samples = append(samples, SampleRow{
					CellID:       cid,
					CBP:          sp.CBP,
					Term:         sp.Term,
					YBP:          sp.YBP,
					Age:          sp.Age,
					SBP:          sp.SBP,
					PSA:          tbl.PSAGrid[pi],
					Group:        grpStr,
					Price:        m.Price,
					WAL:          m.WAL,
					MacDur:       m.MacDur,
					ModDur:       m.ModDur,
					EffConv:      m.EffConv,
					YieldRT:      m.YieldRT,
					PrincipalSum: m.PrincipalSum,
					MinBalance:   m.MinBalance,
				})
			}
			if dumpBW != nil {
				fmt.Fprintf(dumpBW, "%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
					cid, sp.CBP, sp.Term, sp.YBP, sp.Age, sp.SBP, tbl.PSAGrid[pi], grpStr,
					rng.FormatFloat(m.Price), rng.FormatFloat(m.WAL), rng.FormatFloat(m.MacDur),
					rng.FormatFloat(m.ModDur), rng.FormatFloat(m.EffConv), rng.FormatFloat(m.YieldRT),
					rng.FormatFloat(m.PrincipalSum), rng.FormatFloat(m.MinBalance))
			}
		}
	}

	if order != nil && len(order) == nSeries {
		// Small/placebo mode with shuffled processing order, then folded in canonical ID order.
		outcomes := make([]seriesOutcome, nSeries)
		wCount := workers
		if wCount > nSeries && nSeries > 0 {
			wCount = nSeries
		}
		var wg sync.WaitGroup
		wg.Add(wCount)
		for w := 0; w < wCount; w++ {
			s := w * nSeries / wCount
			e := (w + 1) * nSeries / wCount
			go func(start, end int) {
				defer wg.Done()
				ws := psa.NewWorkspace()
				for pos := start; pos < end; pos++ {
					idx := order[pos]
					outcomes[idx] = evalOneSeries(tbl, specs[idx], ws)
				}
			}(s, e)
		}
		wg.Wait()
		for i := 0; i < nSeries; i++ {
			foldOutcome(specs[i], &outcomes[i])
		}
	} else {
		// Chunked streaming in canonical order: bounded memory and bit-identical summary sums across 1/2/4/8 workers.
		chunkBuf := make([]seriesOutcome, LayerAChunkSeries)
		for start := 0; start < nSeries; start += LayerAChunkSeries {
			end := start + LayerAChunkSeries
			if end > nSeries {
				end = nSeries
			}
			cLen := end - start
			wCount := workers
			if wCount > cLen {
				wCount = cLen
			}
			var wg sync.WaitGroup
			wg.Add(wCount)
			for w := 0; w < wCount; w++ {
				wsStart := w * cLen / wCount
				wsEnd := (w + 1) * cLen / wCount
				go func(a, b int) {
					defer wg.Done()
					ws := psa.NewWorkspace()
					for k := a; k < b; k++ {
						chunkBuf[k] = evalOneSeries(tbl, specs[start+k], ws)
					}
				}(wsStart, wsEnd)
			}
			wg.Wait()
			for k := 0; k < cLen; k++ {
				foldOutcome(specs[start+k], &chunkBuf[k])
			}
		}
	}

	if dumpBW != nil {
		if err := dumpBW.Flush(); err != nil {
			_ = dumpGZ.Close()
			_ = dumpFile.Close()
			return LayerAResult{}, err
		}
		if err := dumpGZ.Close(); err != nil {
			_ = dumpFile.Close()
			return LayerAResult{}, err
		}
		if err := dumpFile.Close(); err != nil {
			return LayerAResult{}, err
		}
	}

	// Build summary slice keeping only non-empty buckets in deterministic order.
	nonEmpty := make([]SummaryBucket, 0, len(summary))
	for _, b := range summary {
		if b.Count > 0 {
			nonEmpty = append(nonEmpty, b)
		}
	}
	res.Summary = nonEmpty
	res.Samples = samples
	res.Digest = treehash.CombineDigests(seriesDigests)
	res.ElapsedSec = time.Since(t0).Seconds()
	return res, nil
}

// LayerBSpec defines one of the 810 Layer B OAS/Hull–White cells.
type LayerBSpec struct {
	ID       string
	Index    int
	CIdx     int
	LIdx     int
	SigmaIdx int
	AIdx     int
	ModelIdx int
	CBP      int
	LBP      int
	Sigma    float64
	A        float64
	Model    prepay.Model
}

// BuildLayerBSpecs builds all 810 Layer B cells in deterministic canonical ID order.
func BuildLayerBSpecs() []LayerBSpec {
	total := len(LayerBCBP) * len(LayerBLBP) * len(LayerBSigma) * len(LayerBA) * len(LayerBModels)
	specs := make([]LayerBSpec, 0, total)
	idx := 0
	for ci, cbp := range LayerBCBP {
		for li, lbp := range LayerBLBP {
			for si, sig := range LayerBSigma {
				for ai, a := range LayerBA {
					for mi, mod := range LayerBModels {
						specs = append(specs, LayerBSpec{
							ID:       fmt.Sprintf("HN_B_%03d", idx),
							Index:    idx,
							CIdx:     ci,
							LIdx:     li,
							SigmaIdx: si,
							AIdx:     ai,
							ModelIdx: mi,
							CBP:      cbp,
							LBP:      lbp,
							Sigma:    sig,
							A:        a,
							Model:    mod,
						})
						idx++
					}
				}
			}
		}
	}
	return specs
}

// LayerBCellResult stores all required Layer B metrics for one cell.
type LayerBCellResult struct {
	Spec            LayerBSpec
	PricePT         float64
	PriceIO         float64
	PricePO         float64
	OASRT           float64
	ZSpread         float64
	ZResid          float64
	OptionCost      float64
	SESpread        float64
	SEPricePT       float64
	EffDurPT        float64
	EffConvPT       float64
	EffDurIO        float64
	EffDurPO        float64
	Incentive       float64
	M0Rate          float64
	MaxStripCFDiff  float64
	StripPriceDiff  float64
	OASOK           bool
	ZOK             bool
	NonFiniteCount  int
	BoundsViolCount int
}

// LayerBResult aggregates all Layer B cells, anchor diagnostics, and tree digest.
type LayerBResult struct {
	Cells           []LayerBCellResult
	Digest          uint64
	MaxStripCFDiff  float64
	MaxStripPrice   float64
	MaxOASRTErr     float64
	MaxZResid       float64
	SolverFailCount int
	NonFiniteCount  int
	BoundsViolCount int
	MinSESpread     float64
	ElapsedSec      float64
}

// RunLayerB executes Layer B OAS cells sharing CRN normals and grouped by (a, sigma) for fast, low-RAM execution.
func RunLayerB(seed uint64, specs []LayerBSpec, pairs, workers int, order []int) LayerBResult {
	t0 := time.Now()
	if workers < 1 {
		workers = 1
	}
	nCells := len(specs)
	results := make([]LayerBCellResult, nCells)
	if nCells == 0 {
		return LayerBResult{Digest: treehash.Offset64}
	}

	// Build CRN normal table ONCE for all Layer B cells.
	nt := hullwhite.BuildNormalTable(seed, pairs, mbs.PoolTerm)
	expOAS := mbs.PrecomputeOASDisc(mbs.OASBase)

	// Precompute annuity factors and 0-PSA scheduled balances for all 5 coupons.
	annByCBP := make(map[int]*[mbs.PoolTerm + 1]float64, len(LayerBCBP))
	schedByCBP := make(map[int][]float64, len(LayerBCBP))
	for _, cbp := range LayerBCBP {
		c := float64(cbp) * 1e-4
		af := new([mbs.PoolTerm + 1]float64)
		for k := 1; k <= mbs.PoolTerm; k++ {
			af[k] = annuity.Factor(c, k)
		}
		annByCBP[cbp] = af
		schedByCBP[cbp] = annuity.SchedBalanceCurve(c, mbs.PoolTerm)
	}

	// Execution order (optional shuffle for A10 placebo).
	execOrder := order
	if len(execOrder) != nCells {
		execOrder = make([]int, nCells)
		for i := 0; i < nCells; i++ {
			execOrder[i] = i
		}
	}

	// Group cell positions by (aIdx, sigmaIdx) deterministically.
	type asKey struct{ aIdx, sIdx int }
	groupCells := make(map[asKey][]int, 6)
	for _, idx := range execOrder {
		sp := specs[idx]
		k := asKey{sp.AIdx, sp.SigmaIdx}
		groupCells[k] = append(groupCells[k], idx)
	}

	// Process each (a, sigma) group sequentially to keep peak RAM small while parallelizing inside each group.
	for ai, a := range LayerBA {
		for si, sig := range LayerBSigma {
			cellIdxs := groupCells[asKey{ai, si}]
			if len(cellIdxs) == 0 {
				continue
			}

			stepP := hullwhite.NewStepParams(a, sig, hullwhite.DT)
			pb := hullwhite.SimulatePathBank(nt, stepP)

			// Collect distinct L shifts in bp needed for this group (L, L+25, L-25).
			lSet := make(map[int]struct{}, 27)
			for _, idx := range cellIdxs {
				lbp := specs[idx].LBP
				lSet[lbp] = struct{}{}
				lSet[lbp+25] = struct{}{}
				lSet[lbp-25] = struct{}{}
			}
			lList := make([]int, 0, len(lSet))
			for lbp := range lSet {
				lList = append(lList, lbp)
			}

			tables := make(map[int]*hullwhite.AffineTable, len(lList))
			curves := make(map[int]*hullwhite.CurvePaths, len(lList))
			tblSlice := make([]*hullwhite.AffineTable, len(lList))
			cpSlice := make([]*hullwhite.CurvePaths, len(lList))

			wCurve := workers
			if wCurve > len(lList) {
				wCurve = len(lList)
			}
			var wgC sync.WaitGroup
			wgC.Add(wCurve)
			for w := 0; w < wCurve; w++ {
				go func(wID int) {
					defer wgC.Done()
					for li := wID; li < len(lList); li += wCurve {
						lVal := float64(lList[li]) * 1e-4
						tbl := hullwhite.NewAffineTable(a, sig, lVal, mbs.PoolTerm)
						tblSlice[li] = tbl
						cpSlice[li] = hullwhite.BuildCurvePaths(pb, tbl)
					}
				}(w)
			}
			wgC.Wait()
			for li, lbp := range lList {
				tables[lbp] = tblSlice[li]
				curves[lbp] = cpSlice[li]
			}
			// PathBank is no longer needed once CurvePaths are materialized.
			pb = nil

			wCell := workers
			if wCell > len(cellIdxs) {
				wCell = len(cellIdxs)
			}
			var wg sync.WaitGroup
			wg.Add(wCell)
			for w := 0; w < wCell; w++ {
				go func(wID int) {
					defer wg.Done()
					for pos := wID; pos < len(cellIdxs); pos += wCell {
						idx := cellIdxs[pos]
						sp := specs[idx]
						c := float64(sp.CBP) * 1e-4
						af := annByCBP[sp.CBP]
						sb := schedByCBP[sp.CBP]
						tblMid := tables[sp.LBP]
						cpMid := curves[sp.LBP]
						cpUp := curves[sp.LBP+25]
						cpDn := curves[sp.LBP-25]

						evMid := mbs.EvalCurve(c, sp.Model, tblMid, cpMid, af, sb, &expOAS, true)
						evUp := mbs.EvalCurve(c, sp.Model, tables[sp.LBP+25], cpUp, af, sb, &expOAS, false)
						evDn := mbs.EvalCurve(c, sp.Model, tables[sp.LBP-25], cpDn, af, sb, &expOAS, false)

						oasRT, oasOK := spread.SolveOAS(evMid.MeanDCFPT[:], evMid.PricePT)
						zSp, zRes, zOK := spread.SolveZSpread(evMid.StaticCFPT[:], tblMid.P0, evMid.PricePT)
						optCost := zSp - mbs.OASBase
						seSp := spread.SpreadSE(evMid.MeanDCFPT[:], mbs.OASBase, evMid.SEPricePT)

						durPT, convPT := risk.EffectiveDurConv(evMid.PricePT, evUp.PricePT, evDn.PricePT, risk.LevelBump)
						durIO, _ := risk.EffectiveDurConv(evMid.PriceIO, evUp.PriceIO, evDn.PriceIO, risk.LevelBump)
						durPO, _ := risk.EffectiveDurConv(evMid.PricePO, evUp.PricePO, evDn.PricePO, risk.LevelBump)

						maxCF := evMid.MaxStripCFDiff
						if evUp.MaxStripCFDiff > maxCF {
							maxCF = evUp.MaxStripCFDiff
						}
						if evDn.MaxStripCFDiff > maxCF {
							maxCF = evDn.MaxStripCFDiff
						}
						maxSP := evMid.StripPriceDiff
						if evUp.StripPriceDiff > maxSP {
							maxSP = evUp.StripPriceDiff
						}
						if evDn.StripPriceDiff > maxSP {
							maxSP = evDn.StripPriceDiff
						}

						nf := evMid.NonFiniteCount + evUp.NonFiniteCount + evDn.NonFiniteCount
						bv := evMid.BoundsViolCount + evUp.BoundsViolCount + evDn.BoundsViolCount
						checkVals := []float64{oasRT, zSp, zRes, optCost, seSp, durPT, convPT, durIO, durPO}
						for _, v := range checkVals {
							if math.IsNaN(v) || math.IsInf(v, 0) {
								nf++
							}
						}

						results[idx] = LayerBCellResult{
							Spec:            sp,
							PricePT:         evMid.PricePT,
							PriceIO:         evMid.PriceIO,
							PricePO:         evMid.PricePO,
							OASRT:           oasRT,
							ZSpread:         zSp,
							ZResid:          zRes,
							OptionCost:      optCost,
							SESpread:        seSp,
							SEPricePT:       evMid.SEPricePT,
							EffDurPT:        durPT,
							EffConvPT:       convPT,
							EffDurIO:        durIO,
							EffDurPO:        durPO,
							Incentive:       c - tblMid.M0,
							M0Rate:          tblMid.M0,
							MaxStripCFDiff:  maxCF,
							StripPriceDiff:  maxSP,
							OASOK:           oasOK,
							ZOK:             zOK,
							NonFiniteCount:  nf,
							BoundsViolCount: bv,
						}
					}
				}(w)
			}
			wg.Wait()
		}
	}

	// Deterministic canonical reduction and tree digest.
	cellDigests := make([]uint64, nCells)
	out := LayerBResult{
		Cells:       results,
		MinSESpread: 1e9,
	}
	for i, r := range results {
		if r.MaxStripCFDiff > out.MaxStripCFDiff {
			out.MaxStripCFDiff = r.MaxStripCFDiff
		}
		if r.StripPriceDiff > out.MaxStripPrice {
			out.MaxStripPrice = r.StripPriceDiff
		}
		if !r.OASOK || !r.ZOK {
			out.SolverFailCount++
		}
		if d := math.Abs(r.OASRT - mbs.OASBase); d > out.MaxOASRTErr {
			out.MaxOASRTErr = d
		}
		if r.ZResid > out.MaxZResid {
			out.MaxZResid = r.ZResid
		}
		if r.SESpread < out.MinSESpread {
			out.MinSESpread = r.SESpread
		}
		out.NonFiniteCount += r.NonFiniteCount
		out.BoundsViolCount += r.BoundsViolCount

		line := fmt.Sprintf("%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
			r.Spec.ID,
			rng.FormatFloat(r.PricePT), rng.FormatFloat(r.PriceIO), rng.FormatFloat(r.PricePO),
			rng.FormatFloat(r.OASRT), rng.FormatFloat(r.ZSpread), rng.FormatFloat(r.OptionCost),
			rng.FormatFloat(r.SESpread), rng.FormatFloat(r.EffDurPT), rng.FormatFloat(r.EffConvPT),
			rng.FormatFloat(r.EffDurIO), rng.FormatFloat(r.EffDurPO),
			rng.FormatFloat(r.Incentive), rng.FormatFloat(r.M0Rate),
		)
		cellDigests[i] = treehash.UpdateBytes(treehash.Offset64, []byte(line))
	}
	out.Digest = treehash.CombineDigests(cellDigests)
	out.ElapsedSec = time.Since(t0).Seconds()
	return out
}

// LayerCResult wraps convergence cell outcomes and Layer C tree digest.
type LayerCResult struct {
	Cells          []convergence.CellResult
	Digest         uint64
	NonFiniteCount int
	ElapsedSec     float64
}

// RunLayerC runs Layer C Monte Carlo convergence and computes its deterministic tree digest.
func RunLayerC(seed uint64, specs []convergence.CellSpec, sizes [3]int, streams, workers int) LayerCResult {
	t0 := time.Now()
	cells := convergence.Run(seed, specs, sizes, streams, workers)
	cellDigests := make([]uint64, len(cells))
	nf := 0
	for i, c := range cells {
		nf += c.NonFiniteCount
		h := treehash.Offset64
		for _, rec := range c.Records {
			if rec.NPaths == 0 {
				continue
			}
			line := fmt.Sprintf("%s|%d|%d|%s\n", rec.CellID, rec.NPaths, rec.Stream, rng.FormatFloat(rec.Price))
			h = treehash.UpdateBytes(h, []byte(line))
		}
		sumLine := fmt.Sprintf("%s|%s|%s|%s|%s\n",
			c.Spec.ID, rng.FormatFloat(c.SD[0]), rng.FormatFloat(c.SD[1]), rng.FormatFloat(c.SD[2]), rng.FormatFloat(c.Slope))
		cellDigests[i] = treehash.UpdateBytes(h, []byte(sumLine))
	}
	return LayerCResult{
		Cells:          cells,
		Digest:         treehash.CombineDigests(cellDigests),
		NonFiniteCount: nf,
		ElapsedSec:     time.Since(t0).Seconds(),
	}
}

// MiniBundle holds a deterministic mini subset of Layers A, B, and C for --mode small, --check-parity, and A10.
type MiniBundle struct {
	SeriesA []SeriesSpec
	SpecsB  []LayerBSpec
	SpecsC  []convergence.CellSpec
}

// BuildMiniBundle selects a deterministic representative subset across Layers A, B (all 3 models), and C.
func BuildMiniBundle(fullA []SeriesSpec, fullB []LayerBSpec, fullC []convergence.CellSpec) MiniBundle {
	miniA := make([]SeriesSpec, 0, 120)
	for i := 0; i < len(fullA) && len(miniA) < 120; i += len(fullA) / 120 {
		sp := fullA[i]
		sp.SeriesID = len(miniA)
		miniA = append(miniA, sp)
	}
	miniB := make([]LayerBSpec, 0, 18)
	// Pick 6 (c, L, sigma, a) triples x all 3 models (M0, M1, M2) = 18 cells.
	for grp := 0; grp < 6; grp++ {
		base := grp * (len(fullB) / 18) * 3
		if base+2 >= len(fullB) {
			base = len(fullB) - 3
		}
		for mi := 0; mi < 3; mi++ {
			sp := fullB[base+mi]
			sp.Index = len(miniB)
			miniB = append(miniB, sp)
		}
	}
	miniC := fullC[:4]
	return MiniBundle{SeriesA: miniA, SpecsB: miniB, SpecsC: miniC}
}

// RunMiniChecksum runs the mini bundle across Layers A, B, C and returns the combined tree checksum.
func RunMiniChecksum(tbl *psa.Tables, mb MiniBundle, workers int, orderA, orderB []int) string {
	resA, _ := RunLayerA(tbl, mb.SeriesA, workers, orderA, "")
	resB := RunLayerB(Seed, mb.SpecsB, SmallPairsB, workers, orderB)
	resC := RunLayerC(Seed, mb.SpecsC, [3]int{32, 64, 128}, 4, workers)
	return treehash.CombineThree(resA.Digest, resB.Digest, resC.Digest)
}
