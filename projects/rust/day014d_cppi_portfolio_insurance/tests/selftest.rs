use std::path::Path;

use day014d_cppi_portfolio_insurance::{run_pipeline, RunConfig};

#[test]
fn selftest() {
    let mut cfg = RunConfig {
        n_sentinel: 8_000,
        n_grid: 1_000,
        write_outputs: false,
        workers: 1,
        ..Default::default()
    };
    let r1 = run_pipeline(&cfg, Path::new("/tmp/day014d_test")).expect("run w=1 failed");
    cfg.workers = 4;
    let r4 = run_pipeline(&cfg, Path::new("/tmp/day014d_test")).expect("run w=4 failed");

    assert_eq!(
        r1.grid_checksum_fnv1a, r4.grid_checksum_fnv1a,
        "Worker parity failed between 1 and 4 workers"
    );
    // In 8k-path quick selftest, all deterministic/non-rare-event anchors must pass
    for c in &r1.criteria {
        if matches!(
            c.id.as_str(),
            "C01" | "C02" | "C04" | "C05" | "C06" | "C07" | "C08" | "C13" | "C14"
        ) {
            assert_eq!(c.status, "PASS", "Anchor criterion {} failed: {:?}", c.id, c);
        }
    }
}
