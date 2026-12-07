//! Grid skenario 11e15 S32: 10 gangguan x 9 kunjungan x 5 kerentanan x 4 kapasitas x 6 aturan x 9 kebijakan = 97.200.

pub const NUM_DISRUPTIONS: usize = 10;
pub const NUM_VISITOR_REGIMES: usize = 9;
pub const NUM_ENV_REGIMES: usize = 5;
pub const NUM_CAPACITIES: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTIONS * NUM_VISITOR_REGIMES * NUM_ENV_REGIMES * NUM_CAPACITIES * NUM_RULES * NUM_POLICIES; // 97200
pub const TOTAL_TICKS: usize = 630;
pub const SEASON_TICKS: usize = 210;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Disruption {
    D0Nominal,
    D1FestivalPeak,
    D2TrailLandslide,
    D3HeatWave,
    D4ShuttleBreakdown,
    D5FireRiskClosure,
    D6BreedingClosure,
    D7ViralSurge,
    D8FundingCut,
    D9CompoundFestivalRain,
}

impl Disruption {
    pub fn from_idx(i: usize) -> Self {
        match i % NUM_DISRUPTIONS {
            0 => Self::D0Nominal,
            1 => Self::D1FestivalPeak,
            2 => Self::D2TrailLandslide,
            3 => Self::D3HeatWave,
            4 => Self::D4ShuttleBreakdown,
            5 => Self::D5FireRiskClosure,
            6 => Self::D6BreedingClosure,
            7 => Self::D7ViralSurge,
            8 => Self::D8FundingCut,
            _ => Self::D9CompoundFestivalRain,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::D0Nominal => "D0_Nominal",
            Self::D1FestivalPeak => "D1_FestivalPeak",
            Self::D2TrailLandslide => "D2_TrailLandslide",
            Self::D3HeatWave => "D3_HeatWave",
            Self::D4ShuttleBreakdown => "D4_ShuttleBreakdown",
            Self::D5FireRiskClosure => "D5_FireRiskClosure",
            Self::D6BreedingClosure => "D6_BreedingClosure",
            Self::D7ViralSurge => "D7_ViralSurge",
            Self::D8FundingCut => "D8_FundingCut",
            Self::D9CompoundFestivalRain => "D9_CompoundFestivalRain",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum OperatingRule {
    FirstCome,
    QuotaStrict,
    DispersalFirst,
    LocalFirst,
    ImpactAware,
    AdaptiveQuota,
}

impl OperatingRule {
    pub fn from_idx(i: usize) -> Self {
        match i % NUM_RULES {
            0 => Self::FirstCome,
            1 => Self::QuotaStrict,
            2 => Self::DispersalFirst,
            3 => Self::LocalFirst,
            4 => Self::ImpactAware,
            _ => Self::AdaptiveQuota,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::FirstCome => "RULE_0_FirstCome",
            Self::QuotaStrict => "RULE_1_QuotaStrict",
            Self::DispersalFirst => "RULE_2_DispersalFirst",
            Self::LocalFirst => "RULE_3_LocalFirst",
            Self::ImpactAware => "RULE_4_ImpactAware",
            Self::AdaptiveQuota => "RULE_5_AdaptiveQuota",
        }
    }

    pub fn priority_score(
        self,
        crowd_ratio: f64,
        habitat_health: f64,
        wait_norm: f64,
        dispersal_need: f64,
        local_share: f64,
    ) -> f64 {
        match self {
            Self::FirstCome => 1.8 * wait_norm + 0.30 * (1.0 - crowd_ratio),
            Self::QuotaStrict => 2.0 * (1.0 - crowd_ratio) + 0.25 * habitat_health,
            Self::DispersalFirst => 1.9 * dispersal_need + 0.35 * wait_norm,
            Self::LocalFirst => 1.7 * local_share + 0.40 * wait_norm,
            Self::ImpactAware => 2.1 * habitat_health + 0.30 * (1.0 - crowd_ratio),
            Self::AdaptiveQuota => 1.2 * habitat_health + 0.9 * dispersal_need + 0.4 * wait_norm,
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioParams {
    pub scenario_id: u32,
    pub disruption: Disruption,
    pub visitor_regime: u8,
    pub env_regime: u8,
    pub cap_level: u8,
    pub rule: OperatingRule,
    pub policy: u8,
}

impl ScenarioParams {
    pub fn from_id(id: u32) -> Self {
        let mut rem = id as usize;
        let policy = (rem % NUM_POLICIES) as u8;
        rem /= NUM_POLICIES;
        let rule = OperatingRule::from_idx(rem % NUM_RULES);
        rem /= NUM_RULES;
        let cap_level = (rem % NUM_CAPACITIES) as u8;
        rem /= NUM_CAPACITIES;
        let env_regime = (rem % NUM_ENV_REGIMES) as u8;
        rem /= NUM_ENV_REGIMES;
        let visitor_regime = (rem % NUM_VISITOR_REGIMES) as u8;
        rem /= NUM_VISITOR_REGIMES;
        let disruption = Disruption::from_idx(rem % NUM_DISRUPTIONS);

        Self {
            scenario_id: id,
            disruption,
            visitor_regime,
            env_regime,
            cap_level,
            rule,
            policy,
        }
    }

    pub fn code(&self) -> String {
        format!("sc_{:05}", self.scenario_id)
    }

    pub fn capacity_multiplier(&self) -> f64 {
        match self.cap_level {
            0 => 0.78,
            1 => 0.94,
            2 => 1.12,
            _ => 1.30,
        }
    }

    pub fn arrival_rate(&self, season: usize, tick: usize) -> f64 {
        let base = match self.visitor_regime {
            0 => 9.0,
            1 => 13.0,
            2 => 12.5 + 5.5 * ((tick as f64) * 0.03).sin().max(0.0),
            3 => if tick % 7 >= 5 { 17.5 } else { 10.5 },
            4 => if (130..165).contains(&tick) { 23.0 } else { 11.0 },
            5 => 14.5,
            6 => 12.0 + 3.0 * ((tick as f64) * 0.11).cos(),
            7 => 10.0 + 2.5 * (season as f64),
            _ => 15.0,
        };
        let mult = match self.disruption {
            Disruption::D1FestivalPeak if (120..170).contains(&tick) => 1.90,
            Disruption::D7ViralSurge if (280..310).contains(&tick) => 1.75,
            Disruption::D9CompoundFestivalRain if (120..170).contains(&tick) => 1.65,
            Disruption::D3HeatWave if (180..220).contains(&tick) => 0.85,
            _ => 1.0,
        };
        base * mult
    }

    pub fn env_fragility_factor(&self, tick: usize) -> f64 {
        let base = match self.env_regime {
            0 => 0.78,
            1 => 1.00,
            2 => 1.22,
            3 => 1.38,
            _ => 1.45,
        };
        let mult = match self.disruption {
            Disruption::D3HeatWave if (180..220).contains(&tick) => 1.30,
            Disruption::D9CompoundFestivalRain if (120..170).contains(&tick) => 1.35,
            _ => 1.0,
        };
        base * mult
    }
}
