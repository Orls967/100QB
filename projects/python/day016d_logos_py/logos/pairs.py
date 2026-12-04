"""NumPy-vectorized 1020x1020 directed all-pairs interaction and bitmap coverage audit."""

from __future__ import annotations

from dataclasses import dataclass
import numpy as np

from .model import PolicyConfig
from .registry import DIRECTED_PAIRS, NUM_ENTITIES, Registry
from .rng import vectorized_pair_noise

REASON_MATCHED = 0
REASON_WRONG_PAIR = 1
REASON_LOW_COMPETENCY = 2
REASON_IN_TRAINING = 3
REASON_REVIEW_FULL = 4
REASON_CAPACITY_CONFLICT = 5


@dataclass
class PairAuditResult:
    expected_pairs: int
    observed_pairs: int
    missing_pairs: int
    self_pairs: int
    matched_count: int
    wrong_pair_count: int
    low_comp_count: int
    training_count: int
    review_full_count: int
    cap_conflict_count: int
    pair_score_index: float


class PairsWorkspace:
    """Pre-allocated per-worker NumPy buffers for zero hot-loop allocations."""

    def __init__(self, reg: Registry) -> None:
        n = NUM_ENTITIES
        self.bitmap = np.zeros((n, n), dtype=np.uint8)
        self.off_diag_mask = ~np.eye(n, dtype=bool)
        idx = np.arange(n, dtype=np.uint64)
        self.i_grid = np.broadcast_to(idx[:, None], (n, n))
        self.j_grid = np.broadcast_to(idx[None, :], (n, n))

        # Precompute static language-pair compatibility matrix (i, j)
        lp_i = reg.ent_lang_pair[:, None]
        lp_j = reg.ent_lang_pair[None, :]
        sp_j = reg.ent_sec_pair[None, :]
        self.same_pair = (lp_i == lp_j) | (lp_i == sp_j)
        self.eco_same = reg.ent_eco_id[:, None] == reg.ent_eco_id[None, :]
        self.ent_comp = np.zeros(n, dtype=np.float64)
        self.ent_avail_cap = np.zeros(n, dtype=np.int32)
        self.ent_in_train = np.zeros(n, dtype=np.uint8)


def EvaluateAllPairsVectorized(
    ws: PairsWorkspace,
    sc_id: int,
    pol: PolicyConfig,
    review_overloaded: bool,
    inject_hole: tuple[int, int] | None = None,
) -> PairAuditResult:
    """Evaluate all 1,039,380 directed pairs (i, j), i != j, via vectorized NumPy."""
    ws.bitmap.fill(0)
    ws.bitmap[ws.off_diag_mask] = 1
    if inject_hole is not None:
        ws.bitmap[inject_hole[0], inject_hole[1]] = 0

    observed = int(np.count_nonzero(ws.bitmap[ws.off_diag_mask]))
    missing = DIRECTED_PAIRS - observed
    self_pairs = int(np.count_nonzero(np.diag(ws.bitmap)))

    comp_i = ws.ent_comp[:, None]
    comp_j = ws.ent_comp[None, :]
    min_comp = np.minimum(comp_i, comp_j)

    # Directed pair classification depending on BOTH entities' attributes
    wrong_pair = (~ws.same_pair) & ((pol.cross_pair_flex <= 0.0) | (~ws.eco_same))
    low_comp = (~wrong_pair) & (min_comp < 0.35)
    in_train = (~wrong_pair) & (~low_comp) & ((ws.ent_in_train[:, None] == 1) | (ws.ent_in_train[None, :] == 1))
    cap_conf = (~wrong_pair) & (~low_comp) & (~in_train) & (
        (ws.ent_avail_cap[:, None] <= 0) | (ws.ent_avail_cap[None, :] <= 0)
    )
    rev_full = (~wrong_pair) & (~low_comp) & (~in_train) & (~cap_conf) & review_overloaded & (~ws.eco_same)
    matched = ws.off_diag_mask & (~wrong_pair) & (~low_comp) & (~in_train) & (~cap_conf) & (~rev_full)

    noise = vectorized_pair_noise(sc_id, ws.i_grid, ws.j_grid)
    score_mat = np.where(matched, 0.5 * (comp_i + comp_j) + 0.05 * noise, 0.0)
    score_idx = float(np.sum(score_mat)) / DIRECTED_PAIRS

    return PairAuditResult(
        expected_pairs=DIRECTED_PAIRS,
        observed_pairs=observed,
        missing_pairs=missing,
        self_pairs=self_pairs,
        matched_count=int(np.count_nonzero(matched)),
        wrong_pair_count=int(np.count_nonzero(wrong_pair & ws.off_diag_mask)),
        low_comp_count=int(np.count_nonzero(low_comp & ws.off_diag_mask)),
        training_count=int(np.count_nonzero(in_train & ws.off_diag_mask)),
        review_full_count=int(np.count_nonzero(rev_full & ws.off_diag_mask)),
        cap_conflict_count=int(np.count_nonzero(cap_conf & ws.off_diag_mask)),
        pair_score_index=score_idx,
    )
