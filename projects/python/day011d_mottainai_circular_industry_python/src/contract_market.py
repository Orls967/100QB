"""Contract negotiation, escrow, take-back covenants, and clearing rules."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple

from config import CONTRACT_RULES, NUM_CONTRACT_RULE, VIRGIN_PRICE_REGIMES


@dataclass(frozen=True)
class ContractEvaluation:
    """Outcome of bilateral or multi-tier circular contract negotiation."""

    contract_rule_id: int
    rule_code: str
    accepted: bool
    net_secondary_cost_per_t: int
    virgin_benchmark_per_t: int
    escrow_deposit_per_t: int
    penalty_if_rejected_per_t: int
    search_cost_per_t: int
    reason: str


def evaluate_contract_negotiation(
    contract_rule_id: int,
    virgin_price_id: int,
    base_trans_cost: int,
    subsidy_per_t: int,
    disposal_fee_per_t: int,
    friction_reduction_bp: int,
    contam_ppm: int,
    tol_ppm: int,
) -> ContractEvaluation:
    """
    Evaluate a circular material contract deterministically.
    Returns acceptance status, net cost, escrow, and rejection reason if any.
    """
    rule_code, base_friction, _ = CONTRACT_RULES[contract_rule_id]
    _, vpr_mult_bp = VIRGIN_PRICE_REGIMES[virgin_price_id]

    eff_friction = (base_friction * max(0, 10_000 - friction_reduction_bp)) // 10_000
    net_sec = base_trans_cost + eff_friction - subsidy_per_t - (disposal_fee_per_t // 2)
    virgin_bench = ((base_trans_cost + 145) * vpr_mult_bp) // 10_000
    escrow = max(10, net_sec // 5) if contract_rule_id >= 1 else 0
    search_cost = 38 + disposal_fee_per_t

    if contam_ppm > tol_ppm:
        return ContractEvaluation(
            contract_rule_id=contract_rule_id,
            rule_code=rule_code,
            accepted=False,
            net_secondary_cost_per_t=net_sec,
            virgin_benchmark_per_t=virgin_bench,
            escrow_deposit_per_t=escrow,
            penalty_if_rejected_per_t=disposal_fee_per_t,
            search_cost_per_t=search_cost,
            reason="REJECT_CONTAMINATION_EXCEEDS_TOLERANCE",
        )

    if net_sec > virgin_bench + 60:
        return ContractEvaluation(
            contract_rule_id=contract_rule_id,
            rule_code=rule_code,
            accepted=False,
            net_secondary_cost_per_t=net_sec,
            virgin_benchmark_per_t=virgin_bench,
            escrow_deposit_per_t=escrow,
            penalty_if_rejected_per_t=disposal_fee_per_t,
            search_cost_per_t=search_cost,
            reason="REJECT_PRICE_ABOVE_VIRGIN_CAP",
        )

    return ContractEvaluation(
        contract_rule_id=contract_rule_id,
        rule_code=rule_code,
        accepted=True,
        net_secondary_cost_per_t=net_sec,
        virgin_benchmark_per_t=virgin_bench,
        escrow_deposit_per_t=escrow,
        penalty_if_rejected_per_t=0,
        search_cost_per_t=0,
        reason="ACCEPTED_CLEARED",
    )


def audit_contract_rules() -> Dict[str, object]:
    """Verify monotonicity of contract friction across CONT_0..CONT_3."""
    frictions = [CONTRACT_RULES[i][1] for i in range(NUM_CONTRACT_RULE)]
    strictly_decreasing = all(frictions[i] > frictions[i + 1] for i in range(len(frictions) - 1))
    f_accept = evaluate_contract_negotiation(3, 2, 120, 24, 32, 7500, 1200, 3000)
    f_reject_q = evaluate_contract_negotiation(0, 2, 120, 0, 0, 0, 3500, 3000)
    f_reject_p = evaluate_contract_negotiation(0, 0, 420, 0, 0, 0, 500, 3000)
    assert f_accept.accepted is True
    assert f_reject_q.accepted is False and f_reject_q.reason == "REJECT_CONTAMINATION_EXCEEDS_TOLERANCE"
    assert f_reject_p.accepted is False and f_reject_p.reason == "REJECT_PRICE_ABOVE_VIRGIN_CAP"
    return {
        "num_contract_rules": NUM_CONTRACT_RULE,
        "frictions_monotonic": strictly_decreasing,
        "fixture_accept": f_accept.reason,
        "fixture_reject_qual": f_reject_q.reason,
        "fixture_reject_price": f_reject_p.reason,
    }
