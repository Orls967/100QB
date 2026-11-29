//! CLI entry point for Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust).

mod biosecurity_analytics;
mod config;
mod eco_diagnostics;
mod entities_registry;
mod fixtures;
mod io;
mod model;
mod rng;
mod scenario;
mod selftest;
mod stages_ad;
mod stages_eg;
mod stats;
mod svg;

use crate::io::{count_effective_rust_lines, RunContext, SharedMetrics10j};
use crate::rng::{fnv1a_bytes, FNV_OFFSET};
use crate::scenario::{build_factorial_jobs, run_factorial};
use crate::selftest::run_selftest;
use crate::stages_ad::run_groups_ad;
use crate::stages_eg::run_groups_eg;
use crate::stats::fmt_fp4;
use std::env;
use std::process::Command;
use std::time::Instant;

fn hash_worker_run(workers: usize, small: bool) -> u64 {
    let jobs = build_factorial_jobs(small);
    let recs = run_factorial(&jobs, workers);
    let mut h = FNV_OFFSET;
    for r in recs {
        let line = format!(
            "{}:{}:{}:{}",
            r.sc_num,
            fmt_fp4(r.est_prob_fp),
            fmt_fp4(r.mangrove_spread),
            fmt_fp4(r.coral_est)
        );
        h = fnv1a_bytes(line.as_bytes(), h);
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
    let mut cmd = "run";
    let mut out_dir = "out".to_string();
    let mut workers_arg = 4usize;
    let mut i = 1usize;
    while i < args.len() {
        match args[i].as_str() {
            "--out" if i + 1 < args.len() => {
                out_dir = args[i + 1].clone();
                i += 2;
            }
            "selftest" | "lines" | "run" | "all" => {
                cmd = args[i].as_str();
                i += 1;
            }
            "workers" => {
                cmd = "workers";
                if i + 1 < args.len() {
                    if let Ok(w) = args[i + 1].parse::<usize>() {
                        if w > 0 {
                            workers_arg = w;
                        }
                    }
                    i += 2;
                } else {
                    i += 1;
                }
            }
            _ => i += 1,
        }
    }

    match cmd {
        "selftest" => match run_selftest() {
            Ok(o) => println!(
                "[selftest] OK | rng={:016x} zero_inv={} b0={} b7={}",
                o.rng_ref_u64,
                fmt_fp4(o.zero_intro_inv_fp),
                fmt_fp4(o.chronic_b0_inv_fp),
                fmt_fp4(o.chronic_b7_inv_fp)
            ),
            Err(e) => {
                eprintln!("[selftest] FAILED: {e}");
                std::process::exit(1);
            }
        },
        "lines" => println!("Effective Rust lines: {}", count_effective_rust_lines()),
        "workers" => {
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            println!(
                "workers={workers_arg} fnv1a={:016x}",
                hash_worker_run(workers_arg, small)
            );
        }
        "run" | "all" => {
            let t0 = Instant::now();
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            let workers = env::var("WORKERS")
                .ok()
                .and_then(|s| s.parse::<usize>().ok())
                .filter(|&w| w > 0)
                .unwrap_or(4);
            let st = match run_selftest() {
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

            let eff_lines = count_effective_rust_lines();
            let cpus = std::thread::available_parallelism()
                .map(|n| n.get())
                .unwrap_or(4);
            let mut ctx = RunContext::new(
                &out_dir,
                small,
                workers,
                eff_lines,
                "rust",
                &rustc_version_str(),
                env::consts::ARCH,
                cpus,
            );
            let mut m = SharedMetrics10j {
                range_viol: 0,
                negative_states: 0,
                total_scenarios: 0,
                mean_est_prob_fp: 0,
                mean_det_step_fp: 0,
                mean_native_impact_fp: 0,
                worker_hashes,
                repeat_identical: true,
                broken_links: 0,
                bad_xml_count: 0,
                max_svg_bytes: 0,
                crn_reps: 0,
                crn_paired_diff_fp: 0,
                fixture_max_err_fp: 0,
                zero_intro_ok: false,
                eco_bench_ok: [false; 4],
                selftest_ok: st.all_ok,
            };

            run_groups_ad(&mut ctx, &mut m, &st);
            run_groups_eg(&mut ctx, &mut m, worker_hashes, true);
            ctx.total_elapsed_sec = t0.elapsed().as_secs_f64();
            ctx.write_results_json(&m);

            println!(
                "[invasion_biosecurity_atlas_rust] Completed {} stages in {:.2}s | Files={} | SVGs={} | Det-CSV-FNV1a={} | Det-SVG-FNV1a={} | Flags={}",
                ctx.stages.len(),
                ctx.total_elapsed_sec,
                ctx.csv_count + ctx.svg_catalog.len() + 2,
                ctx.svg_catalog.len(),
                ctx.combined_csv_hash_hex(),
                ctx.combined_svg_hash_hex(),
                ctx.vacuous_flags.len()
            );
        }
        _ => std::process::exit(2),
    }
}
