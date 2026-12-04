"""Bipartite graph degree, language-pair coverage entropy, and Pareto dominance checks."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .registry import NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_LANG_PAIRS, Registry


@dataclass
class BipartiteCoverageReport:
    num_entities: int
    num_lang_pairs: int
    pair_entropy_bits: float
    min_pair_translators: int
    max_pair_translators: int
    rare_pair_count: int
    reviewer_share: float
    cross_eco_links: int


def compute_bipartite_coverage(reg: Registry) -> BipartiteCoverageReport:
    """Compute language-pair coverage entropy and translator/reviewer balance."""
    primary_counts = np.bincount(reg.ent_lang_pair, minlength=NUM_LANG_PAIRS)
    probs = primary_counts.astype(np.float64) / NUM_ENTITIES
    nonzero = probs[probs > 0]
    entropy = -float(np.sum(nonzero * np.log2(nonzero)))

    rare_cnt = int(np.sum(reg.ent_lang_pair >= 8))
    rev_share = float(np.mean(reg.ent_is_reviewer))

    lp_i = reg.ent_lang_pair[:, None]
    lp_j = reg.ent_lang_pair[None, :]
    eco_diff = reg.ent_eco_id[:, None] != reg.ent_eco_id[None, :]
    cross_links = int(np.count_nonzero((lp_i == lp_j) & eco_diff))

    return BipartiteCoverageReport(
        num_entities=NUM_ENTITIES,
        num_lang_pairs=NUM_LANG_PAIRS,
        pair_entropy_bits=round(entropy, 6),
        min_pair_translators=int(np.min(primary_counts)),
        max_pair_translators=int(np.max(primary_counts)),
        rare_pair_count=rare_cnt,
        reviewer_share=round(rev_share, 6),
        cross_eco_links=cross_links,
    )


def check_policy_pareto_non_dominance(crn_policies: list[dict]) -> tuple[bool, list[str]]:
    """Verify POL_8_BalancedPackage does not simultaneously dominate all other policies on every metric."""
    if len(crn_policies) != 9:
        return False, ["expected 9 policies"]
    pol8 = crn_policies[8]
    better_on_all = True
    notes: list[str] = []
    for p in range(8):
        other = crn_policies[p]
        if other["mean_first_pass_quality"] > pol8["mean_first_pass_quality"]:
            better_on_all = False
            notes.append(f"{other['policy']} beats POL_8 on first_pass_quality")
        if other["mean_postreview_defect"] < pol8["mean_postreview_defect"]:
            better_on_all = False
            notes.append(f"{other['policy']} beats POL_8 on postreview_defect")
        if other["mean_completed_per_tick"] > pol8["mean_completed_per_tick"]:
            better_on_all = False
            notes.append(f"{other['policy']} beats POL_8 on completed_per_tick")
        if other["mean_request_wait_median"] < pol8["mean_request_wait_median"]:
            better_on_all = False
            notes.append(f"{other['policy']} beats POL_8 on request_wait_median")
    return (not better_on_all), notes


def compute_eco_pair_diversity(reg: Registry) -> list[int]:
    """Return number of distinct primary language pairs covered in each of the 30 ecosystems."""
    counts: list[int] = []
    for e in range(NUM_ECOSYSTEMS):
        mask = reg.ent_eco_id == e
        counts.append(len(set(reg.ent_lang_pair[mask].tolist())))
    return counts


def verify_bipartite_invariants(reg: Registry) -> bool:
    """Verify bipartite coverage entropy, positive pair counts, and ecosystem pair diversity."""
    rep = compute_bipartite_coverage(reg)
    if rep.min_pair_translators <= 0 or rep.pair_entropy_bits <= 2.5:
        return False
    if rep.cross_eco_links <= 0 or not (0.15 <= rep.reviewer_share <= 0.50):
        return False
    div = compute_eco_pair_diversity(reg)
    if any(c < 6 for c in div):
        return False
    return True
