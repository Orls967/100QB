//! Grid skenario 11e15: 10 gangguan x 9 kedatangan x 5 bahasa x 4 kapasitas x 6 aturan x 9 kebijakan = 97.200.

pub const NUM_DISRUPTIONS: usize = 10;
pub const NUM_ARRIVALS: usize = 9;
pub const NUM_LANG_REGIMES: usize = 5;
pub const NUM_CAPACITIES: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTIONS * NUM_ARRIVALS * NUM_LANG_REGIMES * NUM_CAPACITIES * NUM_RULES * NUM_POLICIES; // 97200
pub const TOTAL_TICKS: usize = 630;
pub const SEASON_TICKS: usize = 210;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Disruption {
    D0Nominal,
    D1ArrivalSurge,
    D2InterpreterShortage,
    D3HousingClosure,
    D4JobDownturn,
    D5SchoolOvercrowding,
    D6FundingCut,
    D7SponsorDropout,
    D8TransportDisruption,
    D9CompoundSurgeHousing,
}

impl Disruption {
    pub fn from_idx(i: usize) -> Self {
        match i % NUM_DISRUPTIONS {
            0 => Self::D0Nominal,
            1 => Self::D1ArrivalSurge,
            2 => Self::D2InterpreterShortage,
            3 => Self::D3HousingClosure,
            4 => Self::D4JobDownturn,
            5 => Self::D5SchoolOvercrowding,
            6 => Self::D6FundingCut,
            7 => Self::D7SponsorDropout,
            8 => Self::D8TransportDisruption,
            _ => Self::D9CompoundSurgeHousing,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::D0Nominal => "D0_Nominal",
            Self::D1ArrivalSurge => "D1_ArrivalSurge",
            Self::D2InterpreterShortage => "D2_InterpreterShortage",
            Self::D3HousingClosure => "D3_HousingClosure",
            Self::D4JobDownturn => "D4_JobDownturn",
            Self::D5SchoolOvercrowding => "D5_SchoolOvercrowding",
            Self::D6FundingCut => "D6_FundingCut",
            Self::D7SponsorDropout => "D7_SponsorDropout",
            Self::D8TransportDisruption => "D8_TransportDisruption",
            Self::D9CompoundSurgeHousing => "D9_CompoundSurgeHousing",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum OperatingRule {
    NeedFirst,
    WaitFirst,
    FitFirst,
    EquityFirst,
    ContinuityFirst,
    AdaptiveMatch,
}

impl OperatingRule {
    pub fn from_idx(i: usize) -> Self {
        match i % NUM_RULES {
            0 => Self::NeedFirst,
            1 => Self::WaitFirst,
            2 => Self::FitFirst,
            3 => Self::EquityFirst,
            4 => Self::ContinuityFirst,
            _ => Self::AdaptiveMatch,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::NeedFirst => "RULE_0_NeedFirst",
            Self::WaitFirst => "RULE_1_WaitFirst",
            Self::FitFirst => "RULE_2_FitFirst",
            Self::EquityFirst => "RULE_3_EquityFirst",
            Self::ContinuityFirst => "RULE_4_ContinuityFirst",
            Self::AdaptiveMatch => "RULE_5_AdaptiveMatch",
        }
    }

    pub fn priority_score(
        self,
        need: f64,
        wait_norm: f64,
        lang_skill_fit: f64,
        equity_deficit: f64,
        continuity: f64,
        occupancy_ratio: f64,
    ) -> f64 {
        match self {
            Self::NeedFirst => 2.0 * need + 0.30 * wait_norm,
            Self::WaitFirst => 2.1 * wait_norm + 0.25 * need,
            Self::FitFirst => 1.8 * lang_skill_fit + 0.40 * continuity,
            Self::EquityFirst => 1.5 * equity_deficit + 0.50 * need,
            Self::ContinuityFirst => 1.6 * continuity + 0.40 * wait_norm,
            Self::AdaptiveMatch => {
                let w_need = 0.8 + 0.9 * occupancy_ratio.clamp(0.0, 1.0);
                let w_fit = 1.4 - 0.5 * occupancy_ratio.clamp(0.0, 1.0);
                w_need * need + w_fit * lang_skill_fit + 0.3 * wait_norm
            }
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioParams {
    pub scenario_id: u32,
    pub disruption: Disruption,
    pub arrival_regime: u8,
    pub lang_regime: u8,
    pub cap_level: u8,
    pub rule: OperatingRule,
    pub policy: u8, // 0..8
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
        let lang_regime = (rem % NUM_LANG_REGIMES) as u8;
        rem /= NUM_LANG_REGIMES;
        let arrival_regime = (rem % NUM_ARRIVALS) as u8;
        rem /= NUM_ARRIVALS;
        let disruption = Disruption::from_idx(rem % NUM_DISRUPTIONS);

        Self {
            scenario_id: id,
            disruption,
            arrival_regime,
            lang_regime,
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
            2 => 1.10,
            _ => 1.28,
        }
    }

    pub fn arrival_rate_for_season(&self, season: usize, tick: usize) -> f64 {
        let base = match self.arrival_regime {
            0 => 8.0,
            1 => 12.0,
            2 => 11.5 + 4.5 * ((tick as f64) * 0.03).sin(),
            3 => {
                if (150..180).contains(&tick) {
                    22.0
                } else {
                    10.0
                }
            }
            4 => 13.0,
            5 => 11.5,
            6 => 11.0,
            7 => 9.0 + 2.5 * (season as f64),
            _ => 13.5,
        };
        let surge = match self.disruption {
            Disruption::D1ArrivalSurge if (120..170).contains(&tick) => 1.85,
            Disruption::D9CompoundSurgeHousing if (120..170).contains(&tick) => 1.65,
            _ => 1.0,
        };
        base * surge
    }

    pub fn language_support_factor(&self, tick: usize) -> f64 {
        let base = match self.lang_regime {
            0 => 1.30,
            1 => 1.00,
            2 => 0.84,
            3 => 0.74,
            _ => 0.78,
        };
        let shortage = match self.disruption {
            Disruption::D2InterpreterShortage if (180..220).contains(&tick) => 0.45,
            Disruption::D6FundingCut if (210..420).contains(&tick) => 0.78,
            _ => 1.0,
        };
        base * shortage
    }
}
