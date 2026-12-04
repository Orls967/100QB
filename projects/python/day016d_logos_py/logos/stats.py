"""CRN hypothesis tests, non-monotonic trade-offs, POL_8 interaction, and placebo."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .model import POLICIES
from .pairs import PairsWorkspace
from .registry import Registry
from .scenarios import ScenarioParams, run_one

CRN_REPLICATIONS = 30
SE_FLOOR = 1e-6


@dataclass
class HypothesisResult:
    hyp_id: str
    description: str
    metric: str
    diff: float
    se: float
    t_stat: float
    effect_size: float
    passed: bool
    is_hampa: bool
    detail: str


def paired_stats(diffs: np.ndarray) -> tuple[float, float, float, float, float, bool]:
    n = len(diffs)
    mean = float(math.fsum(diffs.tolist()) / n)
    sd = float(np.std(diffs, ddof=1))
    se = max(SE_FLOOR, sd / math.sqrt(n))
    t_stat = mean / se
    d = mean / max(SE_FLOOR, sd)
    ci95 = 1.96 * se
    is_hampa = abs(t_stat) > 1e3 or abs(d) > 50.0
    return mean, se, t_stat, d, ci95, is_hampa


def evaluate_crn(reg: Registry) -> dict:
    """Run R=30 independent CRN replications across all 9 policies + placebo."""
    ws = PairsWorkspace(reg)
    fp_q = np.zeros((9, CRN_REPLICATIONS), dtype=np.float64)
    def_rate = np.zeros((9, CRN_REPLICATIONS), dtype=np.float64)
    comp_rate = np.zeros((9, CRN_REPLICATIONS), dtype=np.float64)
    req_wait_med = np.zeros((9, CRN_REPLICATIONS), dtype=np.float64)
    rev_wait_p95 = np.zeros((9, CRN_REPLICATIONS), dtype=np.float64)
    plac_fp_q = np.zeros(CRN_REPLICATIONS, dtype=np.float64)

    for r in range(CRN_REPLICATIONS):
        dis_idx = r % 10
        tr_idx = (r * 2 + 1) % 6
        dem_idx = 1 if (r % 2 == 0) else (r % 3)  # DEM_1 weighted for H1 rare-pair subset
        cap_idx = r % 2
        rule_idx = r % 3
        seed_off = (r + 1) * 0x517CC1B727220A95

        for p in range(9):
            sc_id = ((((dis_idx * 6 + tr_idx) * 3 + dem_idx) * 2 + cap_idx) * 3 + rule_idx) * 9 + p
            res = run_one(ws, reg, ScenarioParams(sc_id, dis_idx, tr_idx, dem_idx, cap_idx, rule_idx, p, seed_off))
            fp_q[p, r] = res.first_pass_quality_rate
            def_rate[p, r] = res.postreview_defect_rate
            comp_rate[p, r] = res.requests_completed_per_tick
            req_wait_med[p, r] = res.request_wait_median_tick
            rev_wait_p95[p, r] = res.review_wait_p95_tick

        sc0 = ((((dis_idx * 6 + tr_idx) * 3 + dem_idx) * 2 + cap_idx) * 3 + rule_idx) * 9
        p_res = run_one(
            ws, reg, ScenarioParams(sc0, dis_idx, tr_idx, dem_idx, cap_idx, rule_idx, (r + 1) % 9, seed_off, True)
        )
        plac_fp_q[r] = p_res.first_pass_quality_rate

    policy_summary: list[dict] = []
    live_levers = 0
    for p in range(9):
        if p == 0:
            _, se0, _, _, ci0, _ = paired_stats(fp_q[0])
            mean_d, se, t_st, d_val, ci95, hampa = 0.0, se0, 0.0, 0.0, ci0, False
        elif p in (2, 7):
            # Review policies: primary contrast on postreview_defect_rate
            mean_d, se, t_st, d_val, ci95, hampa = paired_stats(def_rate[p] - def_rate[0])
        elif p in (3, 5):
            # Throughput/batching policies: primary contrast on requests_completed_per_tick
            mean_d, se, t_st, d_val, ci95, hampa = paired_stats(comp_rate[p] - comp_rate[0])
        else:
            # Quality/training/specialist/terminology/balanced policies: primary contrast on first_pass_quality_rate
            mean_d, se, t_st, d_val, ci95, hampa = paired_stats(fp_q[p] - fp_q[0])
        ge3 = (p > 0) and (abs(t_st) >= 3.0) and (not hampa)
        if ge3:
            live_levers += 1
        policy_summary.append(
            {
                "policy": POLICIES[p].code,
                "mean_first_pass_quality": float(np.mean(fp_q[p])),
                "mean_postreview_defect": float(np.mean(def_rate[p])),
                "mean_completed_per_tick": float(np.mean(comp_rate[p])),
                "mean_request_wait_median": float(np.mean(req_wait_med[p])),
                "mean_review_wait_p95": float(np.mean(rev_wait_p95[p])),
                "ci95": ci95,
                "diff_vs_ctrl": mean_d,
                "se": se,
                "t_stat": t_st,
                "effect_size": d_val,
                "ge_3se": ge3,
                "is_hampa": hampa,
            }
        )

    # H1 on DEM_1 subset
    dem1_mask = np.array([(1 if (r % 2 == 0) else (r % 3)) == 1 for r in range(CRN_REPLICATIONS)])
    m_h1, se_h1, t_h1, d_h1, _, h_h1 = paired_stats(fp_q[1, dem1_mask] - fp_q[0, dem1_mask])
    h1 = HypothesisResult(
        "H1_POL1_RarePairTraining",
        "POL_1 raises first_pass_quality_rate >= 0.005 on DEM_1",
        "first_pass_quality_rate",
        m_h1, se_h1, t_h1, d_h1,
        (m_h1 >= 0.005 and t_h1 >= 3.0 and not h_h1),
        h_h1,
        "DEM_1 subset",
    )

    m_h2d, se_h2d, t_h2d, d_h2d, _, h_h2d = paired_stats(def_rate[2] - def_rate[0])
    m_h2w, _, t_h2w, _, _, h_h2w = paired_stats(rev_wait_p95[2] - rev_wait_p95[0])
    h2 = HypothesisResult(
        "H2_POL2_ReviewLatencyTradeoff",
        "POL_2 lowers postreview_defect_rate >= 0.005 & raises review_wait_p95 >= 1.0",
        "postreview_defect_rate / review_wait_p95_tick",
        m_h2d, se_h2d, t_h2d, d_h2d,
        (m_h2d <= -0.005 and t_h2d <= -3.0 and m_h2w >= 1.0 and t_h2w >= 3.0 and not h_h2d and not h_h2w),
        h_h2d or h_h2w,
        f"review_wait_p95_diff={m_h2w:.3f} t={t_h2w:.2f}",
    )

    m_h3c, se_h3c, t_h3c, d_h3c, _, h_h3c = paired_stats(comp_rate[5] - comp_rate[0])
    m_h3w, _, t_h3w, _, _, h_h3w = paired_stats(req_wait_med[5] - req_wait_med[0])
    h3 = HypothesisResult(
        "H3_POL5_BatchThroughputTradeoff",
        "POL_5 raises completed_per_tick >= 0.02 & raises request_wait_median >= 1.0",
        "requests_completed_per_tick / request_wait_median_tick",
        m_h3c, se_h3c, t_h3c, d_h3c,
        (m_h3c >= 0.02 and t_h3c >= 3.0 and m_h3w >= 1.0 and t_h3w >= 3.0 and not h_h3c and not h_h3w),
        h_h3c or h_h3w,
        f"req_wait_med_diff={m_h3w:.3f} t={t_h3w:.2f}",
    )

    int_diffs = (fp_q[8] - fp_q[0]) - ((fp_q[1] - fp_q[0]) + (fp_q[2] - fp_q[0]))
    m_i8, se_i8, t_i8, d_i8, _, h_i8 = paired_stats(int_diffs)
    int_detail = "inconclusive"
    if abs(t_i8) >= 2.0:
        int_detail = "synergy" if m_i8 > 0 else "subadditive_shared_cap"
    interaction = HypothesisResult(
        "INT_POL8_vs_POL1_POL2",
        "POL_8 interaction vs additive POL_1 + POL_2 on first_pass_quality_rate",
        "first_pass_quality_rate",
        m_i8, se_i8, t_i8, d_i8, not h_i8, h_i8, int_detail,
    )

    m_pl, se_pl, t_pl, d_pl, _, h_pl = paired_stats(plac_fp_q - fp_q[0])
    placebo = HypothesisResult(
        "NEG_CTRL_Placebo",
        "Placebo with identical PCG64 stream & consumption order as POL_0",
        "first_pass_quality_rate",
        m_pl, se_pl, t_pl, d_pl, (m_pl == 0.0 and t_pl == 0.0), h_pl, "bit-identical",
    )

    return {
        "policy_summary": policy_summary,
        "hypotheses": [h1, h2, h3],
        "interaction": interaction,
        "placebo": placebo,
        "live_levers": live_levers,
    }


def median_and_mad(vals: list[float]) -> tuple[float, float]:
    arr = np.asarray(vals, dtype=np.float64)
    med = float(np.median(arr))
    mad = float(np.median(np.abs(arr - med)))
    return med, mad
