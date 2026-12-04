"""Core Logos domain model: directed language-pair bipartite graph, disruptions, and policies."""

from __future__ import annotations

from dataclasses import dataclass
import numpy as np

from .registry import NUM_LANG_PAIRS


@dataclass(frozen=True)
class DisruptionProfile:
    dis_id: int
    code: str
    amplitude: float
    duration: int
    start_step: int
    single_pair_only: bool
    rare_wave: bool
    rev_cap_mult: float
    train_win_mult: float
    svc_cap_mult: float
    complexity_ramp: float
    routing_delay: float


DISRUPTIONS = (
    DisruptionProfile(0, "D0_Nominal", 1.00, 0, 0, False, False, 1.00, 1.00, 1.00, 0.00, 0.0),
    DisruptionProfile(1, "D1_SinglePairBurst", 2.40, 40, 140, True, False, 1.00, 1.00, 1.00, 0.02, 0.0),
    DisruptionProfile(2, "D2_RarePairWave", 2.10, 110, 110, False, True, 0.95, 1.00, 1.00, 0.05, 0.2),
    DisruptionProfile(3, "D3_SustainedIntake", 1.45, 260, 80, False, False, 0.95, 1.00, 0.95, 0.04, 0.1),
    DisruptionProfile(4, "D4_ReviewerOutage", 1.05, 150, 160, False, False, 0.50, 1.00, 1.00, 0.00, 0.4),
    DisruptionProfile(5, "D5_TrainingWindowLoss", 1.05, 140, 120, False, False, 1.00, 0.15, 1.00, 0.00, 0.0),
    DisruptionProfile(6, "D6_ScheduleOverlap", 1.15, 160, 180, False, False, 0.85, 0.90, 0.68, 0.00, 0.2),
    DisruptionProfile(7, "D7_ComplexitySpike", 1.10, 240, 90, False, False, 0.90, 1.00, 0.95, 0.35, 0.3),
    DisruptionProfile(8, "D8_RoutingLatency", 1.10, 130, 200, False, False, 0.92, 1.00, 0.95, 0.02, 3.5),
    DisruptionProfile(9, "D9_CompoundQueueShock", 1.90, 140, 150, False, True, 0.55, 0.80, 0.82, 0.12, 1.2),
)

DEMAND_PATTERNS = ("DEM_0_Balanced", "DEM_1_TruncatedZipfPareto", "DEM_2_DeterministicBurst")
CAPACITY_LEVELS = (0.78, 1.22)  # CAP_0_Tight, CAP_1_Loose
MATCHING_RULES = ("RULE_0_FIFO", "RULE_1_HighestCompetency", "RULE_2_CapacityBoundedEscalation")


@dataclass(frozen=True)
class PolicyConfig:
    pol_id: int
    code: str
    rare_train_boost: float
    extra_train_effort: float
    blind_review_boost: float
    review_flag_thresh_add: float
    cross_pair_flex: float
    coord_cost_tick: float
    specialist_bias: float
    batch_throughput_mult: float
    batch_wait_pen_tick: float
    term_mem_quality_bonus: float
    term_stale_pen: float
    reviewer_reserve_add: int
    shared_cap_ceiling: float


POLICIES = (
    PolicyConfig(0, "POL_0_Control", 1.0, 0.00, 0.00, 0.00, 0.00, 0.0, 0.00, 1.00, 0.0, 0.00, 0.00, 0, 2.0),
    PolicyConfig(1, "POL_1_TargetedRareTraining", 2.2, 0.18, 0.00, 0.00, 0.00, 0.2, 0.00, 0.96, 0.2, 0.00, 0.00, 0, 2.0),
    PolicyConfig(2, "POL_2_BlindRiskReview", 1.0, 0.00, 0.32, 0.10, 0.00, 0.3, 0.00, 0.98, 0.4, 0.00, 0.00, 0, 2.0),
    PolicyConfig(3, "POL_3_FlexibleCrossPairPool", 1.0, 0.00, 0.00, 0.00, 0.28, 1.1, 0.00, 1.06, 0.6, 0.00, 0.00, 0, 2.0),
    PolicyConfig(4, "POL_4_SpecialistFirst", 1.0, 0.00, 0.04, -0.02, -0.05, 0.2, 0.22, 0.95, 0.9, 0.00, 0.00, 0, 2.0),
    PolicyConfig(5, "POL_5_DocumentBatching", 1.0, 0.00, 0.00, 0.00, 0.00, 0.1, 0.00, 1.24, 1.8, 0.00, 0.00, 0, 2.0),
    PolicyConfig(6, "POL_6_TerminologyMemory", 1.0, 0.00, 0.05, 0.00, 0.00, 0.1, 0.00, 1.04, 0.1, 0.08, 0.03, 0, 2.0),
    PolicyConfig(7, "POL_7_ReviewerReserve", 1.0, 0.00, 0.14, 0.03, 0.00, 0.2, 0.00, 0.97, 0.0, 0.00, 0.00, 4, 2.0),
    PolicyConfig(8, "POL_8_BalancedPackage", 1.7, 0.12, 0.20, 0.06, 0.00, 0.3, 0.00, 0.97, 0.4, 0.00, 0.00, 1, 1.08),
)


@dataclass
class RequestLedger:
    opened: int = 0
    completed: int = 0
    model_rejected: int = 0
    model_cancelled: int = 0
    backlog_end: int = 0

    def residual(self) -> int:
        return self.opened - (self.completed + self.model_rejected + self.model_cancelled + self.backlog_end)


def generate_language_pair_demands(
    rng: np.random.Generator,
    base_rate: float,
    demand_pat_idx: int,
    step: int,
    dis: DisruptionProfile,
    in_dis: bool,
) -> np.ndarray:
    """Generate per-language-pair synthetic request counts (length 12) for one tick."""
    if demand_pat_idx == 0:  # DEM_0_Balanced
        weights = np.ones(NUM_LANG_PAIRS, dtype=np.float64) / NUM_LANG_PAIRS
    elif demand_pat_idx == 1:  # DEM_1_TruncatedZipfPareto
        ranks = np.arange(1, NUM_LANG_PAIRS + 1, dtype=np.float64)
        weights = 1.0 / np.power(ranks, 1.35)
        weights /= np.sum(weights)
    else:  # DEM_2_DeterministicBurst
        weights = np.full(NUM_LANG_PAIRS, 0.5 / NUM_LANG_PAIRS, dtype=np.float64)
        hot = (step // 15) % NUM_LANG_PAIRS
        weights[hot] += 0.5

    amp = dis.amplitude if in_dis else 1.0
    if in_dis and dis.single_pair_only:
        weights = weights.copy()
        weights[3] *= amp
        weights /= np.sum(weights)
    elif in_dis and dis.rare_wave:
        weights = weights.copy()
        weights[8:] *= amp
        weights /= np.sum(weights)

    lam_vec = base_rate * amp * weights
    return rng.poisson(lam_vec)


def BuildDirectedLanguagePairGraph(
    demands: np.ndarray,
    backlog_by_pair: np.ndarray,
    pair_caps: np.ndarray,
    pair_comps: np.ndarray,
    pol: PolicyConfig,
    rule_idx: int,
    doc_complexity: float,
    ledger: RequestLedger,
) -> tuple[np.ndarray, int, float, int, float]:
    """Match directed language-pair requests to competent, available translator capacity.

    Returns (new_backlog_by_pair, completed_now, mean_first_pass_quality, flagged_for_review, req_wait_tick).
    """
    new_opened = int(np.sum(demands))
    ledger.opened += new_opened
    due = backlog_by_pair + demands
    total_due = int(np.sum(due))
    if total_due <= 0:
        return np.zeros(NUM_LANG_PAIRS, dtype=np.int32), 0, float(np.mean(pair_comps)), 0, 1.0

    # Flexible cross-pair pool shifts excess capacity from high-competency pairs
    eff_caps = pair_caps.astype(np.float64) * pol.batch_throughput_mult
    if pol.cross_pair_flex > 0.0:
        eligible = pair_comps >= 0.58
        pool_add = float(np.sum(eff_caps[eligible])) * pol.cross_pair_flex / NUM_LANG_PAIRS
        eff_caps = eff_caps * (1.0 - 0.5 * pol.cross_pair_flex) + pool_add

    if rule_idx == 1:  # RULE_1_HighestCompetency
        eff_caps *= (0.85 + 0.30 * pair_comps)

    cap_int = np.maximum(0, np.rint(eff_caps).astype(np.int32))
    served = np.minimum(due, cap_int)
    rem = due - served

    completed_now = int(np.sum(served))
    ledger.completed += completed_now

    # Rejections & cancellations on remaining excess backlog
    rejected_vec = np.where(rem > 5, rem // 7, 0)
    rem -= rejected_vec
    cancelled_vec = np.where(rem > 4, rem // 6, 0)
    rem -= cancelled_vec

    ledger.model_rejected += int(np.sum(rejected_vec))
    ledger.model_cancelled += int(np.sum(cancelled_vec))

    # First-pass quality depends on matched pair competency, doc complexity, and terminology memory
    if completed_now > 0:
        w_comp = float(np.sum(served * pair_comps) / completed_now)
    else:
        w_comp = float(np.mean(pair_comps))
    repeat_ratio = float(np.sum(demands[:4])) / max(1.0, float(np.sum(demands)))
    spec_gain = pol.specialist_bias * max(0.02, 1.0 - w_comp) * 0.45
    term_gain = pol.term_mem_quality_bonus * (0.40 + 0.60 * repeat_ratio) - pol.term_stale_pen * doc_complexity
    fp_q = min(
        0.99,
        max(
            0.05,
            w_comp
            + spec_gain
            + term_gain
            - 0.22 * doc_complexity,
        ),
    )

    thresh = 0.72 + pol.review_flag_thresh_add
    flagged = int(np.rint(completed_now * max(0.05, min(0.95, thresh - fp_q + 0.30))))
    if flagged > completed_now:
        flagged = completed_now

    wait_tick = 1.0 + 1.4 * (float(np.sum(rem)) / max(1.0, float(np.sum(cap_int)))) + pol.batch_wait_pen_tick + pol.coord_cost_tick
    return rem.astype(np.int32), completed_now, fp_q, flagged, wait_tick
