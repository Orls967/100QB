use crate::rng::Xoshiro256Pp;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DemandRegime {
    LowStable = 0,
    HighStable = 1,
    SeasonalOsc = 2,
    OutbreakSpike = 3,
    RightTailSpike = 4,
    RuralDominant = 5,
    HospitalDominant = 6,
    DelayedPulse = 7,
    ClusterCorrelated = 8,
}

impl DemandRegime {
    pub const COUNT: usize = 9;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::LowStable,
            1 => Self::HighStable,
            2 => Self::SeasonalOsc,
            3 => Self::OutbreakSpike,
            4 => Self::RightTailSpike,
            5 => Self::RuralDominant,
            6 => Self::HospitalDominant,
            7 => Self::DelayedPulse,
            _ => Self::ClusterCorrelated,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SupplyReliability {
    Reliable = 0,
    RareIndependent = 1,
    ClusteredSupplier = 2,
    LongBatchDelay = 3,
    QuotaConstrained = 4,
}

impl SupplyReliability {
    pub const COUNT: usize = 5;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::Reliable,
            1 => Self::RareIndependent,
            2 => Self::ClusteredSupplier,
            3 => Self::LongBatchDelay,
            _ => Self::QuotaConstrained,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CapacityLevel {
    Tight = 0,
    Baseline = 1,
    Expanded = 2,
    Abundant = 3,
}

impl CapacityLevel {
    pub const COUNT: usize = 4;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::Tight,
            1 => Self::Baseline,
            2 => Self::Expanded,
            _ => Self::Abundant,
        }
    }
    pub fn multiplier(self) -> f64 {
        match self {
            Self::Tight => 0.78,
            Self::Baseline => 1.00,
            Self::Expanded => 1.26,
            Self::Abundant => 1.52,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum OperationRule {
    FillRateFirst = 0,
    ShelfLifeFirst = 1,
    CostFirst = 2,
    EquityFirst = 3,
    BufferFirst = 4,
    AdaptiveReorder = 5,
}

impl OperationRule {
    pub const COUNT: usize = 6;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::FillRateFirst,
            1 => Self::ShelfLifeFirst,
            2 => Self::CostFirst,
            3 => Self::EquityFirst,
            4 => Self::BufferFirst,
            _ => Self::AdaptiveReorder,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DisruptionProfile {
    D0Nominal = 0,
    D1SupplierOutage = 1,
    D2BatchQualityRecall = 2,
    D3DemandSurge = 3,
    D4ColdChainFailure = 4,
    D5CustomsDelay = 5,
    D6RuralTransportDisruption = 6,
    D7ForecastBias = 7,
    D8TenderFailure = 8,
    D9CompoundOutageSurgeColdChain = 9,
}

impl DisruptionProfile {
    pub const COUNT: usize = 10;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::D0Nominal,
            1 => Self::D1SupplierOutage,
            2 => Self::D2BatchQualityRecall,
            3 => Self::D3DemandSurge,
            4 => Self::D4ColdChainFailure,
            5 => Self::D5CustomsDelay,
            6 => Self::D6RuralTransportDisruption,
            7 => Self::D7ForecastBias,
            8 => Self::D8TenderFailure,
            _ => Self::D9CompoundOutageSurgeColdChain,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum PolicyId {
    Pol0Control = 0,
    Pol1LargerSafetyStock = 1,
    Pol2SecondSupplier = 2,
    Pol3EmergencyFastTrack = 3,
    Pol4InterStoreTransfer = 4,
    Pol5FefoRedistribution = 5,
    Pol6SubstitutionProtocol = 6,
    Pol7ForecastOrdering = 7,
    Pol8ComboSafetySecond = 8,
}

impl PolicyId {
    pub const COUNT: usize = 9;
    pub fn from_usize(v: usize) -> Self {
        match v % Self::COUNT {
            0 => Self::Pol0Control,
            1 => Self::Pol1LargerSafetyStock,
            2 => Self::Pol2SecondSupplier,
            3 => Self::Pol3EmergencyFastTrack,
            4 => Self::Pol4InterStoreTransfer,
            5 => Self::Pol5FefoRedistribution,
            6 => Self::Pol6SubstitutionProtocol,
            7 => Self::Pol7ForecastOrdering,
            _ => Self::Pol8ComboSafetySecond,
        }
    }
}

#[derive(Clone, Debug, Default)]
pub struct EcoMedState {
    pub eco_id: usize,
    pub cluster_id: usize,
    pub capacity: i64,
    pub batches: [i64; 3], // 0=Fresh, 1=MidLife, 2=NearExpiry
    pub shelf_life_scale: f64,
    pub stockout_ticks: i64,
    pub shortage_ticks: i64,
    pub donor_stockout_ticks: i64,
    pub buffer_util_accum: f64,
    pub transfer_handling: i64,

    // Medicine Stock Ledger
    pub init_stock: i64,
    pub received_stock: i64,
    pub dispensed_stock: i64,
    pub expired_stock: i64,
    pub internal_in: i64,
    pub internal_out: i64,

    // Prescription Ledger
    pub init_waiting_rx: i64,
    pub arrived_rx: i64,
    pub filled_rx: i64,
    pub unfilled_rx: i64,
    pub waiting_rx: i64,
}

impl EcoMedState {
    pub fn new(
        g: &mut Xoshiro256Pp,
        eco_id: usize,
        cluster_id: usize,
        base_cap: i64,
        base_shelf: f64,
        cap_lvl: CapacityLevel,
        pol: PolicyId,
    ) -> Self {
        let mut cap = ((base_cap as f64) * cap_lvl.multiplier()) as i64;
        if pol == PolicyId::Pol1LargerSafetyStock || pol == PolicyId::Pol8ComboSafetySecond {
            cap = ((cap as f64) * 1.25) as i64;
        }
        cap = cap.max(12);

        let util = g.next_beta(2.5, 2.3);
        let mut init_total = ((cap as f64) * util) as i64;
        if pol == PolicyId::Pol1LargerSafetyStock {
            init_total = ((init_total as f64) * 1.38) as i64;
        } else if pol == PolicyId::Pol8ComboSafetySecond {
            init_total = ((init_total as f64) * 1.26) as i64;
        }
        init_total = init_total.min(cap).max(4);

        let b0 = init_total / 2;
        let b1 = init_total / 3;
        let b2 = init_total - b0 - b1;
        let shelf = g.next_weibull(1.9, base_shelf).max(6.0);

        Self {
            eco_id,
            cluster_id,
            capacity: cap,
            batches: [b0, b1, b2],
            shelf_life_scale: shelf,
            init_stock: init_total,
            ..Self::default()
        }
    }

    pub fn total_stock(&self) -> i64 {
        self.batches[0] + self.batches[1] + self.batches[2]
    }

    pub fn add_stock(&mut self, units: i64, tier: usize) {
        if units > 0 {
            self.batches[tier.min(2)] += units;
        }
    }

    pub fn consume(&mut self, units: i64, fefo: bool) -> i64 {
        if units <= 0 {
            return 0;
        }
        let mut rem = units;
        let mut taken = 0i64;
        let order = if fefo { [2, 1, 0] } else { [0, 1, 2] };
        for t in order {
            if rem <= 0 {
                break;
            }
            let take = rem.min(self.batches[t]);
            self.batches[t] -= take;
            taken += take;
            rem -= take;
        }
        taken
    }

    pub fn stock_ledger_residual(&self) -> i64 {
        let lhs = self.init_stock + self.received_stock + self.internal_in;
        let rhs =
            self.dispensed_stock + self.expired_stock + self.internal_out + self.total_stock();
        lhs - rhs
    }

    pub fn rx_ledger_residual(&self) -> i64 {
        let lhs = self.init_waiting_rx + self.arrived_rx;
        let rhs = self.filled_rx + self.unfilled_rx + self.waiting_rx;
        lhs - rhs
    }
}

pub fn generate_rx_arrivals(
    g: &mut Xoshiro256Pp,
    eco_id: usize,
    cluster_id: usize,
    tick: usize,
    regime: DemandRegime,
    disruption: DisruptionProfile,
) -> i64 {
    let cyc = tick % 210;
    let mut lambda = match regime {
        DemandRegime::LowStable => 3.0,
        DemandRegime::HighStable => 6.8,
        DemandRegime::SeasonalOsc => 4.6 + 2.2 * ((cyc as f64) * 0.03).sin(),
        DemandRegime::OutbreakSpike => {
            if (80..115).contains(&cyc) {
                9.5
            } else {
                4.2
            }
        }
        DemandRegime::RightTailSpike => {
            if cyc % 40 < 8 {
                9.2
            } else {
                4.0
            }
        }
        DemandRegime::RuralDominant => {
            if eco_id == 0 || eco_id == 25 {
                7.6
            } else {
                3.4
            }
        }
        DemandRegime::HospitalDominant => {
            if eco_id == 2 || eco_id == 1 {
                7.8
            } else {
                3.5
            }
        }
        DemandRegime::DelayedPulse => {
            if (100..145).contains(&cyc) {
                7.4
            } else {
                3.2
            }
        }
        DemandRegime::ClusterCorrelated => {
            if cluster_id < 3 {
                7.0
            } else {
                3.6
            }
        }
    };

    if disruption == DisruptionProfile::D3DemandSurge && (100..150).contains(&tick) {
        lambda *= 1.65;
    }
    if disruption == DisruptionProfile::D9CompoundOutageSurgeColdChain
        && (280..330).contains(&tick)
    {
        lambda *= 1.55;
    }

    let _drug_class = g.next_categorical(&[0.35, 0.30, 0.15, 0.20]);
    g.next_poisson(lambda)
}
