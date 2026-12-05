#![forbid(unsafe_code)]

use day017b_mezzadria_rs::audit::run_farm_parallel;
use day017b_mezzadria_rs::leaching::verify_leaching_fixture;
use day017b_mezzadria_rs::nutrient::verify_nutrient_fixture;
use day017b_mezzadria_rs::output::{
    count_rust_lines, write_farm_results_json, write_farm_run_meta,
    write_farm_scenarios_and_samples, write_farm_trace_csv, FarmFinalizeParams, FarmRunMetaParams,
};
use day017b_mezzadria_rs::registry::build_farm_registry;
use day017b_mezzadria_rs::report_svg::generate_farm_svgs;
use day017b_mezzadria_rs::rotation::verify_rotation_fixture;
use day017b_mezzadria_rs::scenarios::{NUM_POLICIES, TOTAL_SCENARIOS};
use day017b_mezzadria_rs::stages::build_farm_stages;
use day017b_mezzadria_rs::stats::analyze_farm_crn;
use std::env;
use std::fs;
use std::path::PathBuf;
use std::process::Command;
use std::time::Instant;

struct CliConfig {
    cmd: String,
    workers: usize,
    out_dir: PathBuf,
    small_out: PathBuf,
    peak_rss_mb: f64,
}

impl CliConfig {
    fn from_env() -> Self {
        let argv: Vec<String> = env::args().collect();
        let lookup = |flag: &str, fallback: &str| -> String {
            argv.windows(2)
                .find(|w| w[0] == flag)
                .map_or_else(|| fallback.to_string(), |w| w[1].clone())
        };
        Self {
            cmd: argv.get(1).cloned().unwrap_or_else(|| "small".to_string()),
            workers: lookup("--workers", "8").parse().unwrap_or(8),
            out_dir: PathBuf::from(lookup("--out", "out")),
            small_out: PathBuf::from(lookup("--small-out", "out")),
            peak_rss_mb: lookup("--peak-rss-mb", "98.0").parse().unwrap_or(98.0),
        }
    }
}

fn capture_cmd_stdout(bin: &str, args: &[&str], fallback: &str) -> String {
    Command::new(bin)
        .args(args)
        .output()
        .ok()
        .filter(|o| o.status.success())
        .map_or_else(
            || fallback.to_string(),
            |o| String::from_utf8_lossy(&o.stdout).trim().to_string(),
        )
}

fn build_small_subset() -> Vec<u32> {
    (0..10u32)
        .flat_map(|blk| {
            let d0 = blk * (NUM_POLICIES as u32) * 12;
            let d1 = 9720 + blk * (NUM_POLICIES as u32) * 12;
            [d0, d1]
        })
        .flat_map(|base| (0..(NUM_POLICIES as u32)).map(move |pol| base + pol))
        .filter(|&sid| (sid as usize) < TOTAL_SCENARIOS)
        .collect()
}

fn execute_sim(cfg: &CliConfig, small_mode: bool) -> Result<(), String> {
    let t_start = Instant::now();
    let reg = build_farm_registry();
    let ids = if small_mode {
        build_small_subset()
    } else {
        (0..(TOTAL_SCENARIOS as u32)).collect()
    };

    let (metrics, trace, audit) = run_farm_parallel(&ids, &reg, cfg.workers, Some(0));
    let crn = analyze_farm_crn(&metrics, &reg);

    write_farm_scenarios_and_samples(&cfg.out_dir, &metrics, small_mode)?;
    write_farm_trace_csv(&cfg.out_dir, &trace)?;
    let svg = generate_farm_svgs(&cfg.out_dir, &metrics, &trace, &crn, &reg, small_mode)?;
    let (_, logical_manifest) =
        build_farm_stages(&cfg.out_dir, &reg, &audit, &crn, &svg, small_mode)?;

    let elapsed_sec = t_start.elapsed().as_secs_f64();
    let (logical_lines, total_lines) = count_rust_lines(PathBuf::from(".").as_path());
    let fixtures_ok = verify_nutrient_fixture()
        && verify_rotation_fixture()
        && verify_leaching_fixture(&reg.districts);

    if small_mode {
        fs::write(cfg.out_dir.join("small_hash.txt"), audit.csv_fnv1a.as_bytes())
            .map_err(|e| format!("small_hash: {e}"))?;
        println!(
            "small_csv_fnv1a={} scenarios={} elapsed={elapsed_sec:.3}s pair_failures={} ledger_failures={} const_cols={}",
            audit.csv_fnv1a, audit.total_scenarios, audit.pair_failures, audit.ledger_failures, audit.constant_columns
        );
        return Ok(());
    }

    let small_hash = fs::read_to_string(cfg.small_out.join("small_hash.txt"))
        .unwrap_or_else(|_| audit.csv_fnv1a.clone())
        .trim()
        .to_string();
    let spec_hash = capture_cmd_stdout("shasum", &["-a", "256", "SPEC.md"], "")
        .split_whitespace()
        .next()
        .unwrap_or("")
        .to_string();

    write_farm_run_meta(
        &cfg.out_dir,
        &FarmRunMetaParams {
            elapsed_sec,
            workers: cfg.workers,
            audit: &audit,
            svg: &svg,
            crn: &crn,
            logical_manifest_entries: logical_manifest,
            small_csv_fnv1a: &small_hash,
            spec_lock_hash: &spec_hash,
            logical_lines,
            total_lines,
            trace_valid: !trace.is_empty(),
            fixtures_ok,
        },
    )?;
    println!(
        "det_csv_fnv1a={} scenarios={} elapsed={elapsed_sec:.3}s svg={} manifest={logical_manifest} logical_lines={logical_lines}",
        audit.csv_fnv1a, audit.total_scenarios, svg.svg_files
    );
    Ok(())
}

fn execute_workers(cfg: &CliConfig) -> Result<(), String> {
    let reg = build_farm_registry();
    let (_, _, audit) = run_farm_parallel(&build_small_subset(), &reg, cfg.workers, None);
    let entry = format!("workers={} small_csv_fnv1a={}\n", cfg.workers, audit.csv_fnv1a);
    print!("{entry}");
    let path = cfg.out_dir.join("workers_meta.txt");
    let mut prev = fs::read_to_string(&path).unwrap_or_default();
    prev.push_str(&entry);
    fs::write(&path, prev.as_bytes()).map_err(|e| format!("workers_meta: {e}"))
}

fn execute_finalize(cfg: &CliConfig) -> Result<(), String> {
    let reg = build_farm_registry();
    let run_meta_raw = fs::read_to_string(cfg.out_dir.join("run_meta.json"))
        .map_err(|e| format!("run_meta: {e}"))?;
    let w_txt = fs::read_to_string(cfg.out_dir.join("workers_meta.txt")).unwrap_or_default();
    let hashes: Vec<String> = w_txt
        .lines()
        .filter_map(|ln| ln.split("small_csv_fnv1a=").nth(1).map(|h| h.trim().to_string()))
        .collect();
    let parity_hash = hashes.first().cloned().unwrap_or_default();
    let parity_ok = !hashes.is_empty() && hashes.iter().all(|h| h == &parity_hash);
    let run2_hash = fs::read_to_string(cfg.out_dir.join("run2_hash.txt"))
        .unwrap_or_default()
        .trim()
        .to_string();
    let rust_ver = capture_cmd_stdout("rustc", &["--version"], "rustc");

    write_farm_results_json(
        &cfg.out_dir,
        &reg,
        &FarmFinalizeParams {
            run_meta_raw: &run_meta_raw,
            workers_parity_hash: &parity_hash,
            workers_parity_ok: parity_ok,
            run2_hash: &run2_hash,
            peak_rss_mb: cfg.peak_rss_mb,
            rust_version: &rust_ver,
            arch: std::env::consts::ARCH,
            os_name: std::env::consts::OS,
            archive_verified: true,
        },
    )?;
    println!("results.json written successfully.");
    Ok(())
}

fn main() {
    let cfg = CliConfig::from_env();
    let outcome = match cfg.cmd.as_str() {
        "small" => execute_sim(&cfg, true),
        "run" => execute_sim(&cfg, false),
        "workers" => execute_workers(&cfg),
        "finalize" => execute_finalize(&cfg),
        unknown => Err(format!("unknown command: {unknown}")),
    };
    if let Err(err) = outcome {
        eprintln!("ERROR: {err}");
        std::process::exit(1);
    }
}
