use crate::stock::{DisruptionProfile, EcoMedState, PolicyId};

/// Implements SIM-14 core mechanism `age_and_expire_stock`.
/// Ages batches and expires stock past shelf life; cold-chain failures accelerate expiry.
pub fn age_and_expire_stock(
    tick: usize,
    st: &mut EcoMedState,
    disruption: DisruptionProfile,
    pol: PolicyId,
) -> i64 {
    let total = st.total_stock();
    if total == 0 {
        return 0;
    }

    let util_ratio = ((total as f64) / (st.capacity.max(1) as f64)).min(1.5);
    st.buffer_util_accum += util_ratio;

    let cold_fail = (disruption == DisruptionProfile::D4ColdChainFailure
        && (150..180).contains(&tick)
        && st.cluster_id < 3)
        || (disruption == DisruptionProfile::D9CompoundOutageSurgeColdChain
            && (280..330).contains(&tick)
            && st.cluster_id < 3);

    let mut exp_rate = 0.04 + (1.0 / (st.shelf_life_scale + 4.0));
    if cold_fail {
        exp_rate *= 2.35;
    }
    if pol == PolicyId::Pol1LargerSafetyStock || pol == PolicyId::Pol8ComboSafetySecond {
        // Larger safety stock holds older inventory longer -> higher expiry exposure
        exp_rate *= 1.32;
    } else if pol == PolicyId::Pol5FefoRedistribution {
        exp_rate *= 0.65;
    }

    let mut recalled = 0i64;
    if disruption == DisruptionProfile::D2BatchQualityRecall
        && (240..260).contains(&tick)
        && st.cluster_id == 2
        && st.batches[1] > 0
    {
        recalled = 1;
        st.batches[1] -= 1;
    }

    let exp_near = ((st.batches[2] as f64) * exp_rate + 0.25) as i64;
    let exp_near = exp_near.min(st.batches[2]);
    st.batches[2] -= exp_near;

    let age_period = if cold_fail { 3 } else { 4 };
    if tick.is_multiple_of(age_period) {
        let m12 = st.batches[1] / 4;
        st.batches[1] -= m12;
        st.batches[2] += m12;

        let m01 = st.batches[0] / 5;
        st.batches[0] -= m01;
        st.batches[1] += m01;
    }

    let expired = exp_near + recalled;
    st.expired_stock += expired;
    expired
}
