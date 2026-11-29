mod io;
mod model;
mod rng;
mod scenario;
mod selftest;
mod stages_ad;
mod stages_eg;
mod stats;
mod svg;
mod weather;

use std::env;
use std::fs;
use std::path::Path;
use std::time::Instant;

use io::RunContext;
use model::build_coupling_matrix;
use scenario::{build_factorial_jobs, run_factorial};
use stages_ad::{run_groups_ad, SharedMetrics};
use stages_eg::run_groups_eg;
use weather::all_profiles;

fn count_effective_rust_lines() -> usize {
    let mut total = 0usize;
    if let Ok(entries) = fs::read_dir("src") {
        for ent in entries.flatten() {
            let p = ent.path();
            if p.extension().and_then(|e| e.to_str()) == Some("rs") {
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
    use std::fmt::Write;
    let weathers = all_profiles();
    let coupling = build_coupling_matrix();
    let jobs = build_factorial_jobs(small);
    let recs = run_factorial(&jobs, &weathers, &coupling, workers);
    let mut h = stats::FNV_OFFSET;
    let mut buf = String::with_capacity(64);
    for r in &recs {
        buf.clear();
        let _ = write!(buf, "{}:{:.6}:{:.6}:{:.6}", r.sc_num, r.max_temp_c, r.occ_degree_hours_over, r.elec_kwh);
        h = stats::fnv1a_bytes(buf.as_bytes(), h);
    }
    h
}

fn main() {
    let args: Vec<String> = env::args().collect();
    let cmd = args.get(1).map(|s| s.as_str()).unwrap_or("run");

    match cmd {
        "selftest" => {
            if let Err(e) = selftest::run_selftest() {
                eprintln!("[selftest] FAILED: {}", e);
                std::process::exit(1);
            }
        }
        "lines" => {
            let eff = count_effective_rust_lines();
            println!("Effective Rust lines in src/: {}", eff);
        }
        "workers" => {
            let w: usize = args.get(2).and_then(|s| s.parse().ok()).unwrap_or(4);
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            let h = hash_worker_run(w, small);
            println!("workers={} fnv1a={:016x}", w, h);
        }
        "run" | "all" => {
            let t_start = Instant::now();
            let small = env::var("SCALE").map(|v| v == "small").unwrap_or(false);
            let workers: usize = env::var("WORKERS")
                .ok()
                .and_then(|v| v.parse().ok())
                .unwrap_or(4);
            let rust_lines = count_effective_rust_lines();
            let rust_ver = env::var("RUSTC_VERSION").unwrap_or_else(|_| "rustc 1.93.1 (edition 2021 std)".to_string());
            let arch = std::env::consts::ARCH.to_string();
            let cores = std::thread::available_parallelism().map(|n| n.get()).unwrap_or(4);

            let passed = match selftest::run_selftest() {
                Ok(n) => n,
                Err(e) => {
                    eprintln!("[run] selftest failed: {}", e);
                    std::process::exit(1);
                }
            };

            // Verify 1/2/4 worker determinism on the factorial grid
            let h1 = hash_worker_run(1, small);
            let h2 = hash_worker_run(2, small);
            let h4 = hash_worker_run(4, small);
            let worker_hashes = [h1, h2, h4];

            let weathers = all_profiles();
            let coupling = build_coupling_matrix();
            let mut ctx = RunContext::new(small, workers, rust_lines, rust_ver, arch, cores);
            ctx.selftest_ok = true;
            let mut m = SharedMetrics::default();

            run_groups_ad(&mut ctx, &weathers, &coupling, &mut m, passed);
            run_groups_eg(&mut ctx, &weathers, &coupling, &mut m, &worker_hashes, true);

            ctx.total_elapsed_sec = t_start.elapsed().as_secs_f64();
            ctx.write_results_json(&worker_hashes, true);

            let _ = Path::new("out");
            println!(
                "[school_heat_atlas] Completed {} stages in {:.2}s | Files={} | SVGs={} | Det-CSV-FNV1a={} | Flags={}",
                ctx.stages.len(),
                ctx.total_elapsed_sec,
                ctx.files.len() + 2,
                ctx.svg_catalog.len(),
                ctx.combined_csv_hash_hex(),
                ctx.vacuous_flags.len()
            );
        }
        other => {
            eprintln!("Unknown command: {} (expected selftest | run | workers <N> | lines)", other);
            std::process::exit(2);
        }
    }
}
