use std::path::PathBuf;
use std::time::Instant;

use day014d_cppi_portfolio_insurance::{run_pipeline, RunConfig};

fn main() {
    let mut cfg = RunConfig::default();
    let mut out_dir = PathBuf::from("outputs/day014d");
    let mut check_parity = false;

    let args: Vec<String> = std::env::args().collect();
    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            "--small" => {
                cfg.n_sentinel = 4_000;
                cfg.n_grid = 1_000;
            }
            "--workers" => {
                i += 1;
                if i < args.len() {
                    cfg.workers = args[i].parse().unwrap_or(8);
                }
            }
            "--seed" => {
                i += 1;
                if i < args.len() {
                    cfg.seed = args[i].parse().unwrap_or(20261203);
                }
            }
            "--out-dir" => {
                i += 1;
                if i < args.len() {
                    out_dir = PathBuf::from(&args[i]);
                }
            }
            "--no-outputs" => {
                cfg.write_outputs = false;
            }
            "--check-parity" => {
                check_parity = true;
            }
            _ => {}
        }
        i += 1;
    }

    if check_parity {
        let mut checksums = Vec::new();
        for w in [1usize, 2, 4, 8] {
            let mut p_cfg = cfg.clone();
            p_cfg.workers = w;
            p_cfg.write_outputs = false;
            let res = run_pipeline(&p_cfg, &out_dir).expect("parity run failed");
            println!(
                "workers={w} checksum=0x{:016x} pass={}/{}",
                res.grid_checksum_fnv1a,
                res.n_pass,
                res.criteria.len()
            );
            checksums.push(res.grid_checksum_fnv1a);
        }
        let first = checksums[0];
        assert!(
            checksums.iter().all(|&c| c == first),
            "Worker parity mismatch: {checksums:?}"
        );
        println!("PARITY OK: 0x{first:016x}");
        return;
    }

    let t0 = Instant::now();
    let summary = run_pipeline(&cfg, &out_dir).expect("pipeline failed");
    let elapsed = t0.elapsed().as_secs_f64();
    println!(
        "day014d done in {elapsed:.3}s | checksum=0x{:016x} | PASS={}/{} FAIL={} HAMPA={}",
        summary.grid_checksum_fnv1a,
        summary.n_pass,
        summary.criteria.len(),
        summary.n_fail,
        summary.n_hampa
    );
    for c in &summary.criteria {
        println!("  [{}] {}: {} (thr: {})", c.status, c.id, c.measured, c.threshold);
    }
}
