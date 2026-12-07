#![forbid(unsafe_code)]

pub mod audit;
pub mod capacity;
pub mod dispatch;
pub mod model;
pub mod output;
pub mod pairs;
pub mod registry;
pub mod report_svg;
pub mod rng;
pub mod scenarios;
pub mod stages;
pub mod stats;
pub mod transport;
pub mod triage;

use std::thread;

use model::{execute_kairos_scenario, KairosOutcome};
use pairs::PairsWorkspace;
use registry::KairosRegistry;
use scenarios::KairosScenario;

pub fn execute_kairos_parallel(
    reg: &KairosRegistry,
    ids: &[u32],
    workers: usize,
    run_full_pairs: bool,
) -> Vec<KairosOutcome> {
    let w = workers.max(1).min(ids.len().max(1));
    let chunk_size = ids.len().div_ceil(w);
    let mut chunks: Vec<Vec<KairosOutcome>> = vec![Vec::new(); w];

    thread::scope(|s| {
        let mut handles = Vec::with_capacity(w);
        for t in 0..w {
            let start = t * chunk_size;
            if start >= ids.len() {
                break;
            }
            let end = ((t + 1) * chunk_size).min(ids.len());
            let slice = &ids[start..end];
            handles.push((
                t,
                s.spawn(move || {
                    let mut ws = PairsWorkspace::build(reg);
                    let mut local = Vec::with_capacity(slice.len());
                    for &sid in slice {
                        let sc = KairosScenario::decode(sid);
                        local.push(execute_kairos_scenario(&sc, &mut ws, None, false, run_full_pairs));
                    }
                    local
                }),
            ));
        }
        for (t, h) in handles {
            chunks[t] = h.join().expect("worker thread panicked");
        }
    });

    let mut merged = Vec::with_capacity(ids.len());
    for c in chunks {
        merged.extend(c);
    }
    merged
}
