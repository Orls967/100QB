use crate::registry::NUM_SUPPLY_CLUSTERS;
use crate::rng::Xoshiro256Pp;
use crate::stock::{DisruptionProfile, SupplyReliability};

/// Implements SIM-14 core mechanism `propagate_supplier_disruption`.
/// Models shared single-supplier outages and cluster-correlated cascading supply shocks.
pub fn propagate_supplier_disruption(
    g: &mut Xoshiro256Pp,
    tick: usize,
    supply_rel: SupplyReliability,
    disruption: DisruptionProfile,
    supplier_halted: &mut [bool; NUM_SUPPLY_CLUSTERS],
) -> f64 {
    for (c, halted) in supplier_halted.iter_mut().enumerate() {
        let base_halt = match supply_rel {
            SupplyReliability::Reliable => false,
            SupplyReliability::RareIndependent => g.next_f64() < 0.04,
            SupplyReliability::ClusteredSupplier => ((tick / 30) + c).is_multiple_of(7),
            SupplyReliability::LongBatchDelay => (tick % 45) < 10 && c < 4,
            SupplyReliability::QuotaConstrained => c >= 6 && (tick % 20) < 6,
        };
        *halted = base_halt;
    }

    // D1_SupplierOutage: single-source supplier halts for 40 ticks (180..220) across clusters 0..4
    if disruption == DisruptionProfile::D1SupplierOutage && (180..220).contains(&tick) {
        for halted in supplier_halted.iter_mut().take(5) {
            *halted = true;
        }
    }

    // D9_CompoundOutageSurgeColdChain: supplier halt during compound shock (280..330)
    if disruption == DisruptionProfile::D9CompoundOutageSurgeColdChain
        && (280..330).contains(&tick)
    {
        for halted in supplier_halted.iter_mut().take(6) {
            *halted = true;
        }
    }

    let mut quota_scale = match supply_rel {
        SupplyReliability::QuotaConstrained => 0.72,
        SupplyReliability::LongBatchDelay => 0.85,
        _ => 1.0,
    };

    if disruption == DisruptionProfile::D8TenderFailure && (210..420).contains(&tick) {
        quota_scale *= 0.65;
    }
    if disruption == DisruptionProfile::D6RuralTransportDisruption && (140..180).contains(&tick) {
        quota_scale *= 0.75;
    }

    quota_scale
}
