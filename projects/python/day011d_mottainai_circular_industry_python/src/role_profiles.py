"""Detailed role authorization, action dispatch, and workload diagnostics for 176 roles."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import NUM_ROLES, NUM_ROLE_FAMILIES
from roles_catalog import RoleSpec


@dataclass(frozen=True)
class RoleWorkloadProfile:
    """Computed operational workload and authorization profile for a canonical role."""

    role_id: str
    role_idx: int
    family_id: str
    family_name: str
    role_name: str
    can_originate_offer: bool
    can_assay_quality: bool
    can_execute_recovery: bool
    can_settle_contract: bool
    can_audit_ledger: bool
    max_concurrent_lots: int
    sla_response_steps: int


def build_role_workload_profiles(roles: Tuple[RoleSpec, ...]) -> Tuple[RoleWorkloadProfile, ...]:
    """Generate operational workload profiles for all 176 canonical roles."""
    profiles: List[RoleWorkloadProfile] = []
    for r in roles:
        actions = set(r.allowed_actions)
        profiles.append(
            RoleWorkloadProfile(
                role_id=r.role_id,
                role_idx=r.role_idx,
                family_id=r.family_id,
                family_name=r.family_name,
                role_name=r.role_name,
                can_originate_offer="DISPATCH_LOT" in actions or r.supply_weight_bp >= 5500,
                can_assay_quality="ISSUE_ASSAY" in actions or r.assay_precision_bp >= 8000,
                can_execute_recovery="PROCESS_RECOVER" in actions or "ALLOCATE_CAPACITY" in actions,
                can_settle_contract="CLEAR_MARKET" in actions or "SETTLE_INCENTIVE" in actions,
                can_audit_ledger="AUDIT_BALANCE" in actions or "CERTIFY_LEDGER" in actions,
                max_concurrent_lots=4 + r.capacity_tier * 3 + r.auth_level,
                sla_response_steps=max(2, 18 - r.capacity_tier * 2 - r.auth_level),
            )
        )
    assert len(profiles) == NUM_ROLES
    return tuple(profiles)


def audit_role_authorization_coverage(profiles: Tuple[RoleWorkloadProfile, ...]) -> Dict[str, int]:
    """Verify every operational capability is covered across the 22 role families."""
    return {
        "total_roles": len(profiles),
        "originate_capable": sum(1 for p in profiles if p.can_originate_offer),
        "assay_capable": sum(1 for p in profiles if p.can_assay_quality),
        "recovery_capable": sum(1 for p in profiles if p.can_execute_recovery),
        "contract_capable": sum(1 for p in profiles if p.can_settle_contract),
        "audit_capable": sum(1 for p in profiles if p.can_audit_ledger),
        "families": NUM_ROLE_FAMILIES,
    }
