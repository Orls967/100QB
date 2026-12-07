#![forbid(unsafe_code)]

pub mod audit;
pub mod catalogs;
pub mod crowd;
pub mod ecosystems;
pub mod impact;
pub mod model;
pub mod output;
pub mod pairs;
pub mod quota;
pub mod registry;
pub mod report_svg;
pub mod rng;
pub mod routing;
pub mod scenarios;
pub mod stages;
pub mod stats;

use std::thread;

use model::{run_scenario_core, ScenarioResult};
use pairs::PairScratch;
use registry::Registry;
use scenarios::ScenarioParams;

pub fn run_scenarios_parallel(
    reg: &Registry,
    ids: &[u32],
    workers: usize,
    run_full_pairs: bool,
) -> Vec<ScenarioResult> {
    let w = workers.max(1).min(ids.len().max(1));
    let chunk_size = ids.len().div_ceil(w);
    let mut chunks_out: Vec<Vec<ScenarioResult>> = vec![Vec::new(); w];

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
                    let mut scratch = PairScratch::from_registry(reg);
                    let mut local = Vec::with_capacity(slice.len());
                    for &sid in slice {
                        let params = ScenarioParams::from_id(sid);
                        local.push(run_scenario_core(&params, &mut scratch, None, false, run_full_pairs));
                    }
                    local
                }),
            ));
        }
        for (t, h) in handles {
            chunks_out[t] = h.join().expect("worker thread panicked");
        }
    });

    let mut merged = Vec::with_capacity(ids.len());
    for chunk in chunks_out {
        merged.extend(chunk);
    }
    merged
}
