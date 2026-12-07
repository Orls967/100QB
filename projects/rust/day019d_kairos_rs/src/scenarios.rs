//! Grid skenario 11e15 S33: 10 gangguan x 9 panggilan x 5 ruas jalan x 4 kapasitas x 6 aturan x 9 kebijakan = 97.200.

pub const GRID_DISRUPTIONS: usize = 10;
pub const GRID_CALL_REGIMES: usize = 9;
pub const GRID_ROAD_REGIMES: usize = 5;
pub const GRID_CAPACITIES: usize = 4;
pub const GRID_RULES: usize = 6;
pub const GRID_POLICIES: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    GRID_DISRUPTIONS * GRID_CALL_REGIMES * GRID_ROAD_REGIMES * GRID_CAPACITIES * GRID_RULES * GRID_POLICIES; // 97200
pub const TOTAL_TICKS: usize = 630;
pub const SEASON_TICKS: usize = 210;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EmsDisruption {
    D0Nominal,
    D1MassCasualty,
    D2TrafficGridlock,
    D3ERBoarding,
    D4CallCenterOutage,
    D5FleetShortage,
    D6FloodRoadClosure,
    D7StaffSickWave,
    D8HeatWave,
    D9CompoundMassCasualtyGridlock,
}

impl EmsDisruption {
    pub fn from_index(i: usize) -> Self {
        match i % GRID_DISRUPTIONS {
            0 => Self::D0Nominal,
            1 => Self::D1MassCasualty,
            2 => Self::D2TrafficGridlock,
            3 => Self::D3ERBoarding,
            4 => Self::D4CallCenterOutage,
            5 => Self::D5FleetShortage,
            6 => Self::D6FloodRoadClosure,
            7 => Self::D7StaffSickWave,
            8 => Self::D8HeatWave,
            _ => Self::D9CompoundMassCasualtyGridlock,
        }
    }

    pub fn label(self) -> &'static str {
        match self {
            Self::D0Nominal => "D0_Nominal",
            Self::D1MassCasualty => "D1_MassCasualty",
            Self::D2TrafficGridlock => "D2_TrafficGridlock",
            Self::D3ERBoarding => "D3_ERBoarding",
            Self::D4CallCenterOutage => "D4_CallCenterOutage",
            Self::D5FleetShortage => "D5_FleetShortage",
            Self::D6FloodRoadClosure => "D6_FloodRoadClosure",
            Self::D7StaffSickWave => "D7_StaffSickWave",
            Self::D8HeatWave => "D8_HeatWave",
            Self::D9CompoundMassCasualtyGridlock => "D9_CompoundMassCasualtyGridlock",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DispatchRule {
    NearestFirst,
    SeverityFirst,
    LoadBalanced,
    ReserveBased,
    TimeCritical,
    AdaptiveDispatch,
}

impl DispatchRule {
    pub fn from_index(i: usize) -> Self {
        match i % GRID_RULES {
            0 => Self::NearestFirst,
            1 => Self::SeverityFirst,
            2 => Self::LoadBalanced,
            3 => Self::ReserveBased,
            4 => Self::TimeCritical,
            _ => Self::AdaptiveDispatch,
        }
    }

    pub fn label(self) -> &'static str {
        match self {
            Self::NearestFirst => "RULE_0_NearestFirst",
            Self::SeverityFirst => "RULE_1_SeverityFirst",
            Self::LoadBalanced => "RULE_2_LoadBalanced",
            Self::ReserveBased => "RULE_3_ReserveBased",
            Self::TimeCritical => "RULE_4_TimeCritical",
            Self::AdaptiveDispatch => "RULE_5_AdaptiveDispatch",
        }
    }

    pub fn dispatch_score(
        self,
        acuity: f64,
        road_speed: f64,
        er_headroom: f64,
        reserve_ratio: f64,
    ) -> f64 {
        match self {
            Self::NearestFirst => 1.9 * road_speed + 0.30 * acuity,
            Self::SeverityFirst => 2.1 * acuity + 0.25 * road_speed,
            Self::LoadBalanced => 1.8 * er_headroom + 0.40 * acuity,
            Self::ReserveBased => 1.6 * reserve_ratio + 0.50 * acuity,
            Self::TimeCritical => 1.5 * acuity + 0.9 * road_speed,
            Self::AdaptiveDispatch => 1.1 * acuity + 0.8 * er_headroom + 0.5 * road_speed,
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct KairosScenario {
    pub scenario_id: u32,
    pub disruption: EmsDisruption,
    pub call_regime: u8,
    pub road_regime: u8,
    pub cap_level: u8,
    pub rule: DispatchRule,
    pub policy: u8,
}

impl KairosScenario {
    pub fn decode(id: u32) -> Self {
        let mut r = id as usize;
        let policy = (r % GRID_POLICIES) as u8;
        r /= GRID_POLICIES;
        let rule = DispatchRule::from_index(r % GRID_RULES);
        r /= GRID_RULES;
        let cap_level = (r % GRID_CAPACITIES) as u8;
        r /= GRID_CAPACITIES;
        let road_regime = (r % GRID_ROAD_REGIMES) as u8;
        r /= GRID_ROAD_REGIMES;
        let call_regime = (r % GRID_CALL_REGIMES) as u8;
        r /= GRID_CALL_REGIMES;
        let disruption = EmsDisruption::from_index(r % GRID_DISRUPTIONS);
        Self {
            scenario_id: id,
            disruption,
            call_regime,
            road_regime,
            cap_level,
            rule,
            policy,
        }
    }

    pub fn code(&self) -> String {
        format!("sc_{:05}", self.scenario_id)
    }

    pub fn capacity_scale(&self) -> f64 {
        match self.cap_level {
            0 => 0.78,
            1 => 0.94,
            2 => 1.12,
            _ => 1.30,
        }
    }

    pub fn call_arrival_rate(&self, season: usize, tick: usize) -> f64 {
        let base = match self.call_regime {
            0 => 8.5,
            1 => 12.0,
            2 => 11.5 + 4.5 * ((tick as f64) * 0.25).sin(),
            3 => if tick % 7 >= 5 { 15.5 } else { 10.0 },
            4 => if (140..170).contains(&tick) { 21.0 } else { 10.2 },
            5 => 13.0,
            6 => 11.0 + 3.0 * ((tick as f64) * 0.04).cos(),
            7 => 9.5 + 2.2 * (season as f64),
            _ => 13.8,
        };
        let surge = match self.disruption {
            EmsDisruption::D1MassCasualty if (120..170).contains(&tick) => 1.85,
            EmsDisruption::D8HeatWave if (260..300).contains(&tick) => 1.45,
            EmsDisruption::D9CompoundMassCasualtyGridlock if (120..170).contains(&tick) => 1.70,
            _ => 1.0,
        };
        base * surge
    }

    pub fn road_delay_factor(&self, tick: usize) -> f64 {
        let base = match self.road_regime {
            0 => 0.85,
            1 => 1.05,
            2 => 1.15 + 0.25 * ((tick as f64) * 0.25).sin().abs(),
            3 => 1.32,
            _ => 1.40,
        };
        let dis = match self.disruption {
            EmsDisruption::D2TrafficGridlock if (180..220).contains(&tick) => 1.65,
            EmsDisruption::D6FloodRoadClosure if (300..340).contains(&tick) => 1.55,
            EmsDisruption::D9CompoundMassCasualtyGridlock if (120..170).contains(&tick) => 1.50,
            _ => 1.0,
        };
        base * dis
    }

    pub fn is_surge_window(&self, tick: usize) -> bool {
        match self.disruption {
            EmsDisruption::D1MassCasualty | EmsDisruption::D9CompoundMassCasualtyGridlock => {
                (120..170).contains(&tick)
            }
            EmsDisruption::D2TrafficGridlock | EmsDisruption::D3ERBoarding => {
                (180..220).contains(&tick)
            }
            EmsDisruption::D4CallCenterOutage => (240..270).contains(&tick),
            EmsDisruption::D5FleetShortage | EmsDisruption::D7StaffSickWave => {
                (210..420).contains(&tick)
            }
            EmsDisruption::D6FloodRoadClosure => (300..340).contains(&tick),
            EmsDisruption::D8HeatWave => (260..300).contains(&tick),
            EmsDisruption::D0Nominal => false,
        }
    }

    pub fn grid_cell_tuple(&self) -> (u8, u8, u8, u8, u8, u8) {
        (
            self.disruption as u8,
            self.call_regime,
            self.road_regime,
            self.cap_level,
            self.rule as u8,
            self.policy,
        )
    }
}
