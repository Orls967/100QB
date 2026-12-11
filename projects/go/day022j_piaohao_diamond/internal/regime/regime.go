package regime

import "piaohao/internal/branches"

// ClassifyRegime classifies the bank's capacity regime W relative to N.
func ClassifyRegime(w, n int) branches.BranchID {
	if w <= 0 {
		return branches.RG_NOCAP
	}
	if w < n {
		return branches.RG_PARTIAL
	}
	return branches.RG_FULL
}
