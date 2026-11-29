//! Canonical constants, 4 ecosystems, 16 roles (from day010i), and 16,384 factorial factors.

pub const N_ECOS: usize = 4;
pub const N_ROLES: usize = 16;
pub const N_BASELINE: usize = 128;
pub const N_EXTRA: usize = 64;
pub const N_ENTITIES: usize = 192;
pub const ENTITIES_PER_ECO: usize = 48;
pub const BASE_ENTITIES_PER_ECO: usize = 32;
pub const EXTRA_PER_ECO: usize = 16;
pub const N_STEPS: usize = 128;

pub const ECO_MANGROVE: usize = 0;
pub const ECO_SEAGRASS: usize = 1;
pub const ECO_CORAL: usize = 2;
pub const ECO_FOREST: usize = 3;

pub const ROLE_PRODUCER: usize = 0;
pub const ROLE_HABITAT_BUILDER: usize = 1;
pub const ROLE_POLLINATOR: usize = 2;
pub const ROLE_SEED_DISPERSER: usize = 3;
pub const ROLE_GRAZER: usize = 4;
pub const ROLE_FILTER_FEEDER: usize = 5;
pub const ROLE_PLANKTIVORE: usize = 6;
pub const ROLE_DETRITIVORE: usize = 7;
pub const ROLE_DECOMPOSER: usize = 8;
pub const ROLE_PREY: usize = 9;
pub const ROLE_OMNIVORE: usize = 10;
pub const ROLE_MESOPREDATOR: usize = 11;
pub const ROLE_PREDATOR: usize = 12;
pub const ROLE_APEX_PREDATOR: usize = 13;
pub const ROLE_ECOSYSTEM_ENGINEER: usize = 14;
pub const ROLE_NUTRIENT_TRANSPORT: usize = 15;

pub struct EcosystemSpec {
    pub id: usize,
    pub code: &'static str,
    pub slug: &'static str,
    pub name: &'static str,
    pub base_cap_fp: i64,
    pub biotic_resist_fp: i64,
    pub pathway_risk_fp: i64,
    pub target_name: &'static str,
    pub benchmark_target_fp: i64,
}

pub const ECOSYSTEMS: [EcosystemSpec; N_ECOS] = [
    EcosystemSpec {
        id: 0,
        code: "MANGROVE",
        slug: "mangrove",
        name: "Muara Mangrove",
        base_cap_fp: 3_600_000,
        biotic_resist_fp: 5800,
        pathway_risk_fp: 7200,
        target_name: "invasion_spread",
        benchmark_target_fp: 2500,
    },
    EcosystemSpec {
        id: 1,
        code: "SEAGRASS",
        slug: "seagrass",
        name: "Padang Lamun",
        base_cap_fp: 3_200_000,
        biotic_resist_fp: 5200,
        pathway_risk_fp: 6800,
        target_name: "surviving_seagrass_cover",
        benchmark_target_fp: 7800,
    },
    EcosystemSpec {
        id: 2,
        code: "CORAL",
        slug: "coral",
        name: "Terumbu Karang",
        base_cap_fp: 3_400_000,
        biotic_resist_fp: 4900,
        pathway_risk_fp: 7500,
        target_name: "invader_establishment",
        benchmark_target_fp: 3000,
    },
    EcosystemSpec {
        id: 3,
        code: "COASTAL_FOREST",
        slug: "coastal_forest",
        name: "Hutan Pesisir",
        base_cap_fp: 4_000_000,
        biotic_resist_fp: 6200,
        pathway_risk_fp: 6000,
        target_name: "invaded_node_area",
        benchmark_target_fp: 2200,
    },
];

pub struct RoleSpec {
    pub id: usize,
    pub code: &'static str,
    pub jobdesk: &'static str,
    pub can_migrate: bool,
    pub is_wator_baseline: bool,
    pub wator_origin: &'static str,
    pub growth_fp: i64,
    pub mort_fp: i64,
    pub interact_mask: u16,
}

const fn m1(r: usize) -> u16 {
    1u16 << r
}
const fn m2(a: usize, b: usize) -> u16 {
    m1(a) | m1(b)
}
const fn m3(a: usize, b: usize, c: usize) -> u16 {
    m1(a) | m1(b) | m1(c)
}
const fn m4(a: usize, b: usize, c: usize, d: usize) -> u16 {
    m1(a) | m1(b) | m1(c) | m1(d)
}

pub const ROLES: [RoleSpec; N_ROLES] = [
    RoleSpec { id: 0, code: "PRODUCER", jobdesk: "Menghasilkan biomassa autotrof sintetis dari nutrien tersedia", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 1450, mort_fp: 220, interact_mask: 0 },
    RoleSpec { id: 1, code: "HABITAT_BUILDER", jobdesk: "Membentuk struktur habitat persisten yang menaikkan daya dukung lokal", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 850, mort_fp: 140, interact_mask: 0 },
    RoleSpec { id: 2, code: "POLLINATOR", jobdesk: "Memindahkan serbuk sari untuk mendukung laju reproduksi produsen pesisir", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 620, mort_fp: 310, interact_mask: m2(ROLE_PRODUCER, ROLE_HABITAT_BUILDER) },
    RoleSpec { id: 3, code: "SEED_DISPERSER", jobdesk: "Memindahkan benih atau propagul antarlokasi untuk pemulihan kanopi dan muara", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 580, mort_fp: 290, interact_mask: m2(ROLE_PRODUCER, ROLE_HABITAT_BUILDER) },
    RoleSpec { id: 4, code: "GRAZER", jobdesk: "Mengonsumsi produsen dan mengendalikan dominasi alga atau biomassa berlebih", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 740, mort_fp: 340, interact_mask: m1(ROLE_PRODUCER) },
    RoleSpec { id: 5, code: "FILTER_FEEDER", jobdesk: "Menyaring partikel tersuspensi dan detritus halus dari kolom perairan", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 680, mort_fp: 280, interact_mask: m1(ROLE_PLANKTIVORE) },
    RoleSpec { id: 6, code: "PLANKTIVORE", jobdesk: "Memindahkan biomassa plankton dan nutrien mikro ke tingkat trofik menengah", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 780, mort_fp: 360, interact_mask: m1(ROLE_PRODUCER) },
    RoleSpec { id: 7, code: "DETRITIVORE", jobdesk: "Memakan detritus organik dan mempercepat penguraian mekanis", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 640, mort_fp: 270, interact_mask: 0 },
    RoleSpec { id: 8, code: "DECOMPOSER", jobdesk: "Mengembalikan detritus organik menjadi nutrien tersedia bagi produsen", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 720, mort_fp: 250, interact_mask: 0 },
    RoleSpec { id: 9, code: "PREY", jobdesk: "Baseline ikan Wa-Tor: bereproduksi cepat dari produsen dan menjadi sumber energi pemangsa", can_migrate: true, is_wator_baseline: true, wator_origin: "day008b_fish", growth_fp: 960, mort_fp: 350, interact_mask: m2(ROLE_PRODUCER, ROLE_PLANKTIVORE) },
    RoleSpec { id: 10, code: "OMNIVORE", jobdesk: "Mengonsumsi produsen dan mangsa kecil sesuai aturan interaksi trofik", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 650, mort_fp: 310, interact_mask: m4(ROLE_PRODUCER, ROLE_GRAZER, ROLE_DETRITIVORE, ROLE_PREY) },
    RoleSpec { id: 11, code: "MESOPREDATOR", jobdesk: "Memangsa kelompok mangsa menengah dan dikendalikan oleh predator puncak", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 540, mort_fp: 330, interact_mask: m4(ROLE_GRAZER, ROLE_PLANKTIVORE, ROLE_PREY, ROLE_FILTER_FEEDER) },
    RoleSpec { id: 12, code: "PREDATOR", jobdesk: "Baseline hiu Wa-Tor: memangsa ikan/mangsa untuk kendali populasi dan mati bila energi habis", can_migrate: true, is_wator_baseline: true, wator_origin: "day008b_shark", growth_fp: 480, mort_fp: 410, interact_mask: m4(ROLE_PREY, ROLE_GRAZER, ROLE_PLANKTIVORE, ROLE_OMNIVORE) },
    RoleSpec { id: 13, code: "APEX_PREDATOR", jobdesk: "Memberi kendali top-down pada mesopredator dan predator di seluruh jaringan trofik", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 360, mort_fp: 290, interact_mask: m3(ROLE_MESOPREDATOR, ROLE_PREDATOR, ROLE_OMNIVORE) },
    RoleSpec { id: 14, code: "ECOSYSTEM_ENGINEER", jobdesk: "Mengubah sedimen dan stabilitas fisik substrat tanpa membangun struktur karang/kanopi utama", can_migrate: false, is_wator_baseline: false, wator_origin: "extension", growth_fp: 520, mort_fp: 210, interact_mask: 0 },
    RoleSpec { id: 15, code: "NUTRIENT_TRANSPORTER", jobdesk: "Memindahkan nutrien antarekosistem melalui migrasi lintas koridor", can_migrate: true, is_wator_baseline: false, wator_origin: "extension", growth_fp: 510, mort_fp: 280, interact_mask: m2(ROLE_PRODUCER, ROLE_PLANKTIVORE) },
];

pub struct IntroPatternSpec {
    pub id: usize,
    pub code: &'static str,
    pub entry_step: usize,
    pub propagule_fp: i64,
    pub target_eco: isize, // -1 = all 4 ecosystems
    pub reinvasion_rate_fp: i64,
}

pub const INTRO_PATTERNS: [IntroPatternSpec; 8] = [
    IntroPatternSpec {
        id: 0,
        code: "P0_ZeroIntro",
        entry_step: 999,
        propagule_fp: 0,
        target_eco: -1,
        reinvasion_rate_fp: 0,
    },
    IntroPatternSpec {
        id: 1,
        code: "P1_SingleEstuary",
        entry_step: 12,
        propagule_fp: 4500,
        target_eco: 0,
        reinvasion_rate_fp: 150,
    },
    IntroPatternSpec {
        id: 2,
        code: "P2_SeagrassCompetitor",
        entry_step: 16,
        propagule_fp: 5200,
        target_eco: 1,
        reinvasion_rate_fp: 200,
    },
    IntroPatternSpec {
        id: 3,
        code: "P3_CoralGrazerWave",
        entry_step: 14,
        propagule_fp: 5800,
        target_eco: 2,
        reinvasion_rate_fp: 240,
    },
    IntroPatternSpec {
        id: 4,
        code: "P4_ForestPestPulse",
        entry_step: 18,
        propagule_fp: 5000,
        target_eco: 3,
        reinvasion_rate_fp: 180,
    },
    IntroPatternSpec {
        id: 5,
        code: "P5_DualMarineHub",
        entry_step: 10,
        propagule_fp: 6200,
        target_eco: 1,
        reinvasion_rate_fp: 300,
    },
    IntroPatternSpec {
        id: 6,
        code: "P6_ArchipelagoPulse",
        entry_step: 8,
        propagule_fp: 7200,
        target_eco: -1,
        reinvasion_rate_fp: 350,
    },
    IntroPatternSpec {
        id: 7,
        code: "P7_ChronicBallast",
        entry_step: 6,
        propagule_fp: 8500,
        target_eco: -1,
        reinvasion_rate_fp: 550,
    },
];

pub struct EnvRegimeSpec {
    pub id: usize,
    pub code: &'static str,
    pub invasibility_mul_fp: i64,
    pub native_stress_fp: i64,
}

pub const ENV_REGIMES: [EnvRegimeSpec; 4] = [
    EnvRegimeSpec {
        id: 0,
        code: "V0_Baseline",
        invasibility_mul_fp: 10000,
        native_stress_fp: 0,
    },
    EnvRegimeSpec {
        id: 1,
        code: "V1_WarmPulse",
        invasibility_mul_fp: 12500,
        native_stress_fp: 300,
    },
    EnvRegimeSpec {
        id: 2,
        code: "V2_Eutrophic",
        invasibility_mul_fp: 13500,
        native_stress_fp: 400,
    },
    EnvRegimeSpec {
        id: 3,
        code: "V3_CoolClear",
        invasibility_mul_fp: 8200,
        native_stress_fp: 100,
    },
];

pub struct ConnectivitySpec {
    pub id: usize,
    pub code: &'static str,
    pub spread_rate_fp: i64,
}

pub const CONNECTIVITIES: [ConnectivitySpec; 4] = [
    ConnectivitySpec {
        id: 0,
        code: "C0_Isolated",
        spread_rate_fp: 0,
    },
    ConnectivitySpec {
        id: 1,
        code: "C1_Low",
        spread_rate_fp: 450,
    },
    ConnectivitySpec {
        id: 2,
        code: "C2_Moderate",
        spread_rate_fp: 1100,
    },
    ConnectivitySpec {
        id: 3,
        code: "C3_High",
        spread_rate_fp: 2100,
    },
];

pub struct SurveillanceSpec {
    pub id: usize,
    pub code: &'static str,
    pub coverage_fp: i64,
}

pub const SURVEILLANCES: [SurveillanceSpec; 4] = [
    SurveillanceSpec {
        id: 0,
        code: "U0_None",
        coverage_fp: 0,
    },
    SurveillanceSpec {
        id: 1,
        code: "U1_Low",
        coverage_fp: 2500,
    },
    SurveillanceSpec {
        id: 2,
        code: "U2_Moderate",
        coverage_fp: 6000,
    },
    SurveillanceSpec {
        id: 3,
        code: "U3_High",
        coverage_fp: 9200,
    },
];

pub struct ResponseTimeSpec {
    pub id: usize,
    pub code: &'static str,
    pub lag_steps: usize,
}

pub const RESPONSE_TIMES: [ResponseTimeSpec; 4] = [
    ResponseTimeSpec {
        id: 0,
        code: "L0_Immediate",
        lag_steps: 1,
    },
    ResponseTimeSpec {
        id: 1,
        code: "L1_Fast",
        lag_steps: 4,
    },
    ResponseTimeSpec {
        id: 2,
        code: "L2_Delayed",
        lag_steps: 10,
    },
    ResponseTimeSpec {
        id: 3,
        code: "L3_Slow",
        lag_steps: 20,
    },
];

pub struct BiosecurityStrategySpec {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub budget_cost_fp: i64,
    pub pathway_block_fp: i64,
    pub quarantine_fp: i64,
    pub removal_eff_fp: i64,
    pub corridor_clamp_fp: i64,
    pub habitat_resist_fp: i64,
    pub surv_boost_fp: i64,
    pub nontarget_risk_fp: i64,
}

// B1..B7 share an equal auditable biosecurity budget of 120.0000 (1_200_000).
pub const STRATEGIES: [BiosecurityStrategySpec; 8] = [
    BiosecurityStrategySpec {
        id: 0,
        code: "B0_NoAction",
        name: "NoActionControl",
        budget_cost_fp: 0,
        pathway_block_fp: 0,
        quarantine_fp: 0,
        removal_eff_fp: 0,
        corridor_clamp_fp: 0,
        habitat_resist_fp: 0,
        surv_boost_fp: 0,
        nontarget_risk_fp: 0,
    },
    BiosecurityStrategySpec {
        id: 1,
        code: "B1_PathwayInspect",
        name: "PathwayInspection",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 5200,
        quarantine_fp: 1200,
        removal_eff_fp: 800,
        corridor_clamp_fp: 800,
        habitat_resist_fp: 400,
        surv_boost_fp: 1200,
        nontarget_risk_fp: 60,
    },
    BiosecurityStrategySpec {
        id: 2,
        code: "B2_SourceQuarant",
        name: "SourceQuarantine",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 2800,
        quarantine_fp: 5600,
        removal_eff_fp: 1200,
        corridor_clamp_fp: 2200,
        habitat_resist_fp: 300,
        surv_boost_fp: 800,
        nontarget_risk_fp: 140,
    },
    BiosecurityStrategySpec {
        id: 3,
        code: "B3_EarlyRemoval",
        name: "EarlyDetectionRemoval",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 1000,
        quarantine_fp: 1000,
        removal_eff_fp: 6200,
        corridor_clamp_fp: 600,
        habitat_resist_fp: 400,
        surv_boost_fp: 3500,
        nontarget_risk_fp: 260,
    },
    BiosecurityStrategySpec {
        id: 4,
        code: "B4_CorridorClamp",
        name: "CorridorRestriction",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 1800,
        quarantine_fp: 2400,
        removal_eff_fp: 1000,
        corridor_clamp_fp: 6400,
        habitat_resist_fp: 500,
        surv_boost_fp: 600,
        nontarget_risk_fp: 90,
    },
    BiosecurityStrategySpec {
        id: 5,
        code: "B5_HabitatResist",
        name: "HabitatResilienceBoost",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 800,
        quarantine_fp: 600,
        removal_eff_fp: 900,
        corridor_clamp_fp: 700,
        habitat_resist_fp: 5200,
        surv_boost_fp: 600,
        nontarget_risk_fp: 30,
    },
    BiosecurityStrategySpec {
        id: 6,
        code: "B6_JointSurv",
        name: "JointCrossEcoSurveillance",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 2000,
        quarantine_fp: 1600,
        removal_eff_fp: 3200,
        corridor_clamp_fp: 1800,
        habitat_resist_fp: 800,
        surv_boost_fp: 5500,
        nontarget_risk_fp: 110,
    },
    BiosecurityStrategySpec {
        id: 7,
        code: "B7_Integrated",
        name: "IntegratedResponsePortfolio",
        budget_cost_fp: 1_200_000,
        pathway_block_fp: 3200,
        quarantine_fp: 2800,
        removal_eff_fp: 4200,
        corridor_clamp_fp: 3400,
        habitat_resist_fp: 2200,
        surv_boost_fp: 3400,
        nontarget_risk_fp: 120,
    },
];

// 32 deterministic sentinels [pi, vi, ci, ui, li, bi]
pub const SENTINELS_10J: [[usize; 6]; 32] = [
    [1, 0, 2, 2, 1, 0],
    [2, 0, 2, 2, 1, 0],
    [3, 1, 2, 2, 1, 0],
    [4, 0, 2, 2, 1, 0],
    [5, 1, 2, 2, 2, 0],
    [6, 1, 3, 1, 2, 0],
    [7, 2, 3, 1, 3, 0],
    [7, 1, 2, 2, 1, 0],
    [1, 1, 1, 1, 2, 0],
    [2, 2, 2, 1, 2, 0],
    [3, 2, 3, 2, 2, 0],
    [4, 1, 1, 2, 1, 0],
    [5, 2, 3, 0, 3, 0],
    [6, 2, 3, 2, 1, 0],
    [7, 0, 2, 3, 0, 0],
    [6, 3, 1, 3, 1, 0],
    [1, 2, 3, 1, 2, 0],
    [2, 1, 1, 3, 0, 0],
    [3, 0, 2, 1, 3, 0],
    [4, 2, 3, 1, 2, 0],
    [5, 0, 2, 2, 1, 0],
    [6, 0, 2, 0, 3, 0],
    [7, 3, 2, 2, 1, 0],
    [1, 3, 0, 2, 1, 0],
    [2, 3, 3, 2, 2, 0],
    [3, 3, 2, 3, 0, 0],
    [4, 3, 2, 1, 2, 0],
    [5, 3, 1, 2, 2, 0],
    [6, 1, 2, 3, 0, 0],
    [7, 2, 1, 2, 2, 0],
    [0, 0, 2, 2, 1, 0],
    [7, 1, 3, 3, 1, 0],
];
