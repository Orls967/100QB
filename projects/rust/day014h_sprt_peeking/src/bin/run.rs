use day014h_sprt_peeking::jsonout::run_pipeline;
use std::path::PathBuf;
use std::time::Instant;

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let mut workers: usize = 4;
    let mut reps: usize = 20_000;
    let mut out_dir = PathBuf::from("../../../outputs/day014h");

    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            "--workers" if i + 1 < args.len() => {
                workers = args[i + 1].parse().expect("invalid workers");
                i += 2;
            }
            "--reps" if i + 1 < args.len() => {
                reps = args[i + 1].parse().expect("invalid reps");
                i += 2;
            }
            "--out-dir" if i + 1 < args.len() => {
                out_dir = PathBuf::from(&args[i + 1]);
                i += 2;
            }
            "--small" => {
                reps = 1000;
                i += 1;
            }
            _ => {
                i += 1;
            }
        }
    }

    let t0 = Instant::now();
    let summary = run_pipeline(&out_dir, workers, reps);
    let elapsed = t0.elapsed().as_secs_f64();
    println!(
        "day014h completed in {:.3}s | workers={} | reps={} | checksum={} | svgs={}",
        elapsed, workers, reps, summary.checksum, summary.svg_count
    );
}
