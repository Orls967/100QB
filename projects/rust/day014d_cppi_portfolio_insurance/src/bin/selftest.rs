use std::path::Path;

use day014d_cppi_portfolio_insurance::{run_pipeline, RunConfig};

fn main() {
    let mut cfg = RunConfig {
        n_sentinel: 8_000,
        n_grid: 1_000,
        write_outputs: false,
        ..Default::default()
    };

    let mut checksums = Vec::new();
    for w in [1usize, 4] {
        cfg.workers = w;
        let res = run_pipeline(&cfg, Path::new("/tmp/day014d_selftest")).expect("selftest failed");
        checksums.push(res.grid_checksum_fnv1a);
        for c in &res.criteria {
            if matches!(
                c.id.as_str(),
                "C01" | "C02" | "C04" | "C05" | "C06" | "C07" | "C08" | "C13" | "C14"
            ) {
                assert_eq!(c.status, "PASS", "Anchor criterion {} failed: {:?}", c.id, c);
            }
        }
    }
    assert_eq!(checksums[0], checksums[1], "Worker parity mismatch");
    println!("SELFTEST OK: checksum=0x{:016x}", checksums[0]);
}
