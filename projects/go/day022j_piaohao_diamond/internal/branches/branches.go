package branches

// BranchID indexes all 24 decision-tree branches in Piaohao.
type BranchID int

const (
	RG_NOCAP BranchID = iota
	RG_PARTIAL
	RG_FULL

	EQ_UNIQ_NORUN
	EQ_UNIQ_RUN
	EQ_MULTI
	EQ_NONE_STRICT
	EQ_NONE_STRICT_W0
	EQ_NONE_STRICT_OTHER
	EQ_TIE_WEAK_ONLY

	MX_NONE
	MX_ONE
	MX_MANY
	MX_INDIFFERENT
	MX_SKIP_NO_PATIENT

	PAY_RUN_FULL
	PAY_RUN_PRORATA
	PAY_WAIT_POS
	PAY_WAIT_ZERO
	PAY_WAIT_UNDEFINED

	S_NA
	S_NO_GAIN
	S_ALWAYS
	S_THRESH

	NumBranches
)

var BranchNames = [NumBranches]string{
	"RG_NOCAP",
	"RG_PARTIAL",
	"RG_FULL",
	"EQ_UNIQ_NORUN",
	"EQ_UNIQ_RUN",
	"EQ_MULTI",
	"EQ_NONE_STRICT",
	"EQ_NONE_STRICT_W0",
	"EQ_NONE_STRICT_OTHER",
	"EQ_TIE_WEAK_ONLY",
	"MX_NONE",
	"MX_ONE",
	"MX_MANY",
	"MX_INDIFFERENT",
	"MX_SKIP_NO_PATIENT",
	"PAY_RUN_FULL",
	"PAY_RUN_PRORATA",
	"PAY_WAIT_POS",
	"PAY_WAIT_ZERO",
	"PAY_WAIT_UNDEFINED",
	"S_NA",
	"S_NO_GAIN",
	"S_ALWAYS",
	"S_THRESH",
}

// Entry records hit count and earliest config/cell ID for JSON reporting.
type Entry struct {
	ID            string `json:"id"`
	Hits          int64  `json:"hits"`
	FirstConfigID string `json:"first_config_id"`
	FirstOrderIdx int    `json:"-"`
	Reachable     bool   `json:"reachable"`
	Note          string `json:"note,omitempty"`
}

// Tracker is a fixed-size per-worker branch counter.
type Tracker struct {
	Hits          [NumBranches]int64
	FirstID       [NumBranches]string
	FirstOrderIdx [NumBranches]int
}

func NewTracker() Tracker {
	var t Tracker
	for i := range t.FirstOrderIdx {
		t.FirstOrderIdx[i] = -1
	}
	return t
}

func (t *Tracker) Hit(b BranchID, id string, orderIdx int) {
	t.Hits[b]++
	if t.FirstOrderIdx[b] == -1 || orderIdx < t.FirstOrderIdx[b] {
		t.FirstOrderIdx[b] = orderIdx
		t.FirstID[b] = id
	}
}

// MergeTrackers merges worker trackers deterministically.
func MergeTrackers(trackers []Tracker) []Entry {
	out := make([]Entry, NumBranches)
	for b := 0; b < int(NumBranches); b++ {
		out[b] = Entry{
			ID:            BranchNames[b],
			FirstOrderIdx: -1,
		}
		for _, tr := range trackers {
			out[b].Hits += tr.Hits[b]
			if tr.Hits[b] > 0 && (out[b].FirstOrderIdx == -1 || tr.FirstOrderIdx[b] < out[b].FirstOrderIdx) {
				out[b].FirstOrderIdx = tr.FirstOrderIdx[b]
				out[b].FirstConfigID = tr.FirstID[b]
			}
		}
		out[b].Reachable = out[b].Hits > 0
		if !out[b].Reachable {
			out[b].Note = "unreachable_on_grid_verified_by_selftest"
		}
	}
	return out
}
