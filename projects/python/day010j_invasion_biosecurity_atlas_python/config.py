"""Canonical constants, 4 ecosystems, 16 roles (from day010i), and 16,384 factorial factors."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Tuple

N_ECOS: int = 4
N_ROLES: int = 16
N_BASELINE: int = 128
N_EXTRA: int = 64
N_ENTITIES: int = 192
ENTITIES_PER_ECO: int = 48
BASE_ENTITIES_PER_ECO: int = 32
EXTRA_PER_ECO: int = 16
N_STEPS: int = 128

ECO_MANGROVE: int = 0
ECO_SEAGRASS: int = 1
ECO_CORAL: int = 2
ECO_FOREST: int = 3

ROLE_PRODUCER: int = 0
ROLE_HABITAT_BUILDER: int = 1
ROLE_POLLINATOR: int = 2
ROLE_SEED_DISPERSER: int = 3
ROLE_GRAZER: int = 4
ROLE_FILTER_FEEDER: int = 5
ROLE_PLANKTIVORE: int = 6
ROLE_DETRITIVORE: int = 7
ROLE_DECOMPOSER: int = 8
ROLE_PREY: int = 9
ROLE_OMNIVORE: int = 10
ROLE_MESOPREDATOR: int = 11
ROLE_PREDATOR: int = 12
ROLE_APEX_PREDATOR: int = 13
ROLE_ECOSYSTEM_ENGINEER: int = 14
ROLE_NUTRIENT_TRANSPORT: int = 15


@dataclass(frozen=True)
class EcosystemSpec:
    id: int
    code: str
    slug: str
    name: str
    base_cap_fp: int
    biotic_resist_fp: int
    pathway_risk_fp: int
    target_name: str
    benchmark_target_fp: int


ECOSYSTEMS: Tuple[EcosystemSpec, ...] = (
    EcosystemSpec(
        0,
        "MANGROVE",
        "mangrove",
        "Muara Mangrove",
        3_600_000,
        5800,
        7200,
        "invasion_spread",
        2500,
    ),
    EcosystemSpec(
        1,
        "SEAGRASS",
        "seagrass",
        "Padang Lamun",
        3_200_000,
        5200,
        6800,
        "surviving_seagrass_cover",
        7800,
    ),
    EcosystemSpec(
        2,
        "CORAL",
        "coral",
        "Terumbu Karang",
        3_400_000,
        4900,
        7500,
        "invader_establishment",
        3000,
    ),
    EcosystemSpec(
        3,
        "COASTAL_FOREST",
        "coastal_forest",
        "Hutan Pesisir",
        4_000_000,
        6200,
        6000,
        "invaded_node_area",
        2200,
    ),
)


@dataclass(frozen=True)
class RoleSpec:
    id: int
    code: str
    jobdesk: str
    can_migrate: bool
    is_wator_baseline: bool
    wator_origin: str
    growth_fp: int
    mort_fp: int
    interact_mask: int


def _m(*roles: int) -> int:
    mask = 0
    for r in roles:
        mask |= 1 << r
    return mask


ROLES: Tuple[RoleSpec, ...] = (
    RoleSpec(
        0,
        "PRODUCER",
        "Menghasilkan biomassa autotrof sintetis dari nutrien tersedia",
        False,
        False,
        "extension",
        1450,
        220,
        0,
    ),
    RoleSpec(
        1,
        "HABITAT_BUILDER",
        "Membentuk struktur habitat persisten yang menaikkan daya dukung lokal",
        False,
        False,
        "extension",
        850,
        140,
        0,
    ),
    RoleSpec(
        2,
        "POLLINATOR",
        "Memindahkan serbuk sari untuk mendukung laju reproduksi produsen pesisir",
        True,
        False,
        "extension",
        620,
        310,
        _m(ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
    )),
    RoleSpec(
        3,
        "SEED_DISPERSER",
        "Memindahkan benih atau propagul antarlokasi untuk pemulihan kanopi dan muara",
        True,
        False,
        "extension",
        580,
        290,
        _m(ROLE_PRODUCER,
        ROLE_HABITAT_BUILDER,
    )),
    RoleSpec(
        4,
        "GRAZER",
        "Mengonsumsi produsen dan mengendalikan dominasi alga atau biomassa berlebih",
        False,
        False,
        "extension",
        740,
        340,
        _m(ROLE_PRODUCER,
    )),
    RoleSpec(
        5,
        "FILTER_FEEDER",
        "Menyaring partikel tersuspensi dan detritus halus dari kolom perairan",
        False,
        False,
        "extension",
        680,
        280,
        _m(ROLE_PLANKTIVORE,
    )),
    RoleSpec(
        6,
        "PLANKTIVORE",
        "Memindahkan biomassa plankton dan nutrien mikro ke tingkat trofik menengah",
        True,
        False,
        "extension",
        780,
        360,
        _m(ROLE_PRODUCER,
    )),
    RoleSpec(
        7,
        "DETRITIVORE",
        "Memakan detritus organik dan mempercepat penguraian mekanis",
        False,
        False,
        "extension",
        640,
        270,
        0,
    ),
    RoleSpec(
        8,
        "DECOMPOSER",
        "Mengembalikan detritus organik menjadi nutrien tersedia bagi produsen",
        False,
        False,
        "extension",
        720,
        250,
        0,
    ),
    RoleSpec(
        9,
        "PREY",
        "Baseline ikan Wa-Tor: bereproduksi cepat dari produsen dan menjadi sumber energi pemangsa",
        True,
        True,
        "day008b_fish",
        960,
        350,
        _m(ROLE_PRODUCER,
        ROLE_PLANKTIVORE,
    )),
    RoleSpec(
        10,
        "OMNIVORE",
        "Mengonsumsi produsen dan mangsa kecil sesuai aturan interaksi trofik",
        True,
        False,
        "extension",
        650,
        310,
        _m(ROLE_PRODUCER,
        ROLE_GRAZER,
        ROLE_DETRITIVORE,
        ROLE_PREY,
    )),
    RoleSpec(
        11,
        "MESOPREDATOR",
        "Memangsa kelompok mangsa menengah dan dikendalikan oleh predator puncak",
        True,
        False,
        "extension",
        540,
        330,
        _m(ROLE_GRAZER,
        ROLE_PLANKTIVORE,
        ROLE_PREY,
        ROLE_FILTER_FEEDER,
    )),
    RoleSpec(
        12,
        "PREDATOR",
        "Baseline hiu Wa-Tor: memangsa ikan/mangsa untuk kendali populasi dan mati bila energi habis",
        True,
        True,
        "day008b_shark",
        480,
        410,
        _m(ROLE_PREY,
        ROLE_GRAZER,
        ROLE_PLANKTIVORE,
        ROLE_OMNIVORE,
    )),
    RoleSpec(
        13,
        "APEX_PREDATOR",
        "Memberi kendali top-down pada mesopredator dan predator di seluruh jaringan trofik",
        True,
        False,
        "extension",
        360,
        290,
        _m(ROLE_MESOPREDATOR,
        ROLE_PREDATOR,
        ROLE_OMNIVORE,
    )),
    RoleSpec(
        14,
        "ECOSYSTEM_ENGINEER",
        "Mengubah sedimen dan stabilitas fisik substrat tanpa membangun struktur karang/kanopi utama",
        False,
        False,
        "extension",
        520,
        210,
        0,
    ),
    RoleSpec(
        15,
        "NUTRIENT_TRANSPORTER",
        "Memindahkan nutrien antarekosistem melalui migrasi lintas koridor",
        True,
        False,
        "extension",
        510,
        280,
        _m(ROLE_PRODUCER,
        ROLE_PLANKTIVORE,
    )),
)


@dataclass(frozen=True)
class IntroPatternSpec:
    id: int
    code: str
    entry_step: int
    propagule_fp: int
    target_eco: int
    reinvasion_rate_fp: int


INTRO_PATTERNS: Tuple[IntroPatternSpec, ...] = (
    IntroPatternSpec(
        0,
        "P0_ZeroIntro",
        999,
        0,
        -1,
        0,
    ),
    IntroPatternSpec(
        1,
        "P1_SingleEstuary",
        12,
        4500,
        0,
        150,
    ),
    IntroPatternSpec(
        2,
        "P2_SeagrassCompetitor",
        16,
        5200,
        1,
        200,
    ),
    IntroPatternSpec(
        3,
        "P3_CoralGrazerWave",
        14,
        5800,
        2,
        240,
    ),
    IntroPatternSpec(
        4,
        "P4_ForestPestPulse",
        18,
        5000,
        3,
        180,
    ),
    IntroPatternSpec(
        5,
        "P5_DualMarineHub",
        10,
        6200,
        1,
        300,
    ),
    IntroPatternSpec(
        6,
        "P6_ArchipelagoPulse",
        8,
        7200,
        -1,
        350,
    ),
    IntroPatternSpec(
        7,
        "P7_ChronicBallast",
        6,
        8500,
        -1,
        550,
    ),
)


@dataclass(frozen=True)
class EnvRegimeSpec:
    id: int
    code: str
    invasibility_mul_fp: int
    native_stress_fp: int


ENV_REGIMES: Tuple[EnvRegimeSpec, ...] = (
    EnvRegimeSpec(0, "V0_Baseline", 10000, 0),
    EnvRegimeSpec(1, "V1_WarmPulse", 12500, 300),
    EnvRegimeSpec(2, "V2_Eutrophic", 13500, 400),
    EnvRegimeSpec(3, "V3_CoolClear", 8200, 100),
)


@dataclass(frozen=True)
class ConnectivitySpec:
    id: int
    code: str
    spread_rate_fp: int


CONNECTIVITIES: Tuple[ConnectivitySpec, ...] = (
    ConnectivitySpec(0, "C0_Isolated", 0),
    ConnectivitySpec(1, "C1_Low", 450),
    ConnectivitySpec(2, "C2_Moderate", 1100),
    ConnectivitySpec(3, "C3_High", 2100),
)


@dataclass(frozen=True)
class SurveillanceSpec:
    id: int
    code: str
    coverage_fp: int


SURVEILLANCES: Tuple[SurveillanceSpec, ...] = (
    SurveillanceSpec(0, "U0_None", 0),
    SurveillanceSpec(1, "U1_Low", 2500),
    SurveillanceSpec(2, "U2_Moderate", 6000),
    SurveillanceSpec(3, "U3_High", 9200),
)


@dataclass(frozen=True)
class ResponseTimeSpec:
    id: int
    code: str
    lag_steps: int


RESPONSE_TIMES: Tuple[ResponseTimeSpec, ...] = (
    ResponseTimeSpec(0, "L0_Immediate", 1),
    ResponseTimeSpec(1, "L1_Fast", 4),
    ResponseTimeSpec(2, "L2_Delayed", 10),
    ResponseTimeSpec(3, "L3_Slow", 20),
)


@dataclass(frozen=True)
class BiosecurityStrategySpec:
    id: int
    code: str
    name: str
    budget_cost_fp: int
    pathway_block_fp: int
    quarantine_fp: int
    removal_eff_fp: int
    corridor_clamp_fp: int
    habitat_resist_fp: int
    surv_boost_fp: int
    nontarget_risk_fp: int


STRATEGIES: Tuple[BiosecurityStrategySpec, ...] = (
    BiosecurityStrategySpec(
        0,
        "B0_NoAction",
        "NoActionControl",
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
    ),
    BiosecurityStrategySpec(
        1,
        "B1_PathwayInspect",
        "PathwayInspection",
        1_200_000,
        5200,
        1200,
        800,
        800,
        400,
        1200,
        60,
    ),
    BiosecurityStrategySpec(
        2,
        "B2_SourceQuarant",
        "SourceQuarantine",
        1_200_000,
        2800,
        5600,
        1200,
        2200,
        300,
        800,
        140,
    ),
    BiosecurityStrategySpec(
        3,
        "B3_EarlyRemoval",
        "EarlyDetectionRemoval",
        1_200_000,
        1000,
        1000,
        6200,
        600,
        400,
        3500,
        260,
    ),
    BiosecurityStrategySpec(
        4,
        "B4_CorridorClamp",
        "CorridorRestriction",
        1_200_000,
        1800,
        2400,
        1000,
        6400,
        500,
        600,
        90,
    ),
    BiosecurityStrategySpec(
        5,
        "B5_HabitatResist",
        "HabitatResilienceBoost",
        1_200_000,
        800,
        600,
        900,
        700,
        5200,
        600,
        30,
    ),
    BiosecurityStrategySpec(
        6,
        "B6_JointSurv",
        "JointCrossEcoSurveillance",
        1_200_000,
        2000,
        1600,
        3200,
        1800,
        800,
        5500,
        110,
    ),
    BiosecurityStrategySpec(
        7,
        "B7_Integrated",
        "IntegratedResponsePortfolio",
        1_200_000,
        3200,
        2800,
        4200,
        3400,
        2200,
        3400,
        120,
    ),
)

SENTINELS_10J: Tuple[Tuple[int, int, int, int, int, int], ...] = (
    (1, 0, 2, 2, 1, 0), (2, 0, 2, 2, 1, 0), (3, 1, 2, 2, 1, 0), (4, 0, 2, 2, 1, 0),
    (5, 1, 2, 2, 2, 0), (6, 1, 3, 1, 2, 0), (7, 2, 3, 1, 3, 0), (7, 1, 2, 2, 1, 0),
    (1, 1, 1, 1, 2, 0), (2, 2, 2, 1, 2, 0), (3, 2, 3, 2, 2, 0), (4, 1, 1, 2, 1, 0),
    (5, 2, 3, 0, 3, 0), (6, 2, 3, 2, 1, 0), (7, 0, 2, 3, 0, 0), (6, 3, 1, 3, 1, 0),
    (1, 2, 3, 1, 2, 0), (2, 1, 1, 3, 0, 0), (3, 0, 2, 1, 3, 0), (4, 2, 3, 1, 2, 0),
    (5, 0, 2, 2, 1, 0), (6, 0, 2, 0, 3, 0), (7, 3, 2, 2, 1, 0), (1, 3, 0, 2, 1, 0),
    (2, 3, 3, 2, 2, 0), (3, 3, 2, 3, 0, 0), (4, 3, 2, 1, 2, 0), (5, 3, 1, 2, 2, 0),
    (6, 1, 2, 3, 0, 0), (7, 2, 1, 2, 2, 0), (0, 0, 2, 2, 1, 0), (7, 1, 3, 3, 1, 0),
)
