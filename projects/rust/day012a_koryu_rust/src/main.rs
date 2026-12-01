#![forbid(unsafe_code)]

use std::env;
use std::fs;
use std::path::{Path, PathBuf};
use std::time::Instant;

use day012a_koryu_rust::model::{
    run_ecosystem_control_benchmarks, verify_96_ecosystem_fixtures,
    verify_model_fixtures_and_negatives,
};
use day012a_koryu_rust::pairs::{build_pairs_table, test_holed_pair_table_negative_control};
use day012a_koryu_rust::registry::{
    audit_registry, build_entities_1088, build_role_compat_matrix, build_roles_352,
};
use day012a_koryu_rust::rng::{hex64, splitmix64_next, Xoshiro256};
use day012a_koryu_rust::scenarios::{build_factorial_jobs, hash_worker_run, run_factorial_workers};
use day012a_koryu_rust::stages::{finalize_results_json, run_full_175_stages};

fn count_rust_lines_in_dir(dir: &Path, logical: &mut usize, total: &mut usize) {
    let Ok(rd) = fs::read_dir(dir) else {
        return;
    };
    let mut entries: Vec<PathBuf> = rd.flatten().map(|e| e.path()).collect();
    entries.sort();
    for p in entries {
        if p.is_dir() {
            count_rust_lines_in_dir(&p, logical, total);
        } else if p.extension().and_then(|s| s.to_str()) == Some("rs") {
            if let Ok(txt) = fs::read_to_string(&p) {
                for ln in txt.lines() {
                    *total += 1;
                    let tr = ln.trim();
                    if !tr.is_empty() && !tr.starts_with("//") {
                        *logical += 1;
                    }
                }
            }
        }
    }
}

fn count_rust_lines() -> (usize, usize) {
    let mut logical = 0usize;
    let mut total = 0usize;
    count_rust_lines_in_dir(Path::new("src"), &mut logical, &mut total);
    count_rust_lines_in_dir(Path::new("tests"), &mut logical, &mut total);
    (logical, total)
}

fn run_cli_selftest() -> bool {
    let mut sm = 42u64;
    let a1 = splitmix64_next(&mut sm);
    let mut sm2 = 42u64;
    let a2 = splitmix64_next(&mut sm2);
    if a1 != a2 {
        eprintln!("selftest FAIL: splitmix64 non-deterministic");
        return false;
    }

    let mut r1 = Xoshiro256::new(999);
    let mut r2 = Xoshiro256::new(999);
    for _ in 0..16 {
        if r1.next_u64() != r2.next_u64() {
            eprintln!("selftest FAIL: xoshiro256++ non-deterministic");
            return false;
        }
    }

    let roles = build_roles_352();
    let compat = build_role_compat_matrix(&roles);
    let entities = build_entities_1088(&roles);
    let reg_audit = audit_registry(&roles, &entities);
    if !reg_audit.ok {
        eprintln!("selftest FAIL: registry audit {:?}", reg_audit);
        return false;
    }

    if !verify_model_fixtures_and_negatives() || !verify_96_ecosystem_fixtures() {
        eprintln!("selftest FAIL: model or 96-eco fixtures");
        return false;
    }

    let (_eco_b, distinct) = run_ecosystem_control_benchmarks();
    if distinct < 24 {
        eprintln!("selftest FAIL: distinct ecosystems {} < 24", distinct);
        return false;
    }

    let table = build_pairs_table(&entities, &compat);
    if !test_holed_pair_table_negative_control(&table) {
        eprintln!("selftest FAIL: holed pair table negative control");
        return false;
    }

    let h_a = hash_worker_run(&table, 4, true);
    let h_b = hash_worker_run(&table, 4, true);
    let h_1 = hash_worker_run(&table, 1, true);
    if h_a != h_b || h_a != h_1 {
        eprintln!("selftest FAIL: worker/determinism hash mismatch");
        return false;
    }

    println!(
        "SELFTEST OK: reg=1088/352/32, hole_neg_ctrl=OK, distinct_eco={}/32, hash={}",
        distinct,
        hex64(h_a)
    );
    true
}

fn parse_args(args: &[String]) -> (usize, PathBuf) {
    let mut workers = 8usize;
    let mut out = PathBuf::from("../../../outputs/day012a");
    let mut i = 0;
    while i < args.len() {
        if args[i] == "--workers" && i + 1 < args.len() {
            workers = args[i + 1].parse().unwrap_or(8);
            i += 2;
        } else if args[i] == "--out" && i + 1 < args.len() {
            out = PathBuf::from(&args[i + 1]);
            i += 2;
        } else {
            i += 1;
        }
    }
    (workers, out)
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 2 {
        eprintln!("Usage: koryu <selftest|small|run|bench|workers|finalize> [options]");
        std::process::exit(2);
    }

    let cmd = args[1].as_str();
    let (workers, out_dir) = parse_args(&args[2..]);
    let (logical_lines, total_lines) = count_rust_lines();

    match cmd {
        "selftest" => {
            if !run_cli_selftest() {
                std::process::exit(1);
            }
        }
        "small" => {
            if let Err(e) = run_full_175_stages(&out_dir, workers, true, logical_lines, total_lines)
            {
                eprintln!("small mode error: {}", e);
                std::process::exit(1);
            }
            println!("small mode complete -> {}", out_dir.display());
        }
        "run" => {
            let t0 = Instant::now();
            if let Err(e) =
                run_full_175_stages(&out_dir, workers, false, logical_lines, total_lines)
            {
                eprintln!("full run error: {}", e);
                std::process::exit(1);
            }
            println!(
                "full run complete in {:.3}s (workers={}, logical_lines={})",
                t0.elapsed().as_secs_f64(),
                workers,
                logical_lines
            );
        }
        "bench" => {
            let t0 = Instant::now();
            let roles = build_roles_352();
            let compat = build_role_compat_matrix(&roles);
            let entities = build_entities_1088(&roles);
            let table = build_pairs_table(&entities, &compat);
            let jobs = build_factorial_jobs(true);
            let (_res, h) = run_factorial_workers(&table, &jobs, workers);
            println!(
                "bench workers={} sc={} elapsed={:.4}s hash={}",
                workers,
                jobs.len(),
                t0.elapsed().as_secs_f64(),
                hex64(h)
            );
        }
        "workers" => {
            let w: usize = args.get(2).and_then(|s| s.parse().ok()).unwrap_or(1);
            let t0 = Instant::now();
            let roles = build_roles_352();
            let compat = build_role_compat_matrix(&roles);
            let entities = build_entities_1088(&roles);
            let table = build_pairs_table(&entities, &compat);
            let h = hash_worker_run(&table, w, true);
            println!(
                "workers={} elapsed={:.4}s hash={}",
                w,
                t0.elapsed().as_secs_f64(),
                hex64(h)
            );
        }
        "finalize" => {
            if let Err(e) = finalize_results_json(&out_dir) {
                eprintln!("finalize error: {}", e);
                std::process::exit(1);
            }
            println!("finalize complete -> {}/results.json", out_dir.display());
        }
        _ => {
            eprintln!("Unknown command: {}", cmd);
            std::process::exit(2);
        }
    }
}
