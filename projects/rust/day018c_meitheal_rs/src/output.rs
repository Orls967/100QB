use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::model::{ScenarioResult, TraceEntry};
use crate::rng::Fnv1a;

pub const CSV_HEADER: &str = "_scenario,disruption,demand,supply,cap_level,rule,policy,\
filled_prescription_unit,unfilled_prescription_unit,expired_stock_unit,stockout_tick,\
shortage_duration_tick,emergency_premium_credit_unit,order_lead_time_tick,\
buffer_stock_utilization_ratio,supplier_dependence_ratio,transfer_handling_unit,\
fill_rate_equity_gap_ratio,median_recovery_tick,pair_interaction_score,\
stock_residual,rx_residual,order_residual,observed_pairs,missing_pairs,self_pairs\n";

pub fn format_scenario_row(r: &ScenarioResult) -> String {
    format!(
        "{},{},{},{},{},{},{},{},{},{},{},{},{},{:.6},{:.6},{:.6},{},{:.6},{:.4},{:.6},{},{},{},{},{},{}\n",
        r.code,
        r.disruption,
        r.demand,
        r.supply,
        r.cap_level,
        r.rule,
        r.policy,
        r.filled_prescription_unit,
        r.unfilled_prescription_unit,
        r.expired_stock_unit,
        r.stockout_tick,
        r.shortage_duration_tick,
        r.emergency_premium_credit_unit,
        r.order_lead_time_tick,
        r.buffer_stock_utilization_ratio,
        r.supplier_dependence_ratio,
        r.transfer_handling_unit,
        r.fill_rate_equity_gap_ratio,
        r.median_recovery_tick,
        r.pair_interaction_score,
        r.stock_residual,
        r.rx_residual,
        r.order_residual,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs,
    )
}

pub fn write_scenarios_csv(
    out_dir: &Path,
    results: &[ScenarioResult],
    write_samples: bool,
) -> std::io::Result<String> {
    let csv_path = out_dir.join("scenarios_all.csv");
    let file = File::create(csv_path)?;
    let mut bw = BufWriter::with_capacity(1 << 20, file);
    let mut h = Fnv1a::new();

    bw.write_all(CSV_HEADER.as_bytes())?;
    h.write_str(CSV_HEADER);

    let samples_dir = out_dir.join("samples");
    if write_samples {
        fs::create_dir_all(&samples_dir)?;
    }
    let sample_head = CSV_HEADER
        .split_once(',')
        .map(|(_, rest)| rest)
        .unwrap_or(CSV_HEADER);

    for (i, r) in results.iter().enumerate() {
        let row = format_scenario_row(r);
        bw.write_all(row.as_bytes())?;
        h.write_str(&row);

        if write_samples && i < 60 {
            let sample_row = row.split_once(',').map(|(_, rest)| rest).unwrap_or(&row);
            let mut content = String::with_capacity(sample_head.len() + sample_row.len());
            content.push_str(sample_head);
            content.push_str(sample_row);
            fs::write(samples_dir.join(format!("sc_{i:05}.csv")), content.as_bytes())?;
        }
    }

    bw.flush()?;
    Ok(h.hex())
}

pub fn write_traces_csv(out_dir: &Path, traces: &[TraceEntry]) -> std::io::Result<()> {
    let tr_dir = out_dir.join("traces");
    fs::create_dir_all(&tr_dir)?;
    let file = File::create(tr_dir.join("trace_all_018c.csv"))?;
    let mut bw = BufWriter::new(file);
    bw.write_all(
        b"scenario,tick,event,filled_prescription_unit,unfilled_prescription_unit,expired_stock_unit,total_stock_unit\n",
    )?;
    for t in traces {
        let line = format!(
            "{},{},{},{},{},{},{}\n",
            t.scenario_code, t.tick, t.event, t.filled_rx, t.unfilled_rx, t.expired_stock, t.total_stock
        );
        bw.write_all(line.as_bytes())?;
    }
    bw.flush()
}
