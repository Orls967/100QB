"""Runtime registry for 330 canonical roles, 30 ecosystems, and 1,020 entities."""

from __future__ import annotations

from dataclasses import dataclass
import numpy as np

NUM_ENTITIES = 1020
NUM_ROLES = 330
NUM_ROLE_FAMILIES = 22
ROLES_PER_FAMILY = 15
NUM_ECOSYSTEMS = 30
ENTITIES_PER_ECO = 34
NUM_LANG_PAIRS = 12
NUM_STEPS = 630
NUM_STAGES = 165
DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1)  # 1,039,380

ROLE_FAMILIES = (
    "IntakeTriage", "LanguagePairRouter", "MatchingDispatcher", "CompetencyAssessor",
    "TrainingCoach", "CourtInterpreter", "HealthInterpreter", "SchoolLiaison",
    "DocumentTranslator", "TerminologyCurator", "BlindReviewer", "SecondReviewer",
    "CorrectionEditor", "ShiftScheduler", "CapacityPlanner", "DisruptionMonitor",
    "AuditVerifier", "LedgerAccountant", "FederationCoordinator", "RarePairSpecialist",
    "CaptioningOperator", "GlossaryAuditor",
)

ECOSYSTEM_NAMES = (
    "E00_CourtInterpreters", "E01_HealthInterpreters", "E02_SchoolLiaison", "E03_DocumentOffices",
    "E04_LanguagePairRegistries", "E05_InterpreterTrainingLabs", "E06_CompetencyPracticeCells",
    "E07_TerminologyMemoryStores", "E08_BlindReviewPools", "E09_SecondReviewerCells",
    "E10_RarePairReserves", "E11_RemoteSessionNodes", "E12_ConferenceSessionCells",
    "E13_CommunityIntakeDesks", "E14_DocumentComplexityUnits", "E15_QueueTriageNodes",
    "E16_DialectCoverageCells", "E17_ShiftSchedulingPools", "E18_CrossPairRelayCells",
    "E19_GlossaryAuditDesks", "E20_QualitySamplingUnits", "E21_CaptionTransferQueues",
    "E22_InterpretingCalendarCells", "E23_TrainingSimulationRooms", "E24_RequestRoutingHubs",
    "E25_CapacityLedgerNodes", "E26_ReviewRecoveryDesks", "E27_TranscriptCorrectionCells",
    "E28_LanguageDemandBuffers", "E29_ServiceMetricsCells",
)


@dataclass(frozen=True)
class Role:
    role_id: int
    family_id: int
    code: str
    name: str
    jobdesk: str
    auth_tier: int
    action: str


@dataclass(frozen=True)
class Ecosystem:
    eco_id: int
    name: str
    is_core_s10: bool
    base_arrival: float
    doc_complexity_mean: float
    review_thresh: float
    training_eff: float
    service_cap_base: int
    review_cap_base: int
    rare_pair_bias: float
    repeat_doc_share: float
    benchmark_target: float


@dataclass
class Registry:
    roles: list[Role]
    ecosystems: list[Ecosystem]
    ent_role_id: np.ndarray
    ent_eco_id: np.ndarray
    ent_lang_pair: np.ndarray
    ent_sec_pair: np.ndarray
    ent_beta_a: np.ndarray
    ent_beta_b: np.ndarray
    ent_is_reviewer: np.ndarray
    ent_base_cap: np.ndarray


def build_registry() -> Registry:
    """Build the deterministic 330-role, 30-ecosystem, 1,020-entity S10 registry."""
    roles: list[Role] = []
    for f_idx, fam in enumerate(ROLE_FAMILIES):
        for s_idx in range(ROLES_PER_FAMILY):
            rid = f_idx * ROLES_PER_FAMILY + s_idx
            auth = (f_idx + s_idx) % 4
            roles.append(
                Role(
                    role_id=rid,
                    family_id=f_idx,
                    code=f"ROL_{rid:03d}",
                    name=f"{fam}_T{auth}_S{s_idx:02d}",
                    jobdesk=f"S10 synthetic {fam} duty slot {s_idx:02d} auth {auth}",
                    auth_tier=auth,
                    action=f"ACT_{fam}_{s_idx:02d}",
                )
            )

    ecosystems: list[Ecosystem] = []
    for e_idx, ename in enumerate(ECOSYSTEM_NAMES):
        ecosystems.append(
            Ecosystem(
                eco_id=e_idx,
                name=ename,
                is_core_s10=(e_idx < 4),
                base_arrival=5.2 + 0.28 * (e_idx % 7) + 0.08 * e_idx,
                doc_complexity_mean=0.30 + 0.03 * (e_idx % 8),
                review_thresh=0.66 + 0.015 * (e_idx % 6),
                training_eff=0.11 + 0.012 * (e_idx % 5),
                service_cap_base=5 + (e_idx % 4),
                review_cap_base=2 + (e_idx % 3),
                rare_pair_bias=0.14 + 0.02 * (e_idx % 6),
                repeat_doc_share=0.22 + 0.04 * (e_idx % 5),
                benchmark_target=0.72 + 0.005 * e_idx,
            )
        )

    idx = np.arange(NUM_ENTITIES, dtype=np.int32)
    ent_role_id = idx % NUM_ROLES
    ent_eco_id = idx // ENTITIES_PER_ECO
    local_idx = idx % ENTITIES_PER_ECO
    ent_lang_pair = (idx * 5 + ent_eco_id) % NUM_LANG_PAIRS
    ent_sec_pair = (ent_lang_pair + 1 + (local_idx % 3)) % NUM_LANG_PAIRS
    ent_beta_a = 2.0 + 0.45 * (local_idx % 6)
    ent_beta_b = 1.6 + 0.35 * ((ent_lang_pair + local_idx) % 5)
    ent_is_reviewer = (local_idx >= 24).astype(np.uint8)
    ent_base_cap = (1 + (local_idx % 2)).astype(np.int32)

    return Registry(
        roles=roles,
        ecosystems=ecosystems,
        ent_role_id=ent_role_id,
        ent_eco_id=ent_eco_id,
        ent_lang_pair=ent_lang_pair,
        ent_sec_pair=ent_sec_pair,
        ent_beta_a=ent_beta_a,
        ent_beta_b=ent_beta_b,
        ent_is_reviewer=ent_is_reviewer,
        ent_base_cap=ent_base_cap,
    )


def audit_registry(reg: Registry) -> tuple[int, int, int, int]:
    """Return (unused_roles, min_role_count, dup_jobdesks, eco_mismatch)."""
    role_counts = np.bincount(reg.ent_role_id, minlength=NUM_ROLES)
    eco_counts = np.bincount(reg.ent_eco_id, minlength=NUM_ECOSYSTEMS)
    unused_roles = int(np.sum(role_counts == 0))
    min_role_count = int(np.min(role_counts))
    jobdesks = {r.jobdesk for r in reg.roles}
    dup_jobdesks = NUM_ROLES - len(jobdesks)
    eco_mismatch = int(np.sum(eco_counts != ENTITIES_PER_ECO))
    return unused_roles, min_role_count, dup_jobdesks, eco_mismatch
