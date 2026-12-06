use crate::registry::{EcoTier, Registry, NUM_ECOSYSTEMS};
use crate::rng::Xoshiro256Pp;
use crate::stock::{CapacityLevel, DisruptionProfile, EcoMedState, OperationRule, PolicyId};

#[derive(Clone, Copy, Debug, Default)]
pub struct PendingOrder {
    pub active: bool,
    pub eco_id: usize,
    pub units: i64,
    pub arrive_tick: usize,
    pub is_emergency: bool,
}

#[derive(Clone, Debug, Default)]
pub struct OrderLedger {
    pub init_open_orders: i64,
    pub placed_orders: i64,
    pub delivered_orders: i64,
    pub cancelled_orders: i64,
    pub open_orders: i64,
    pub emergency_premium_credit: i64,
    pub lead_time_sum: i64,
    pub delivered_count: i64,
}

impl OrderLedger {
    pub fn residual(&self) -> i64 {
        let lhs = self.init_open_orders + self.placed_orders;
        let rhs = self.delivered_orders + self.cancelled_orders + self.open_orders;
        lhs - rhs
    }
}

pub fn reorder_priority(
    rule: OperationRule,
    st: &EcoMedState,
    fill_deficit: f64,
    lead_ticks: f64,
) -> f64 {
    let inv_ratio = (st.total_stock() as f64) / (st.capacity.max(1) as f64);
    let near_exp = st.batches[2] as f64;
    match rule {
        OperationRule::FillRateFirst => fill_deficit * 12.0 + (1.0 - inv_ratio) * 5.0,
        OperationRule::ShelfLifeFirst => (1.0 - inv_ratio) * 6.0 - near_exp * 0.4,
        OperationRule::CostFirst => (1.0 - inv_ratio) * 8.0 / (1.0 + lead_ticks * 0.2),
        OperationRule::EquityFirst => {
            if inv_ratio < 0.25 {
                18.0
            } else {
                (1.0 - inv_ratio) * 6.0
            }
        }
        OperationRule::BufferFirst => (0.65 - inv_ratio).max(0.0) * 14.0,
        OperationRule::AdaptiveReorder => {
            fill_deficit * 8.0 + (1.0 - inv_ratio) * 7.0 - near_exp * 0.2
        }
    }
}

/// Implements SIM-14 core mechanism `place_replenishment_orders`.
pub struct OrderStepCtx<'a> {
    pub tick: usize,
    pub total_ticks: usize,
    pub cap_lvl: CapacityLevel,
    pub rule: OperationRule,
    pub disruption: DisruptionProfile,
    pub pol: PolicyId,
    pub supplier_halted: &'a [bool; 10],
    pub quota_scale: f64,
}

pub fn place_replenishment_orders(
    g: &mut Xoshiro256Pp,
    reg: &Registry,
    states: &mut [EcoMedState],
    pending: &mut [PendingOrder],
    ledger: &mut OrderLedger,
    ctx: &OrderStepCtx<'_>,
) {
    let tick = ctx.tick;
    let total_ticks = ctx.total_ticks;
    let cap_lvl = ctx.cap_lvl;
    let rule = ctx.rule;
    let disruption = ctx.disruption;
    let pol = ctx.pol;
    let supplier_halted = ctx.supplier_halted;
    let quota_scale = ctx.quota_scale;
    // 1. Deliver arriving orders (or cancel if past horizon/recall)
    for slot in pending.iter_mut() {
        if slot.active && slot.arrive_tick == tick {
            let st = &mut states[slot.eco_id];
            let space = (st.capacity - st.total_stock()).max(0);
            let recv = slot.units.min(space);
            let canc = slot.units - recv;
            if recv > 0 {
                st.add_stock(recv, 0);
                st.received_stock += recv;
            }
            ledger.delivered_orders += recv;
            ledger.cancelled_orders += canc;
            ledger.open_orders -= slot.units;
            slot.active = false;
        }
    }

    // 2. Place new orders every 4 ticks (or every 2 ticks under POL_3 emergency fast-track)
    let period = if pol == PolicyId::Pol3EmergencyFastTrack {
        2
    } else {
        4
    };
    if !tick.is_multiple_of(period) || tick >= total_ticks - 12 {
        return;
    }

    let mut base_lead = match cap_lvl {
        CapacityLevel::Tight => 7,
        CapacityLevel::Baseline => 5,
        CapacityLevel::Expanded => 4,
        CapacityLevel::Abundant => 3,
    };
    if disruption == DisruptionProfile::D5CustomsDelay && (210..420).contains(&tick) {
        base_lead += 4;
    }

    for (e, st) in states.iter().enumerate() {
        let tier = reg.ecosystems[e].tier;
        if tier != EcoTier::DownstreamDispensing && tier != EcoTier::DistributorHub {
            continue;
        }
        let mut target_frac = 0.52;
        if pol == PolicyId::Pol1LargerSafetyStock {
            target_frac = 0.82;
        } else if pol == PolicyId::Pol8ComboSafetySecond {
            target_frac = 0.72;
        } else if pol == PolicyId::Pol7ForecastOrdering {
            target_frac = if disruption == DisruptionProfile::D7ForecastBias
                && (210..420).contains(&tick)
            {
                0.92
            } else {
                0.64
            };
        }

        let target = ((st.capacity as f64) * target_frac) as i64;
        if st.total_stock() >= target {
            continue;
        }

        // Check single-supplier halt (POL_2 second supplier mitigates single-source halt after qualification lag)
        let halted = supplier_halted[st.cluster_id];
        let mut is_emergency = false;
        let mut lead = base_lead;
        if halted {
            if (pol == PolicyId::Pol2SecondSupplier || pol == PolicyId::Pol8ComboSafetySecond)
                && tick >= 190
            {
                lead += 2; // secondary supplier qualification lag
            } else if pol == PolicyId::Pol3EmergencyFastTrack {
                is_emergency = true;
                lead = 2; // emergency fast-track bypasses single supplier
            } else {
                continue;
            }
        } else if pol == PolicyId::Pol3EmergencyFastTrack && st.total_stock() < st.capacity / 4 {
            is_emergency = true;
            lead = 2;
        }

        if tick + lead >= total_ticks {
            continue;
        }

        let Some(free_idx) = pending.iter().position(|p| !p.active) else {
            break;
        };

        let fill_def = (st.unfilled_rx as f64) / ((st.filled_rx + st.unfilled_rx + 1) as f64);
        let _prio = reorder_priority(rule, st, fill_def, lead as f64);

        let batch_mult = g.next_log_normal(0.0, 0.22);
        let raw_qty = ((target - st.total_stock()) as f64 * batch_mult * quota_scale) as i64;
        let qty = raw_qty.clamp(2, 24);

        pending[free_idx] = PendingOrder {
            active: true,
            eco_id: e,
            units: qty,
            arrive_tick: tick + lead,
            is_emergency,
        };
        ledger.placed_orders += qty;
        ledger.open_orders += qty;
        ledger.lead_time_sum += lead as i64;
        ledger.delivered_count += 1;
        if is_emergency {
            ledger.emergency_premium_credit += qty * 5;
        }
    }
}

pub fn execute_inter_store_transfers(
    reg: &Registry,
    states: &mut [EcoMedState],
    pol: PolicyId,
) {
    if pol != PolicyId::Pol4InterStoreTransfer && pol != PolicyId::Pol5FefoRedistribution {
        return;
    }
    let fefo = pol == PolicyId::Pol5FefoRedistribution;
    for dst in 0..NUM_ECOSYSTEMS {
        if reg.ecosystems[dst].tier != EcoTier::DownstreamDispensing {
            continue;
        }
        if states[dst].total_stock() > states[dst].capacity / 3 {
            continue;
        }
        // Find a donor store with surplus (POL_4 transfers from pharmacies/clinics, depleting donor)
        let mut best_src = None;
        let mut best_avail = 6i64;
        for (src, st) in states.iter().enumerate() {
            if src == dst {
                continue;
            }
            let t = reg.ecosystems[src].tier;
            if (t == EcoTier::DownstreamDispensing || t == EcoTier::DistributorHub)
                && st.total_stock() > best_avail
            {
                best_avail = st.total_stock();
                best_src = Some(src);
            }
        }
        if let Some(src) = best_src {
            let move_qty = (best_avail / 3).min(8);
            let space = (states[dst].capacity - states[dst].total_stock()).max(0);
            let actual = move_qty.min(space);
            if actual > 0 {
                let taken = states[src].consume(actual, fefo);
                states[src].internal_out += taken;
                states[src].transfer_handling += taken;
                if states[src].total_stock() <= 2 {
                    states[src].donor_stockout_ticks += 1;
                }
                states[dst].add_stock(taken, 1);
                states[dst].internal_in += taken;
                states[dst].transfer_handling += taken;
            }
        }
    }
}
