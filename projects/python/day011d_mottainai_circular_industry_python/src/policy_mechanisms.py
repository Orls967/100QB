"""Detailed policy mechanism models, cashflow ledgers, and equity redistribution."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import NUM_POLICIES
from policies import POLICY_SPECS, PolicyParams


@dataclass(frozen=True)
class PolicyCashflowLedger:
    """Synthetic fiscal & incentive cashflow breakdown for one policy."""

    policy_id: int
    policy_code: str
    subsidy_outlay_k: float
    disposal_fee_revenue_k: float
    admin_overhead_k: float
    net_public_balance_k: float
    effective_price_wedge_per_t: int


def compute_policy_cashflow(
    pol_id: int,
    useful_tonnes: float,
    rejected_tonnes: float,
) -> PolicyCashflowLedger:
    """Compute synthetic fiscal cashflow for a given policy and material throughput."""
    pol: PolicyParams = POLICY_SPECS[pol_id]
    sub_out = (useful_tonnes * pol.secondary_subsidy_per_t) / 1000.0
    fee_rev = (rejected_tonnes * pol.disposal_fee_per_t) / 1000.0
    admin_k = pol.admin_overhead_per_sc / 1000.0
    net_bal = fee_rev - sub_out - admin_k
    wedge = pol.secondary_subsidy_per_t + pol.disposal_fee_per_t
    return PolicyCashflowLedger(
        policy_id=pol.policy_id,
        policy_code=pol.code,
        subsidy_outlay_k=round(sub_out, 3),
        disposal_fee_revenue_k=round(fee_rev, 3),
        admin_overhead_k=round(admin_k, 3),
        net_public_balance_k=round(net_bal, 3),
        effective_price_wedge_per_t=wedge,
    )


def evaluate_all_9_policy_cashflows(useful_tonnes: float = 85_000.0, rejected_tonnes: float = 22_000.0) -> Tuple[PolicyCashflowLedger, ...]:
    """Compute cashflow ledgers for all 9 governance policies."""
    ledgers = tuple(compute_policy_cashflow(p, useful_tonnes, rejected_tonnes) for p in range(NUM_POLICIES))
    assert len(ledgers) == 9
    return ledgers
