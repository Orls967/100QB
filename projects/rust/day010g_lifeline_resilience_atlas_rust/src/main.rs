//! CLI entry point for LifelineResilienceAtlas (Kota Wanasagara).

mod audit;
mod cascade;
mod city;
mod config;
mod hazard;
mod io;
mod recovery;
mod rng;
mod scenario;
mod selftest;
mod stages_ad;
mod stages_eg;
mod stats;
mod svg;

use std::env;
use std::fs;
use std::process::Command;
use std::time::Instant;

use crate::city::CityLifeline;
use crate::io::{RunContext, SharedMetrics10g};
use crate::rng::{fnv1a_bytes, FNV_OFFSET};
use crate::scenario::{build_factorial_jobs, run_factorial};
use crate::selftest::run_selftest;
use crate::stages_ad::run_groups_ad;
use crate::stages_eg::run_groups_eg;

fn count_effective_rust_lines() -> usize {
    let mut total = 0usize;
    if let Ok(entries) = fs::read_dir("src") {
        for ent in entries.flatten() {
            let p = ent.path();
            if p.extension().and_then(|s| s.to_str()) == Some("rs") {
                if let Ok(txt) = fs::read_to_string(&p) {
                    for line in txt.lines() {
                        let t = line.trim();
                        if !t.is_empty() && !t.starts_with("//") {
                            total += 1;
                        }
                    }
                }
            }
        }
    }
    total
}

fn hash_worker_run(workers: usize, small: bool) -> u64 {
    let city = CityLifeline::build();
    let jobs = build_factorial_jobs(small);
    let recs = run_factorial(&city, &jobs, workers);
    let mut h = FNV_OFFSET;
    let mut buf = String::with_capacity(64);
    for r in recs {
        buf.clear();
        use std::fmt::Write;
        let _ = write!(buf, "{}:{:.4}:{:.2}:{:.4}", r.sc_num, r.weighted_loss_hr, r.t90_hr, r.disparity_hr);
        h = fnv1a_bytes(buf.as_bytes(), h);
    }
    h
}

fn rustc_version_str() -> String {
    Command::new("rustc")
        .arg("-V")
        .output()
        .ok()
        .and_then(|o| String::from_utf8(o.stdout).ok())
        .map(|s| s.trim().to_string())
        .unwrap_or_else(|| "rustc 1.93.1".to_string())
}

fn main() {
    let args: Vec<String> = env::args().collect();
    let cmd = args.get(1).map(|s| s.as_str()).unwrap_or("run");

    match cmd {
        "selftest" => {
            if let Err(e) = run_selftest() {
                eprintln!("[selftest] FAILED: {e}");
                std::process::exit(1);
            }
        }
        "lines" => {
            println!("Effective Rust lines: {}", count_effective_rust_lines());
        }
        "workers" => {
            let w = args.get(2).and_then(|s| s.parse::<usize>().ok()).unwrap_or(4);
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            println!("workers={w} fnv1a={:016x}", hash_worker_run(w, small));
        }
        "run" | "all" => {
            let t0 = Instant::now();
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            let workers = env::var("WORKERS")
                .ok()
                .and_then(|s| s.parse::<usize>().ok())
                .filter(|&w| w > 0)
                .unwrap_or(4);
            let rust_lines = count_effective_rust_lines();
            let st_out = match run_selftest() {
                Ok(o) => o,
                Err(e) => {
                    eprintln!("[run] selftest failed: {e}");
                    std::process::exit(1);
                }
            };

            let h1 = hash_worker_run(1, small);
            let h2 = hash_worker_run(2, small);
            let h4 = hash_worker_run(4, small);
            let worker_hashes = [h1, h2, h4];

            let city = CityLifeline::build();
            let cpus = std::thread::available_parallelism().map(|n| n.get()).unwrap_or(4);
            let mut ctx = RunContext::new(small, workers, rust_lines, rustc_version_str(), env::consts::ARCH.to_string(), cpus);
            ctx.selftest_ok = true;

            let mut m = SharedMetrics10g {
                selftest_out: st_out,
                hazard_range_viol: 0,
                dep_viol: 0,
                mono_viol: 0,
                total_scenarios: 0,
                mean_loss_hr: 0.0,
                mean_t90_hr: 0.0,
                worker_hashes,
                repeat_identical: true,
                broken_links: 0,
                bad_xml_count: 0,
                max_svg_bytes: 0,
                crn_reps: 0,
                crn_paired_diff: 0.0,
            };

            let st_out2 = run_selftest().unwrap();
            run_groups_ad(&mut ctx, &city, &mut m, st_out2);
            run_groups_eg(&mut ctx, &city, &mut m, worker_hashes, true);

            ctx.total_elapsed_sec = t0.elapsed().as_secs_f64();
            ctx.write_results_json(&m);

            println!(
                "[lifeline_resilience_atlas] Completed {} stages in {:.2}s | Files={} | SVGs={} | Det-CSV-FNV1a={} | Flags={}",
                ctx.stages.len(),
                ctx.total_elapsed_sec,
                ctx.csv_count + ctx.svg_catalog.len() + 2,
                ctx.svg_catalog.len(),
                ctx.combined_csv_hash_hex(),
                ctx.vacuous_flags.len()
            );
        }
        other => {
            eprintln!("Unknown command: {other} (expected selftest | run | workers <N> | lines)");
            std::process::exit(2);
        }
    }
}
