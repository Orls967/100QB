"""Single evaluation function and QNT-11..14 vacuousness detector."""

from __future__ import annotations

import math
from typing import Any


VALID_STATUSES = ("tercapai", "sebagian", "belum tercapai", "hampa", "belum diketahui")


def check_vacuous(se: float, se_floor: float, t_stat: float, cohen_d: float) -> tuple[bool, str]:
    """Check QNT-14 vacuousness triggers: se < se_floor, |t_stat| > 1e3, or |cohen_d| > 50."""
    if se < se_floor:
        return True, f"se={se:.3e} < se_floor={se_floor:.3e}"
    if abs(t_stat) > 1e3:
        return True, f"|t_stat|={abs(t_stat):.3e} > 1e3"
    if abs(cohen_d) > 50.0:
        return True, f"|cohen_d|={abs(cohen_d):.3e} > 50"
    return False, ""


def evaluate_criterion(
    measured: float,
    threshold: float,
    cmp: str = "le",
    *,
    hi_threshold: float | None = None,
    partial_ok: bool = False,
    is_vacuous: bool = False,
) -> str:
    """Single QNT-11 evaluation function mapping measured & threshold to one of 5 valid statuses."""
    if math.isnan(measured) or math.isnan(threshold):
        return "belum diketahui"
    if is_vacuous:
        return "hampa"

    if cmp == "le":
        passed = measured <= threshold
    elif cmp == "ge":
        passed = measured >= threshold
    elif cmp == "eq":
        passed = measured == threshold
    elif cmp == "range":
        if hi_threshold is None or math.isnan(hi_threshold):
            return "belum diketahui"
        passed = threshold <= measured <= hi_threshold
    else:
        return "belum diketahui"

    if passed:
        return "tercapai"
    if partial_ok:
        return "sebagian"
    return "belum tercapai"


def summarize_criteria(criteria: list[dict[str, Any]]) -> dict[str, int]:
    """Compute criteria_summary strictly from evaluated criteria statuses (QNT-12)."""
    summary = {
        "total": len(criteria),
        "tercapai": 0,
        "sebagian": 0,
        "belum_tercapai": 0,
        "hampa": 0,
        "belum_diketahui": 0,
    }
    key_map = {
        "tercapai": "tercapai",
        "sebagian": "sebagian",
        "belum tercapai": "belum_tercapai",
        "hampa": "hampa",
        "belum diketahui": "belum_diketahui",
    }
    for c in criteria:
        st = c.get("status", "belum diketahui")
        summary[key_map.get(st, "belum_diketahui")] += 1
    return summary
