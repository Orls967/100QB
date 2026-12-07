use crate::registry::NUM_CLUSTERS;
use crate::rng::Xoshiro256Pp;
use crate::scenarios::ScenarioConfig;

#[derive(Clone, Debug)]
pub struct TickEnvironment {
    pub arrivals_per_cluster: [i64; NUM_CLUSTERS],
    pub severe_share_per_cluster: [f64; NUM_CLUSTERS],
    pub link_quality: [f64; NUM_CLUSTERS],
    pub road_passability: [f64; NUM_CLUSTERS],
}

pub fn evaluate_connectivity_and_arrivals(
    tick: usize,
    sc: &ScenarioConfig,
    rng: &mut Xoshiro256Pp,
) -> TickEnvironment {
    let mut env = TickEnvironment {
        arrivals_per_cluster: [0; NUM_CLUSTERS],
        severe_share_per_cluster: [0.22; NUM_CLUSTERS],
        link_quality: [0.90; NUM_CLUSTERS],
        road_passability: [0.92; NUM_CLUSTERS],
    };

    let season_phase = (2.0 * std::f64::consts::PI * (tick as f64)) / 210.0;
    let base_rate = match sc.case_regime {
        0 => 3.4,
        1 => 5.2,
        2 => 5.0 + 2.1 * season_phase.sin(),
        3 => {
            if (140..185).contains(&tick) {
                10.5
            } else {
                4.4
            }
        }
        4 => 5.6,
        5 => 4.8 + 1.4 * season_phase.cos(),
        6 => 4.9,
        7 => 4.0 + 0.004 * (tick as f64),
        _ => 5.1,
    };

    let common_shock = if sc.case_regime == 8 || sc.disruption == 1 || sc.disruption == 9 {
        rng.sample_lognormal(0.15, 0.35).clamp(0.6, 2.5)
    } else {
        1.0
    };

    for c in 0..NUM_CLUSTERS {
        let mut rate = base_rate * (0.85 + 0.035 * (c as f64));
        if (sc.disruption == 1 || sc.disruption == 9) && c < 3 && (180..230).contains(&tick) {
            rate *= 2.15;
        }
        if sc.case_regime == 8 && c < 3 {
            rate *= common_shock;
        }
        env.arrivals_per_cluster[c] = rng.sample_poisson(rate).max(1);

        let mut sev: f64 = match sc.case_regime {
            4 => 0.34,
            5 => 0.28,
            _ => 0.21,
        };
        if (sc.disruption == 1 || sc.disruption == 9) && c < 3 && (180..230).contains(&tick) {
            sev += 0.08;
        }
        env.severe_share_per_cluster[c] = sev.clamp(0.10, 0.55);

        let base_link: f64 = match sc.conn_regime {
            0 => 0.93,
            1 => 0.66,
            2 => {
                if tick % 5 < 2 {
                    0.38
                } else {
                    0.88
                }
            }
            3 => {
                if rng.next_f64() < 0.14 {
                    0.22
                } else {
                    0.86
                }
            }
            _ => {
                if (3..=5).contains(&c) && rng.next_f64() < 0.30 {
                    0.28
                } else {
                    0.87
                }
            }
        };
        let mut lq = base_link;
        if sc.disruption == 2 && (3..=5).contains(&c) && (250..290).contains(&tick) {
            lq *= 0.20;
        }
        if sc.disruption == 7 && c < 3 && (340..370).contains(&tick) {
            lq *= 0.35;
        }
        env.link_quality[c] = lq.clamp(0.05, 0.99);

        let mut rp = 0.92 - 0.02 * (c as f64);
        if (sc.disruption == 3 || sc.disruption == 9) && (190..230).contains(&tick) {
            rp *= 0.35;
        }
        env.road_passability[c] = rp.clamp(0.12, 0.99);
    }

    env
}
