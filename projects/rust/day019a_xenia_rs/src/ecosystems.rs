//! 30 ekosistem sintetis S30 (Xenia), masing-masing dengan benchmark kontrol,
//! kapasitas dasar, dan peran pada rantai penerimaan pengungsi & sponsor komunitas.

pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECOSYSTEM: usize = 34;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EcoDomain {
    Reception,
    Housing,
    Language,
    Schooling,
    Sponsorship,
    Employment,
    Support,
}

#[derive(Clone, Copy, Debug)]
pub struct EcosystemSpec {
    pub id: u8,
    pub name: &'static str,
    pub domain: EcoDomain,
    pub base_capacity: f64,
    pub arrival_weight: f64,
    pub language_weight: f64,
    pub job_weight: f64,
    pub target_metric: &'static str,
    pub benchmark_target: f64,
}

pub const ECOSYSTEMS: [EcosystemSpec; NUM_ECOSYSTEMS] = [
    EcosystemSpec { id: 0, name: "ReceptionCenters", domain: EcoDomain::Reception, base_capacity: 120.0, arrival_weight: 1.35, language_weight: 0.75, job_weight: 0.45, target_metric: "intake_clearance_rate", benchmark_target: 0.88 },
    EcosystemSpec { id: 1, name: "HostFamilies", domain: EcoDomain::Housing, base_capacity: 95.0, arrival_weight: 1.05, language_weight: 1.15, job_weight: 0.70, target_metric: "host_placement_share", benchmark_target: 0.76 },
    EcosystemSpec { id: 2, name: "SchoolPlaces", domain: EcoDomain::Schooling, base_capacity: 140.0, arrival_weight: 0.90, language_weight: 1.25, job_weight: 0.55, target_metric: "school_enrollment_ratio", benchmark_target: 0.91 },
    EcosystemSpec { id: 3, name: "JobPools", domain: EcoDomain::Employment, base_capacity: 130.0, arrival_weight: 0.65, language_weight: 1.10, job_weight: 1.40, target_metric: "job_fill_ratio", benchmark_target: 0.79 },
    EcosystemSpec { id: 4, name: "LanguageClasses", domain: EcoDomain::Language, base_capacity: 115.0, arrival_weight: 0.80, language_weight: 1.45, job_weight: 0.95, target_metric: "language_gain_per_tick", benchmark_target: 0.82 },
    EcosystemSpec { id: 5, name: "Interpreters", domain: EcoDomain::Language, base_capacity: 75.0, arrival_weight: 1.10, language_weight: 1.50, job_weight: 0.80, target_metric: "interpreter_coverage", benchmark_target: 0.74 },
    EcosystemSpec { id: 6, name: "LegalAidDesks", domain: EcoDomain::Support, base_capacity: 60.0, arrival_weight: 0.95, language_weight: 0.90, job_weight: 0.65, target_metric: "document_readiness", benchmark_target: 0.80 },
    EcosystemSpec { id: 7, name: "HealthScreeners", domain: EcoDomain::Reception, base_capacity: 85.0, arrival_weight: 1.25, language_weight: 0.85, job_weight: 0.50, target_metric: "screening_timeliness", benchmark_target: 0.89 },
    EcosystemSpec { id: 8, name: "SponsorGroups", domain: EcoDomain::Sponsorship, base_capacity: 105.0, arrival_weight: 1.00, language_weight: 1.05, job_weight: 0.85, target_metric: "sponsor_retention", benchmark_target: 0.83 },
    EcosystemSpec { id: 9, name: "HousingAgencies", domain: EcoDomain::Housing, base_capacity: 110.0, arrival_weight: 1.15, language_weight: 0.70, job_weight: 0.60, target_metric: "housing_match_speed", benchmark_target: 0.81 },
    EcosystemSpec { id: 10, name: "TemporaryShelters", domain: EcoDomain::Housing, base_capacity: 150.0, arrival_weight: 1.30, language_weight: 0.60, job_weight: 0.40, target_metric: "shelter_turnover_rate", benchmark_target: 0.72 },
    EcosystemSpec { id: 11, name: "RentalUnits", domain: EcoDomain::Housing, base_capacity: 125.0, arrival_weight: 0.85, language_weight: 0.80, job_weight: 1.05, target_metric: "permanent_lease_rate", benchmark_target: 0.77 },
    EcosystemSpec { id: 12, name: "TransportLinks", domain: EcoDomain::Support, base_capacity: 135.0, arrival_weight: 0.75, language_weight: 0.85, job_weight: 1.20, target_metric: "commute_reach_index", benchmark_target: 0.84 },
    EcosystemSpec { id: 13, name: "ChildcareCenters", domain: EcoDomain::Schooling, base_capacity: 90.0, arrival_weight: 0.95, language_weight: 0.95, job_weight: 1.15, target_metric: "care_slot_coverage", benchmark_target: 0.78 },
    EcosystemSpec { id: 14, name: "Employers", domain: EcoDomain::Employment, base_capacity: 145.0, arrival_weight: 0.60, language_weight: 1.15, job_weight: 1.45, target_metric: "employer_retention", benchmark_target: 0.80 },
    EcosystemSpec { id: 15, name: "SkillCertifiers", domain: EcoDomain::Employment, base_capacity: 80.0, arrival_weight: 0.70, language_weight: 1.20, job_weight: 1.30, target_metric: "credential_recognition", benchmark_target: 0.73 },
    EcosystemSpec { id: 16, name: "MentorCircles", domain: EcoDomain::Sponsorship, base_capacity: 95.0, arrival_weight: 0.85, language_weight: 1.10, job_weight: 1.00, target_metric: "mentor_stability", benchmark_target: 0.85 },
    EcosystemSpec { id: 17, name: "FaithCommunities", domain: EcoDomain::Sponsorship, base_capacity: 88.0, arrival_weight: 0.90, language_weight: 0.95, job_weight: 0.75, target_metric: "community_welcome_idx", benchmark_target: 0.81 },
    EcosystemSpec { id: 18, name: "FoodBanks", domain: EcoDomain::Support, base_capacity: 160.0, arrival_weight: 1.20, language_weight: 0.55, job_weight: 0.50, target_metric: "pantry_fulfillment", benchmark_target: 0.92 },
    EcosystemSpec { id: 19, name: "CaseWorkers", domain: EcoDomain::Reception, base_capacity: 78.0, arrival_weight: 1.15, language_weight: 1.05, job_weight: 0.90, target_metric: "caseload_balance", benchmark_target: 0.79 },
    EcosystemSpec { id: 20, name: "DocumentOffices", domain: EcoDomain::Support, base_capacity: 82.0, arrival_weight: 1.05, language_weight: 0.95, job_weight: 0.95, target_metric: "permit_turnaround", benchmark_target: 0.76 },
    EcosystemSpec { id: 21, name: "BankAccessDesks", domain: EcoDomain::Support, base_capacity: 92.0, arrival_weight: 0.80, language_weight: 0.85, job_weight: 1.10, target_metric: "account_onboarding", benchmark_target: 0.86 },
    EcosystemSpec { id: 22, name: "CommunityHalls", domain: EcoDomain::Sponsorship, base_capacity: 118.0, arrival_weight: 0.85, language_weight: 1.10, job_weight: 0.70, target_metric: "civic_participation", benchmark_target: 0.82 },
    EcosystemSpec { id: 23, name: "VolunteerPools", domain: EcoDomain::Sponsorship, base_capacity: 108.0, arrival_weight: 1.00, language_weight: 1.15, job_weight: 0.80, target_metric: "volunteer_hours_ratio", benchmark_target: 0.78 },
    EcosystemSpec { id: 24, name: "FundingPrograms", domain: EcoDomain::Support, base_capacity: 100.0, arrival_weight: 0.95, language_weight: 1.00, job_weight: 1.05, target_metric: "grant_utilization", benchmark_target: 0.87 },
    EcosystemSpec { id: 25, name: "ClinicLinks", domain: EcoDomain::Support, base_capacity: 96.0, arrival_weight: 1.10, language_weight: 0.90, job_weight: 0.65, target_metric: "care_continuity", benchmark_target: 0.84 },
    EcosystemSpec { id: 26, name: "YouthPrograms", domain: EcoDomain::Schooling, base_capacity: 104.0, arrival_weight: 0.80, language_weight: 1.20, job_weight: 0.75, target_metric: "youth_bridge_rate", benchmark_target: 0.83 },
    EcosystemSpec { id: 27, name: "ElderCare", domain: EcoDomain::Support, base_capacity: 72.0, arrival_weight: 0.90, language_weight: 0.85, job_weight: 0.35, target_metric: "elder_support_ratio", benchmark_target: 0.85 },
    EcosystemSpec { id: 28, name: "DigitalAccess", domain: EcoDomain::Language, base_capacity: 112.0, arrival_weight: 0.75, language_weight: 1.25, job_weight: 1.15, target_metric: "portal_literacy", benchmark_target: 0.80 },
    EcosystemSpec { id: 29, name: "LocalGovernments", domain: EcoDomain::Reception, base_capacity: 98.0, arrival_weight: 1.00, language_weight: 0.90, job_weight: 0.95, target_metric: "municipal_coord_idx", benchmark_target: 0.81 },
];

pub fn compute_ecosystem_benchmark(eco_idx: usize, seed: u64) -> f64 {
    let eco = &ECOSYSTEMS[eco_idx % NUM_ECOSYSTEMS];
    let mut rng = crate::rng::Xoshiro256Pp::from_seed(seed ^ ((eco_idx as u64) << 16));
    let arrival_shock = rng.sample_poisson(8.0 + eco.arrival_weight * 4.0) as f64;
    let stay_gamma = rng.sample_gamma(2.5 + eco.language_weight, 1.2);
    let fit_beta = rng.sample_beta(2.0 + eco.job_weight * 2.0, 2.2);
    let job_weibull = rng.sample_weibull(1.6 + eco.job_weight * 0.3, 1.4);
    let domain_adj = match eco.domain {
        EcoDomain::Reception => 0.04,
        EcoDomain::Housing => 0.02,
        EcoDomain::Language => 0.03,
        EcoDomain::Schooling => 0.05,
        EcoDomain::Sponsorship => 0.01,
        EcoDomain::Employment => -0.02,
        EcoDomain::Support => 0.025,
    };
    let score = (eco.benchmark_target * 0.50)
        + (fit_beta * 0.25)
        + (eco.base_capacity / (eco.base_capacity + arrival_shock * 2.5 + stay_gamma + job_weibull)) * 0.25
        + domain_adj;
    score.clamp(0.10, 0.99)
}

pub fn verify_ecosystem_diversity(benchmarks: &[f64]) -> (bool, f64, f64) {
    if benchmarks.len() != NUM_ECOSYSTEMS {
        return (false, 0.0, 0.0);
    }
    let mut min_v = f64::INFINITY;
    let mut max_v = f64::NEG_INFINITY;
    let mut sum = 0.0;
    for &v in benchmarks {
        if !v.is_finite() {
            return (false, 0.0, 0.0);
        }
        if v < min_v {
            min_v = v;
        }
        if v > max_v {
            max_v = v;
        }
        sum += v;
    }
    let mean = sum / (NUM_ECOSYSTEMS as f64);
    let mut var = 0.0;
    for &v in benchmarks {
        let d = v - mean;
        var += d * d;
    }
    let sd = (var / (NUM_ECOSYSTEMS as f64)).sqrt();
    let spread = max_v - min_v;
    (spread > 0.05 && sd > 0.01, spread, sd)
}

pub fn ecosystem_cluster_load(eco_idx: usize, arrivals: f64, cap_mult: f64) -> f64 {
    let eco = &ECOSYSTEMS[eco_idx % NUM_ECOSYSTEMS];
    let eff_cap = (eco.base_capacity * cap_mult).max(1.0);
    let pressure = arrivals * eco.arrival_weight;
    (pressure / eff_cap).clamp(0.01, 4.0)
}
