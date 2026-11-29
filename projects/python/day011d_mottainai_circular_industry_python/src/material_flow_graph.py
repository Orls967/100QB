"""Directed 16x16 cross-ecosystem material flow graph and 22x22 role-family matrix."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple
import numpy as np

from config import ECOSYSTEMS, NUM_ECOSYSTEMS, NUM_ROLE_FAMILIES
from interactions import AllPairsTables


@dataclass(frozen=True)
class SymbiosisGraphSummary:
    """Structural metrics of the 16-ecosystem circular symbiosis network."""

    total_directed_edges: int
    active_cross_eco_links: int
    intra_eco_pair_count: int
    cross_eco_pair_count: int
    density_cross_eco: float
    top_hub_ecosystem: str
    top_sink_ecosystem: str
    mean_compat_bp: float


def build_ecosystem_flow_matrix(tables: AllPairsTables) -> np.ndarray:
    """Build 16x16 matrix of mean compatibility (bp) across directed ecosystem pairs."""
    mat = np.zeros((NUM_ECOSYSTEMS, NUM_ECOSYSTEMS), dtype=np.float64)
    counts = np.zeros((NUM_ECOSYSTEMS, NUM_ECOSYSTEMS), dtype=np.int64)
    np.add.at(mat, (tables.eco_from, tables.eco_to), tables.compat_bp)
    np.add.at(counts, (tables.eco_from, tables.eco_to), 1)
    return mat / np.maximum(1, counts)


def build_ecosystem_offer_matrix(tables: AllPairsTables) -> np.ndarray:
    """Build 16x16 matrix of total base offered material (kg) across ecosystems."""
    mat = np.zeros((NUM_ECOSYSTEMS, NUM_ECOSYSTEMS), dtype=np.int64)
    np.add.at(mat, (tables.eco_from, tables.eco_to), tables.base_offer_kg)
    return mat


def compute_symbiosis_graph_summary(tables: AllPairsTables) -> SymbiosisGraphSummary:
    """Summarize the directed 16-ecosystem symbiosis graph."""
    offer_mat = build_ecosystem_offer_matrix(tables)
    compat_mat = build_ecosystem_flow_matrix(tables)

    intra_count = int(tables.same_eco.sum())
    cross_count = int((~tables.same_eco).sum())

    # Count cross-ecosystem pairs with strong compatibility (>= 5500 bp)
    strong_cross = 0
    for i in range(NUM_ECOSYSTEMS):
        for j in range(NUM_ECOSYSTEMS):
            if i != j and compat_mat[i, j] >= 5500.0:
                strong_cross += 1

    out_totals = offer_mat.sum(axis=1)
    in_totals = offer_mat.sum(axis=0)
    top_hub_idx = int(np.argmax(out_totals))
    top_sink_idx = int(np.argmax(in_totals))

    return SymbiosisGraphSummary(
        total_directed_edges=len(tables.pair_from),
        active_cross_eco_links=strong_cross,
        intra_eco_pair_count=intra_count,
        cross_eco_pair_count=cross_count,
        density_cross_eco=round(strong_cross / float(NUM_ECOSYSTEMS * (NUM_ECOSYSTEMS - 1)), 6),
        top_hub_ecosystem=ECOSYSTEMS[top_hub_idx].code,
        top_sink_ecosystem=ECOSYSTEMS[top_sink_idx].code,
        mean_compat_bp=round(float(tables.compat_bp.mean()), 3),
    )


def build_role_family_interaction_counts(role_indices: np.ndarray, pair_from: np.ndarray, pair_to: np.ndarray) -> np.ndarray:
    """Build 22x22 matrix of directed pair counts between role families."""
    fam_from = role_indices[pair_from] // 8
    fam_to = role_indices[pair_to] // 8
    mat = np.zeros((NUM_ROLE_FAMILIES, NUM_ROLE_FAMILIES), dtype=np.int64)
    np.add.at(mat, (fam_from, fam_to), 1)
    return mat


def verify_graph_conservation(offer_mat: np.ndarray) -> Dict[str, object]:
    """Verify row sums equal column sums total across the 16x16 offer matrix."""
    row_sum = int(offer_mat.sum(axis=1).sum())
    col_sum = int(offer_mat.sum(axis=0).sum())
    return {
        "row_total_kg": row_sum,
        "col_total_kg": col_sum,
        "balanced": row_sum == col_sum and row_sum > 0,
    }
