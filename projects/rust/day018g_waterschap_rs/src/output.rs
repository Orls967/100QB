use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::model::{ScenarioRow, TraceEntry};
use crate::rng::{fmt_f64, Fnv1a};
use crate::scenarios::{
    CAP_LEVEL_NAMES, DISRUPTION_NAMES, FLOW_REGIME_NAMES, POLICY_NAMES, RULE_NAMES,
    SED_REGIME_NAMES,
};

pub const CSV_HEADER: &str = "_scenario,disruption,sed_regime,flow_regime,cap_level,rule,policy,flood_stage_exceedance_tick,channel_depth_deficit_unit,deposited_load_unit,exported_load_unit,downstream_deposition_unit,dredged_spoil_unit,disposed_spoil_unit,habitat_disturbance_unit,spoil_handling_cost_unit,navigation_delay_tick,dredging_fund_ratio,median_recovery_tick,levy_burden_index,pair_flux_index,sed_residual,fund_residual,spoil_residual,observed_pairs,missing_pairs,self_pairs\n";

pub fn format_scenario_row(r: &ScenarioRow, buf: &mut String) {
    use std::fmt::Write;
    buf.clear();
    let _ = write!(
        buf,
        "sc_{:05},{},{},{},{},{},{},",
        r.scenario_id,
        DISRUPTION_NAMES[r.disruption],
        SED_REGIME_NAMES[r.sed_regime],
        FLOW_REGIME_NAMES[r.flow_regime],
        CAP_LEVEL_NAMES[r.cap_level],
        RULE_NAMES[r.rule],
        POLICY_NAMES[r.policy]
    );
    fmt_f64(r.flood_stage_exceedance_tick, 2, buf);
    buf.push(',');
    fmt_f64(r.channel_depth_deficit_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.deposited_load_unit, 2, buf);
    buf.push(',');
    fmt_f64(r.exported_load_unit, 2, buf);
    buf.push(',');
    fmt_f64(r.downstream_deposition_unit, 2, buf);
    buf.push(',');
    fmt_f64(r.dredged_spoil_unit, 2, buf);
    buf.push(',');
    fmt_f64(r.disposed_spoil_unit, 2, buf);
    buf.push(',');
    fmt_f64(r.habitat_disturbance_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.spoil_handling_cost_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.navigation_delay_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.dredging_fund_ratio, 6, buf);
    buf.push(',');
    fmt_f64(r.median_recovery_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.levy_burden_index, 4, buf);
    buf.push(',');
    fmt_f64(r.pair_flux_index, 4, buf);
    let _ = writeln!(
        buf,
        ",{},{},{},{},{},{}",
        r.sed_residual,
        r.fund_residual,
        r.spoil_residual,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs
    );
}

pub fn hash_scenarios_csv(rows: &[ScenarioRow]) -> String {
    let mut h = Fnv1a::new();
    h.update_bytes(CSV_HEADER.as_bytes());
    let mut line = String::with_capacity(512);
    for r in rows {
        format_scenario_row(r, &mut line);
        h.update_bytes(line.as_bytes());
    }
    h.hex()
}

pub fn write_scenarios_csv(out_dir: &Path, rows: &[ScenarioRow], write_samples: bool) -> String {
    let csv_path = out_dir.join("scenarios_all.csv");
    let file = File::create(&csv_path).expect("create scenarios_all.csv");
    let mut w = BufWriter::with_capacity(1 << 20, file);
    let mut h = Fnv1a::new();
    w.write_all(CSV_HEADER.as_bytes()).expect("write header");
    h.update_bytes(CSV_HEADER.as_bytes());

    let samples_dir = out_dir.join("samples");
    if write_samples {
        fs::create_dir_all(&samples_dir).expect("create samples dir");
    }

    let mut line = String::with_capacity(512);
    for (idx, r) in rows.iter().enumerate() {
        format_scenario_row(r, &mut line);
        w.write_all(line.as_bytes()).expect("write row");
        h.update_bytes(line.as_bytes());

        if write_samples && idx < 60 {
            let sp = samples_dir.join(format!("sc_{:05}.csv", idx));
            let mut sf = File::create(sp).expect("create sample csv");
            let hdr_no_sc = CSV_HEADER.split_once(',').map(|x| x.1).unwrap_or(CSV_HEADER);
            let line_no_sc = line.split_once(',').map(|x| x.1).unwrap_or(&line);
            sf.write_all(hdr_no_sc.as_bytes()).expect("sample hdr");
            sf.write_all(line_no_sc.as_bytes()).expect("sample row");
        }
    }
    w.flush().expect("flush scenarios_all.csv");
    h.hex()
}

pub fn write_traces_csv(out_dir: &Path, traces: &[TraceEntry]) {
    let traces_dir = out_dir.join("traces");
    fs::create_dir_all(&traces_dir).expect("create traces dir");
    let path = traces_dir.join("trace_sentinel_018g.csv");
    let file = File::create(path).expect("create trace csv");
    let mut w = BufWriter::with_capacity(1 << 18, file);
    w.write_all(b"scenario_id,tick,eco_id,suspended_load,bed_deposit,dredged_spoil,fund_balance,event_tag\n")
        .expect("trace header");
    for t in traces {
        writeln!(
            w,
            "{},{},{},{},{},{},{},{}",
            t.scenario_id,
            t.tick,
            t.eco_id,
            t.suspended_load,
            t.bed_deposit,
            t.dredged_spoil,
            t.fund_balance,
            t.event_tag
        )
        .expect("trace row");
    }
    w.flush().expect("flush trace");
}
