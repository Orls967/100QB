"""Action dispatch engine and role-family negotiation handlers for all 22 families (176 roles)."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple

from config import NUM_ROLE_FAMILIES, NUM_ROLES
from roles_catalog import RoleSpec


@dataclass(frozen=True)
class RoleDispatchResult:
    """Result of executing a role-authorized circular symbiosis action."""

    from_role_id: str
    to_role_id: str
    action_type: str
    authorized: bool
    compat_bonus_bp: int
    assay_confidence_bp: int
    settlement_fee_per_t: int
    note: str


FAMILY_INTERACTION_PROTOCOLS: Tuple[Tuple[str, str, int, int], ...] = (
    ("F00", "OFFER_BYPRODUCT_LOT", 180, 12),
    ("F01", "AGGREGATE_PICKUP_ROUTE", 160, 15),
    ("F02", "OPTICAL_SORT_GRADE", 220, 18),
    ("F03", "ISSUE_CONTAM_ASSAY", 260, 22),
    ("F04", "PREPROCESS_CONDITION", 240, 20),
    ("F05", "REMAN_CORE_REBUILD", 290, 26),
    ("F06", "REPAIR_TRIAGE_RESTORE", 275, 24),
    ("F07", "SECONDARY_OFFTAKE_BUY", 310, 14),
    ("F08", "ALLOCATE_BUFFER_SLOT", 210, 11),
    ("F09", "DESIGN_DISASSEMBLY_SPEC", 195, 16),
    ("F10", "DISPATCH_BACKHAUL_CARGO", 230, 19),
    ("F11", "CLEAR_EXCHANGE_MATCH", 285, 13),
    ("F12", "EXECUTE_TAKEBACK_SLA", 255, 17),
    ("F13", "SETTLE_CIRCULAR_CREDIT", 245, 10),
    ("F14", "COUPLE_WASTE_HEAT_LOOP", 225, 15),
    ("F15", "RECLAIM_PROCESS_WATER", 235, 14),
    ("F16", "VERIFY_HAZARD_CONTAINMENT", 205, 21),
    ("F17", "CERTIFY_EPR_COMPLIANCE", 215, 16),
    ("F18", "RECONCILE_MASS_LEDGER", 265, 9),
    ("F19", "RECORD_IMPACT_TELEMETRY", 190, 8),
    ("F20", "SCHEDULE_ASSET_UPTIME", 200, 15),
    ("F21", "AUDIT_SYMBIOSIS_EXCHANGE", 270, 11),
)


def dispatch_role_interaction(from_role: RoleSpec, to_role: RoleSpec, action_type: str) -> RoleDispatchResult:
    """Evaluate authorization and protocol bonus for a directed role-to-role action."""
    fam_code, default_act, base_bonus, base_fee = FAMILY_INTERACTION_PROTOCOLS[from_role.family_idx]
    authorized = (action_type in from_role.allowed_actions) or (action_type == default_act)
    assay_conf = min(9950, (from_role.assay_precision_bp + to_role.assay_precision_bp) // 2)
    tier_adj = 40 if abs(from_role.capacity_tier - to_role.capacity_tier) <= 1 else -30
    compat_bonus = base_bonus + tier_adj if authorized else -400
    return RoleDispatchResult(
        from_role_id=from_role.role_id,
        to_role_id=to_role.role_id,
        action_type=action_type,
        authorized=authorized,
        compat_bonus_bp=compat_bonus,
        assay_confidence_bp=assay_conf,
        settlement_fee_per_t=base_fee,
        note=f"{fam_code}->{to_role.family_id}:{default_act}",
    )


def audit_all_22_family_protocols(roles: Tuple[RoleSpec, ...]) -> Dict[str, object]:
    """Verify every one of the 22 role families has a valid dispatch protocol."""
    assert len(FAMILY_INTERACTION_PROTOCOLS) == NUM_ROLE_FAMILIES
    results = []
    for f_idx in range(NUM_ROLE_FAMILIES):
        r_from = roles[f_idx * 8]
        r_to = roles[((f_idx + 5) % NUM_ROLE_FAMILIES) * 8]
        res = dispatch_role_interaction(r_from, r_to, "OFFER_FLOW")
        assert res.authorized is True
        results.append(res.note)
    return {
        "families_verified": len(results),
        "roles_total": len(roles),
        "sample_protocols": results[:5],
    }
