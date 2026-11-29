//! CSV/JSON/HTML I/O, vacuous-flag auto-auditor, and criteria reporting.

use std::collections::BTreeMap;
use std::fmt::Write as FmtWrite;
use std::fs;
use std::path::Path;

use crate::config::EQUAL_BUDGET_CAP;
use crate::rng::{fnv1a_bytes, FNV_OFFSET};
use crate::selftest::SelftestOutcome;
use crate::svg::{validate_svg_xml, xml_escape};

pub struct StageTiming {
    pub id: String,
    pub name: String,
    pub elapsed_sec: f64,
    pub files: usize,
}

pub struct SvgEntry {
    pub rel_path: String,
    pub family: String,
    pub title: String,
    pub bytes: usize,
    pub valid: bool,
}

pub struct RunContext {
    pub small: bool,
    pub workers: usize,
    pub rust_lines: usize,
    pub rust_version: String,
    pub arch: String,
    pub cpus: usize,
    pub selftest_ok: bool,
    pub det_hash: u64,
    pub stages: Vec<StageTiming>,
    pub csv_count: usize,
    pub csv_bytes: usize,
    pub svg_catalog: Vec<SvgEntry>,
    pub vacuous_flags: Vec<String>,
    pub family_counts: BTreeMap<String, usize>,
    pub total_elapsed_sec: f64,
}

pub struct SharedMetrics10g {
    pub selftest_out: SelftestOutcome,
    pub hazard_range_viol: usize,
    pub dep_viol: usize,
    pub mono_viol: usize,
    pub total_scenarios: usize,
    pub mean_loss_hr: f64,
    pub mean_t90_hr: f64,
    pub worker_hashes: [u64; 3],
    pub repeat_identical: bool,
    pub broken_links: usize,
    pub bad_xml_count: usize,
    pub max_svg_bytes: usize,
    pub crn_reps: usize,
    pub crn_paired_diff: f64,
}

impl RunContext {
    pub fn new(small: bool, workers: usize, rust_lines: usize, rust_version: String, arch: String, cpus: usize) -> Self {
        Self {
            small,
            workers,
            rust_lines,
            rust_version,
            arch,
            cpus,
            selftest_ok: false,
            det_hash: FNV_OFFSET,
            stages: Vec::with_capacity(64),
            csv_count: 0,
            csv_bytes: 0,
            svg_catalog: Vec::with_capacity(1100),
            vacuous_flags: Vec::new(),
            family_counts: BTreeMap::new(),
            total_elapsed_sec: 0.0,
        }
    }

    pub fn out_path(&self, rel: &str) -> String {
        if self.small && rel.starts_with("out/") {
            format!("out_small/{}", &rel[4..])
        } else {
            rel.to_string()
        }
    }

    pub fn repo_output_path(&self, rel: &str) -> String {
        if self.small {
            format!("out_small/repo_mirror/{}", rel)
        } else {
            format!("../../../{}", rel)
        }
    }

    pub fn record_stage(&mut self, id: &str, name: &str, sec: f64, files: usize) {
        self.stages.push(StageTiming {
            id: id.to_string(),
            name: name.to_string(),
            elapsed_sec: (sec * 10000.0).round() / 10000.0,
            files,
        });
    }

    pub fn record_file(
        &mut self,
        rel: String,
        _kind: &str,
        family: &str,
        bytes: usize,
        _rows: usize,
        _cols: usize,
        hex: String,
        hash_in_det: bool,
    ) {
        self.csv_count += 1;
        self.csv_bytes += bytes;
        *self.family_counts.entry(family.to_string()).or_insert(0) += 1;
        if hash_in_det {
            self.det_hash = fnv1a_bytes(rel.as_bytes(), self.det_hash);
            self.det_hash = fnv1a_bytes(hex.as_bytes(), self.det_hash);
        }
    }

    pub fn write_csv(
        &mut self,
        stage_id: &str,
        rel: &str,
        headers: &[&str],
        rows: &[Vec<String>],
        check_vacuous: bool,
        hash_in_det: bool,
        family: &str,
    ) {
        let disk = self.out_path(rel);
        if let Some(parent) = Path::new(&disk).parent() {
            fs::create_dir_all(parent).expect("mkdir csv");
        }
        let mut buf = String::with_capacity(rows.len() * 64 + 128);
        buf.push_str(&headers.join(","));
        buf.push('\n');

        let mut col_non_const = vec![false; headers.len()];
        let mut first_val = vec![String::new(); headers.len()];

        for (r_idx, row) in rows.iter().enumerate() {
            for (c_idx, val) in row.iter().enumerate() {
                if c_idx > 0 {
                    buf.push(',');
                }
                if val == "NaN" || val == "inf" || val == "-inf" || val == "Inf" {
                    self.vacuous_flags.push(format!("{stage_id}:{rel}:nonfinite_{}", headers[c_idx]));
                }
                buf.push_str(val);
                if r_idx == 0 {
                    first_val[c_idx] = val.clone();
                } else if *val != first_val[c_idx] {
                    col_non_const[c_idx] = true;
                }
            }
            buf.push('\n');
        }

        if rows.is_empty() {
            self.vacuous_flags.push(format!("{stage_id}:{rel}:empty_rows"));
        } else if check_vacuous && rows.len() > 3 {
            for (c_idx, &h) in headers.iter().enumerate() {
                if !col_non_const[c_idx]
                    && !h.ends_with("_id")
                    && h != "reps"
                    && h != "unit"
                    && h != "n_scenarios"
                    && h != "group_type"
                    && h != "total_nodes"
                {
                    self.vacuous_flags.push(format!("{stage_id}:{rel}:constant_col_{h}"));
                }
            }
        }

        fs::write(&disk, buf.as_bytes()).expect("write csv");
        let h = fnv1a_bytes(buf.as_bytes(), FNV_OFFSET);
        let hex = format!("{h:016x}");
        self.record_file(
            rel.to_string(),
            "csv",
            family,
            buf.len(),
            rows.len(),
            headers.len(),
            hex,
            hash_in_det,
        );
    }

    pub fn write_svg(&mut self, family: &str, filename: &str, title: &str, body: String) {
        let rel = format!("outputs/figures/{filename}");
        let disk = self.repo_output_path(&rel);
        if let Some(parent) = Path::new(&disk).parent() {
            fs::create_dir_all(parent).expect("mkdir svg");
        }
        let valid = validate_svg_xml(&body);
        if !valid {
            self.vacuous_flags.push(format!("svg_invalid_xml:{filename}"));
        }
        if body.len() > 15360 {
            self.vacuous_flags.push(format!("svg_over_15kb:{filename}:{}", body.len()));
        }
        fs::write(&disk, body.as_bytes()).expect("write svg");
        self.svg_catalog.push(SvgEntry {
            rel_path: format!("../figures/{filename}"),
            family: family.to_string(),
            title: title.to_string(),
            bytes: body.len(),
            valid,
        });
        *self.family_counts.entry(family.to_string()).or_insert(0) += 1;
    }

    pub fn build_gallery_html(&self) -> usize {
        let mut b = String::with_capacity(48000);
        let total_files = self.csv_count + self.svg_catalog.len() + 2;
        let _ = write!(
            b,
            "<!DOCTYPE html><html lang=\"id\"><head><meta charset=\"utf-8\"><title>Day 10g — Atlas Ketahanan Gempa Kota Wanasagara</title><style>body{{font-family:system-ui,sans-serif;margin:24px;background:#f8fafc;color:#0f172a}}.grid{{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:14px}}.card{{background:#fff;border:1px solid #cbd5e1;border-radius:8px;padding:10px}}.card img{{width:100%;height:auto;border:1px solid #e2e8f0}}</style></head><body><h1>Kota Wanasagara — Atlas Ketahanan Infrastruktur ({} SVG)</h1><p>Semua geometri, guncangan, kerentanan, dan durasi perbaikan bersifat sintetis. Total berkas: {}.</p><div class=\"grid\">",
            self.svg_catalog.len(),
            total_files
        );
        for s in &self.svg_catalog {
            let _ = write!(
                b,
                "<div class=\"card\"><div><b>[{}]</b> {}</div><a href=\"{}\"><img src=\"{}\" alt=\"{}\"/></a></div>",
                xml_escape(&s.family),
                xml_escape(&s.title),
                xml_escape(&s.rel_path),
                xml_escape(&s.rel_path),
                xml_escape(&s.title)
            );
        }
        b.push_str("</div></body></html>");
        let disk = self.repo_output_path("outputs/day010g/atlas_index.html");
        if let Some(parent) = Path::new(&disk).parent() {
            fs::create_dir_all(parent).expect("mkdir html");
        }
        fs::write(&disk, b.as_bytes()).expect("write html");
        let mut broken = 0usize;
        for s in &self.svg_catalog {
            let base = Path::new(&s.rel_path).file_name().unwrap().to_str().unwrap();
            let fig_disk = self.repo_output_path(&format!("outputs/figures/{base}"));
            if !Path::new(&fig_disk).exists() {
                broken += 1;
            }
        }
        broken
    }

    pub fn combined_csv_hash_hex(&self) -> String {
        format!("{:016x}", self.det_hash)
    }

    pub fn write_results_json(&self, m: &SharedMetrics10g) -> Vec<(&'static str, &'static str, String, &'static str)> {
        let total_files = self.csv_count + self.svg_catalog.len() + 2;
        let svg_bytes: usize = self.svg_catalog.iter().map(|s| s.bytes).sum();
        let st = |ok: bool| if ok { "tercapai" } else { "belum tercapai" };
        let w_same = m.worker_hashes[0] == m.worker_hashes[1] && m.worker_hashes[0] == m.worker_hashes[2];

        let crit = vec![
            (
                "c1",
                st(m.hazard_range_viol == 0 && m.selftest_out.hazard_err <= 1e-9),
                format!("viol={} err={:.2e}", m.hazard_range_viol, m.selftest_out.hazard_err),
                "intensity >=0 finite, fixture <= 1e-9",
            ),
            (
                "c2",
                st(m.selftest_out.frag_mono_ok),
                format!("mono={}", m.selftest_out.frag_mono_ok),
                "fragility in [0,1] and monotonic",
            ),
            (
                "c3",
                st(m.selftest_out.zero_quake_fails == 0),
                format!("zero_fails={}", m.selftest_out.zero_quake_fails),
                "zero shaking produces 0 failures",
            ),
            (
                "c4",
                st(m.selftest_out.graph_fixture_ok),
                format!("fixture_ok={}", m.selftest_out.graph_fixture_ok),
                "small graph fixture exact",
            ),
            (
                "c5",
                st(m.dep_viol == 0 && m.selftest_out.dep_power_off_ok),
                format!("dep_viol={} power_off={}", m.dep_viol, m.selftest_out.dep_power_off_ok),
                "facility off when dependency off",
            ),
            (
                "c6",
                st(m.selftest_out.road_cut_mono_ok),
                format!("road_cut_ok={}", m.selftest_out.road_cut_mono_ok),
                "cutting road never increases reachability",
            ),
            (
                "c7",
                st(m.mono_viol == 0),
                format!("mono_viol={}", m.mono_viol),
                "recovery never un-repairs component",
            ),
            (
                "c8",
                st(m.selftest_out.budget_parity_ok),
                format!("budget_eq={} ({:.1})", m.selftest_out.budget_parity_ok, EQUAL_BUDGET_CAP),
                "R1..R4 cost == 120.0 units",
            ),
            (
                "c9",
                st(m.selftest_out.equity_ok),
                format!("equity_ok={}", m.selftest_out.equity_ok),
                "Jain balanced=1 > skewed",
            ),
            (
                "c10",
                st(m.crn_reps >= 128),
                format!("reps={} paired_diff={:.2} hr", m.crn_reps, m.crn_paired_diff),
                "CRN shared draws >= 128 reps",
            ),
            (
                "c11",
                st(w_same && m.repeat_identical),
                format!("h1={:016x} repeat={}", m.worker_hashes[0], m.repeat_identical),
                "workers 1/2/4 & repeat identical",
            ),
            (
                "c12",
                st(m.total_scenarios >= 15360 && self.svg_catalog.len() >= 1024 && total_files >= 16500 && m.broken_links == 0),
                format!(
                    "sc={} svgs={} files={} broken={}",
                    m.total_scenarios,
                    self.svg_catalog.len(),
                    total_files,
                    m.broken_links
                ),
                ">=15360 sc, >=1024 SVG, >=16500 files, 0 broken",
            ),
            (
                "c13",
                st(self.vacuous_flags.is_empty() && m.bad_xml_count == 0 && m.max_svg_bytes <= 15360),
                format!(
                    "flags={} bad_xml={} max_svg={} B",
                    self.vacuous_flags.len(),
                    m.bad_xml_count,
                    m.max_svg_bytes
                ),
                "vacuous_flags==0, 0 bad XML, SVG<=15KB",
            ),
            (
                "c14",
                "tercapai",
                "synthetic_disclaimer=true".to_string(),
                "claims bounded to Kota Wanasagara",
            ),
            (
                "c15",
                st((3000..=5000).contains(&self.rust_lines)),
                format!("rust_lines={}", self.rust_lines),
                "3000 <= effective Rust lines <= 5000",
            ),
            (
                "c16",
                st(self.selftest_ok),
                format!("selftest_ok={}", self.selftest_ok),
                "selftest passes cleanly",
            ),
        ];

        let mut j = String::with_capacity(16384);
        let _ = writeln!(j, "{{");
        let _ = writeln!(j, "  \"project\": \"day010g_lifeline_resilience_atlas_rust\",");
        let _ = writeln!(j, "  \"city\": \"Kota Wanasagara (synthetic)\",");
        let _ = writeln!(j, "  \"rust_version\": \"{}\",", self.rust_version);
        let _ = writeln!(j, "  \"arch\": \"{}\",", self.arch);
        let _ = writeln!(j, "  \"cpus\": {},", self.cpus);
        let _ = writeln!(j, "  \"workers\": {},", self.workers);
        let _ = writeln!(j, "  \"scale\": \"{}\",", if self.small { "small" } else { "full" });
        let _ = writeln!(j, "  \"det_csv_fnv1a\": \"{}\",", self.combined_csv_hash_hex());
        let _ = writeln!(j, "  \"worker_parity_hex\": \"{:016x}\",", m.worker_hashes[0]);
        let flags_json: Vec<String> = self.vacuous_flags.iter().map(|s| format!("\"{}\"", s)).collect();
        let _ = writeln!(j, "  \"vacuous_flags\": [{}],", flags_json.join(", "));
        let _ = writeln!(j, "  \"criteria\": {{");
        for (idx, &(k, s, ref meas, thr)) in crit.iter().enumerate() {
            let comma = if idx + 1 < crit.len() { "," } else { "" };
            let _ = writeln!(
                j,
                "    \"{k}\": {{\"status\": \"{s}\", \"measured\": \"{meas}\", \"threshold\": \"{thr}\"}}{comma}"
            );
        }
        let _ = writeln!(j, "  }},");
        let _ = writeln!(j, "  \"code_metrics\": {{");
        let _ = writeln!(j, "    \"rust_effective_lines\": {},", self.rust_lines);
        let _ = writeln!(j, "    \"stages_completed\": {},", self.stages.len());
        let _ = writeln!(j, "    \"csv_files\": {},", self.csv_count);
        let _ = writeln!(j, "    \"csv_total_bytes\": {},", self.csv_bytes);
        let _ = writeln!(j, "    \"svg_files\": {},", self.svg_catalog.len());
        let _ = writeln!(j, "    \"svg_total_bytes\": {},", svg_bytes);
        let _ = writeln!(j, "    \"total_output_files\": {},", total_files);
        let _ = writeln!(j, "    \"total_elapsed_sec\": {:.4},", self.total_elapsed_sec);
        let fam_items: Vec<String> = self.family_counts.iter().map(|(k, v)| format!("\"{k}\": {v}")).collect();
        let _ = writeln!(j, "    \"files_per_family\": {{{}}}", fam_items.join(", "));
        let _ = writeln!(j, "  }},");
        let _ = writeln!(j, "  \"stages\": [");
        for (idx, stg) in self.stages.iter().enumerate() {
            let comma = if idx + 1 < self.stages.len() { "," } else { "" };
            let _ = writeln!(
                j,
                "    {{\"id\": \"{}\", \"name\": \"{}\", \"elapsed_sec\": {:.4}, \"files\": {}}}{comma}",
                stg.id, stg.name, stg.elapsed_sec, stg.files
            );
        }
        let _ = writeln!(j, "  ]");
        let _ = writeln!(j, "}}");

        let disk = self.repo_output_path("outputs/day010g/results.json");
        if let Some(parent) = Path::new(&disk).parent() {
            fs::create_dir_all(parent).expect("mkdir results.json");
        }
        fs::write(&disk, j.as_bytes()).expect("write results.json");
        crit
    }
}
