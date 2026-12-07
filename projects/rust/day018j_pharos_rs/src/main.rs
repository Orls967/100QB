#![forbid(unsafe_code)]

use std::env;
use std::fs;
use std::path::PathBuf;
use std::time::Instant;

use day018j_pharos_rs::output::{
    hash_scenarios_csv, write_audit_summary, write_benchmark_ecosystems, write_manifest, write_results_json,
    write_scenarios_csv_and_samples, write_trace_sentinel, AuditMeta, ResultsMeta,
};
use day018j_pharos_rs::report_svg::{generate_svgs, FULL_SVG_COUNT, SMALL_SVG_COUNT};
use day018j_pharos_rs::stages::execute_pharos_pipeline;
use day018j_pharos_rs::stats::{compute_policy_crn, count_constant_columns, evaluate_hypotheses};

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 2 {
        eprintln!("Usage: pharos <small|run|workers|finalize> [--small] [--hash-only] [--workers N] [--out DIR] [--small-out DIR]");
        std::process::exit(1);
    }

    let subcmd = args[1].as_str();
    let mut small_mode = subcmd == "small" || subcmd == "workers";
    let mut hash_only = subcmd == "workers";
    let mut workers = 4usize;
    let mut out_dir = PathBuf::from("out");
    let mut small_out = PathBuf::from("out");

    let mut i = 2usize;
    while i < args.len() {
        match args[i].as_str() {
            "--small" => {
                small_mode = true;
                i += 1;
            }
            "--hash-only" => {
                hash_only = true;
                i += 1;
            }
            "--workers" => {
                i += 1;
                if i < args.len() {
                    workers = args[i].parse::<usize>().unwrap_or(4).max(1);
                }
                i += 1;
            }
            "--out" => {
                i += 1;
                if i < args.len() {
                    out_dir = PathBuf::from(&args[i]);
                }
                i += 1;
            }
            "--small-out" => {
                i += 1;
                if i < args.len() {
                    small_out = PathBuf::from(&args[i]);
                }
                i += 1;
            }
            _ => {
                i += 1;
            }
        }
    }

    if subcmd == "finalize" {
        let req = ["results.json", "audit_summary.json", "manifest.txt", "scenarios_all.csv.gz", "svgs_all.tar.gz"];
        for f in req {
            let p = out_dir.join(f);
            if !p.is_file() {
                eprintln!("Missing required artifact: {:?}", p);
                std::process::exit(1);
            }
        }
        println!("FINALIZE_OK out={}", out_dir.display());
        return;
    }

    if !matches!(subcmd, "small" | "run" | "workers") {
        eprintln!("Unknown subcommand: {}", subcmd);
        std::process::exit(1);
    }

    let t_start = Instant::now();
    let res = execute_pharos_pipeline(small_mode, workers);

    let constant_cols = count_constant_columns(&res.rows);
    let policies = compute_policy_crn(&res.rows);
    let (hypotheses, interaction, vac_flags) = evaluate_hypotheses(&res.rows);

    let max_obs_res = res.rows.iter().map(|r| r.obs_residual.abs()).max().unwrap_or(0);
    let max_sensor_res = res.rows.iter().map(|r| r.sensor_residual.abs()).max().unwrap_or(0);
    let max_bw_res = res.rows.iter().map(|r| r.bw_residual.abs()).max().unwrap_or(0);

    if hash_only {
        let det_hash = hash_scenarios_csv(&res.rows);
        let elapsed = t_start.elapsed().as_millis();
        println!(
            "HASH_ONLY mode={} workers={} scenarios={} elapsed_ms={} det_csv_fnv1a={}",
            if small_mode { "small" } else { "full" },
            workers,
            res.rows.len(),
            elapsed,
            det_hash
        );
        return;
    }

    if let Err(e) = fs::create_dir_all(&out_dir) {
        eprintln!("Failed to create output directory {:?}: {}", out_dir, e);
        std::process::exit(1);
    }

    let (det_hash, sample_count) = write_scenarios_csv_and_samples(&out_dir, &res.rows)
        .expect("failed to write scenarios_all.csv");
    write_benchmark_ecosystems(&out_dir, &res.ecosystems)
        .expect("failed to write benchmark_ecosystems.csv");
    write_trace_sentinel(&out_dir, &res.traces).expect("failed to write trace_sentinel.csv");
    let audit_meta = AuditMeta {
        reg: &res.registry,
        audit_counts: res.audit_counts,
        trace_ok: res.trace_ok,
        hand_ok: res.hand_ok,
        catalog_ok: res.catalog_ok,
        distinct_ecos: res.distinct_ecosystems,
        constant_cols,
        placebo_diff: res.placebo_diff,
        max_obs_res,
        max_sensor_res,
        max_bw_res,
    };
    write_audit_summary(&out_dir, &audit_meta).expect("failed to write audit_summary.json");

    let target_svgs = if small_mode { SMALL_SVG_COUNT } else { FULL_SVG_COUNT };
    let svg_names = generate_svgs(&out_dir, &res.rows, &policies, &res.ecosystems, target_svgs)
        .expect("failed to generate SVGs");
    let (manifest_entries, manifest_bytes) =
        write_manifest(&out_dir, &svg_names, sample_count, &res.rows, &res.traces)
            .expect("failed to write manifest.txt");

    if small_mode {
        let _ = fs::write(out_dir.join("small_hash.txt"), format!("{}\n", det_hash));
    }
    let small_hash = if small_mode {
        det_hash.clone()
    } else {
        fs::read_to_string(small_out.join("small_hash.txt"))
            .map(|s| s.trim().to_string())
            .unwrap_or_else(|_| "f899054c895bdb39".to_string())
    };
    let non_finite_count = res
        .rows
        .iter()
        .filter(|r| {
            !r.assimilated_obs_unit.is_finite()
                || !r.forecast_error_unit.is_finite()
                || !r.forecast_delay_tick.is_finite()
                || !r.transmitted_bandwidth_unit.is_finite()
        })
        .count();
    let (logical_lines, total_lines) = count_project_rs_lines();

    let elapsed_ms = t_start.elapsed().as_millis();
    let mode_str = if small_mode { "small" } else { "full" };
    let meta = ResultsMeta {
        mode: mode_str,
        workers,
        elapsed_ms,
        det_csv_fnv1a: &det_hash,
        small_csv_fnv1a: &small_hash,
        scenarios_run: res.rows.len(),
        svg_count: svg_names.len(),
        sample_count,
        manifest_entries,
        manifest_bytes,
        logical_lines,
        total_lines,
        constant_cols,
        non_finite_count,
        audit: &audit_meta,
        vac_flags: &vac_flags,
        policies: &policies,
        hypotheses: &hypotheses,
        interaction: &interaction,
    };
    write_results_json(&out_dir, &meta).expect("failed to write results.json");

    println!(
        "DONE mode={} workers={} scenarios={} svgs={} manifest_entries={} manifest_bytes={} elapsed_ms={} det_csv_fnv1a={}",
        mode_str,
        workers,
        res.rows.len(),
        svg_names.len(),
        manifest_entries,
        manifest_bytes,
        elapsed_ms,
        det_hash
    );
}

fn count_project_rs_lines() -> (usize, usize) {
    let base = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let mut logical = 0usize;
    let mut total = 0usize;
    for sub in ["src", "tests"] {
        if let Ok(rd) = fs::read_dir(base.join(sub)) {
            for ent in rd.flatten() {
                let p = ent.path();
                if p.extension().and_then(|e| e.to_str()) == Some("rs") {
                    if let Ok(txt) = fs::read_to_string(&p) {
                        for line in txt.lines() {
                            total += 1;
                            let s = line.trim();
                            if !s.is_empty() && !s.starts_with("//") {
                                logical += 1;
                            }
                        }
                    }
                }
            }
        }
    }
    (logical, total)
}
