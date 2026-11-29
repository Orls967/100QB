use std::collections::{BTreeMap, HashSet};
use std::fs;
use std::path::{Path, PathBuf};

use crate::stats;

#[derive(Clone, Debug)]
pub enum Cell {
    Str(String),
    Int(i64),
    Float(f64),
}

impl Cell {
    pub fn fmt(&self) -> String {
        match self {
            Cell::Str(s) => s.clone(),
            Cell::Int(i) => i.to_string(),
            Cell::Float(v) => {
                if !v.is_finite() {
                    v.to_string()
                } else if *v != 0.0 && (v.abs() < 1e-4 || v.abs() >= 1e7) {
                    format!("{:.6e}", v)
                } else {
                    format!("{:.6}", v)
                }
            }
        }
    }
}

#[allow(dead_code)]
#[derive(Clone, Debug)]
pub struct FileEntry {
    pub path: String,
    pub kind: String,
    pub family: String,
    pub bytes: usize,
    pub rows: usize,
    pub cols: usize,
    pub fnv1a: String,
}

#[derive(Clone, Debug)]
pub struct SvgCatalogEntry {
    pub filename: String,
    pub family: String,
    pub title: String,
    pub subtitle: String,
    pub bytes: usize,
}

#[derive(Clone, Debug)]
pub struct StageRecord {
    pub id: String,
    pub name: String,
    pub elapsed_sec: f64,
    pub files: usize,
}

#[derive(Clone, Debug)]
pub struct CriterionRecord {
    pub status: String,
    pub measured: String,
    pub threshold: String,
}

#[derive(Clone, Debug)]
pub struct VacuousFlag {
    pub stage: String,
    pub file: String,
    pub reason: String,
}

pub struct RunContext {
    pub small: bool,
    pub workers: usize,
    pub rust_lines: usize,
    pub rust_ver: String,
    pub arch: String,
    pub cores: usize,
    pub stages: Vec<StageRecord>,
    pub files: Vec<FileEntry>,
    pub criteria: BTreeMap<String, CriterionRecord>,
    pub vacuous_flags: Vec<VacuousFlag>,
    pub svg_catalog: Vec<SvgCatalogEntry>,
    pub made_dirs: HashSet<PathBuf>,
    pub det_hash: u64,
    pub selftest_ok: bool,
    pub total_elapsed_sec: f64,
    pub exempt_cols: HashSet<&'static str>,
}

impl RunContext {
    pub fn new(small: bool, workers: usize, rust_lines: usize, rust_ver: String, arch: String, cores: usize) -> Self {
        let exempt_cols: HashSet<&'static str> = [
            "stage", "step", "steps", "day", "days", "scenario_id", "sentinel_id", "rep", "reps",
            "workers", "weather_id", "building_id", "retrofit_id", "hvac_id", "occ_id", "power_id",
            "zone_id", "building", "zone", "id", "name", "label", "family", "status", "reason",
            "file", "path", "kind", "bytes", "rows", "cols", "fnv1a", "pass", "violations",
            "mismatches", "raw_bytes", "comp_bytes", "exact_roundtrip", "synthetic_cost",
            "c_kj_k", "ua_w_k", "a_sol_m2", "occ_peak", "hvac_max_w", "cop", "is_shelter",
            "n_zones", "n_buildings", "n_steps", "n_scenarios", "scenario_count", "wave_days",
            "night_hot", "dt_sec", "t_thresh_c", "c_mult", "sol_mult", "occ_mult",
            "hvac_cap_mult", "power_cap_mult", "ua_mult", "mass_mult", "cost",
            "gallery_links", "broken_links", "invalid_svgs", "total_svgs", "match_1p",
        ]
        .into_iter()
        .collect();

        Self {
            small,
            workers,
            rust_lines,
            rust_ver,
            arch,
            cores,
            stages: Vec::new(),
            files: Vec::new(),
            criteria: BTreeMap::new(),
            vacuous_flags: Vec::new(),
            svg_catalog: Vec::new(),
            made_dirs: HashSet::new(),
            det_hash: stats::FNV_OFFSET,
            selftest_ok: false,
            total_elapsed_sec: 0.0,
            exempt_cols,
        }
    }

    pub fn out_path(&self, rel: &str) -> PathBuf {
        if self.small {
            let trimmed = rel.strip_prefix("out/").unwrap_or(rel);
            Path::new("out_small").join(trimmed)
        } else {
            PathBuf::from(rel)
        }
    }

    pub fn fig_path(&self, filename: &str) -> PathBuf {
        if self.small {
            Path::new("tmp").join("small_figures").join(filename)
        } else {
            Path::new("..").join("..").join("..").join("outputs").join("figures").join(filename)
        }
    }

    pub fn day_output_path(&self, filename: &str) -> PathBuf {
        if self.small {
            Path::new("tmp").join("small_day010d").join(filename)
        } else {
            Path::new("..").join("..").join("..").join("outputs").join("day010d").join(filename)
        }
    }

    pub fn ensure_dir(&mut self, p: &Path) {
        if let Some(parent) = p.parent() {
            if !parent.as_os_str().is_empty() && !self.made_dirs.contains(parent) {
                fs::create_dir_all(parent).expect("create_dir_all failed");
                self.made_dirs.insert(parent.to_path_buf());
            }
        }
    }

    pub fn combined_csv_hash_hex(&self) -> String {
        format!("{:016x}", self.det_hash)
    }

    pub fn record_stage(&mut self, id: &str, name: &str, elapsed_sec: f64, files: usize) {
        self.stages.push(StageRecord {
            id: id.to_string(),
            name: name.to_string(),
            elapsed_sec: (elapsed_sec * 10_000.0).round() / 10_000.0,
            files,
        });
    }

    pub fn add_criterion(&mut self, id: &str, status: &str, measured: String, threshold: &str) {
        self.criteria.insert(
            id.to_string(),
            CriterionRecord {
                status: status.to_string(),
                measured,
                threshold: threshold.to_string(),
            },
        );
    }

    pub fn add_flag(&mut self, stage: &str, file: &str, reason: &str) {
        self.vacuous_flags.push(VacuousFlag {
            stage: stage.to_string(),
            file: file.to_string(),
            reason: reason.to_string(),
        });
    }

    pub fn write_csv(
        &mut self,
        stage_id: &str,
        rel_path: &str,
        headers: &[&str],
        rows: &[Vec<Cell>],
        deterministic: bool,
        skip_vacuous: bool,
        family: &str,
    ) {
        let disk_path = self.out_path(rel_path);
        self.ensure_dir(&disk_path);

        let mut content = String::with_capacity(rows.len() * headers.len() * 12 + 128);
        content.push_str(&headers.join(","));
        content.push('\n');
        for r in rows {
            for (ci, c) in r.iter().enumerate() {
                if ci > 0 {
                    content.push(',');
                }
                let s = c.fmt();
                if s.contains(',') || s.contains('"') || s.contains('\n') {
                    content.push('"');
                    content.push_str(&s.replace('"', "\"\""));
                    content.push('"');
                } else {
                    content.push_str(&s);
                }
            }
            content.push('\n');
        }

        fs::write(&disk_path, content.as_bytes()).expect("write_csv failed");
        let h = stats::fnv1a_bytes(content.as_bytes(), stats::FNV_OFFSET);
        let hex = format!("{:016x}", h);

        if !skip_vacuous {
            self.audit_csv(stage_id, rel_path, headers, rows);
        }

        self.files.push(FileEntry {
            path: rel_path.to_string(),
            kind: "csv".to_string(),
            family: family.to_string(),
            bytes: content.len(),
            rows: rows.len(),
            cols: headers.len(),
            fnv1a: hex.clone(),
        });

        if deterministic {
            self.det_hash = stats::fnv1a_bytes(rel_path.as_bytes(), self.det_hash);
            self.det_hash = stats::fnv1a_bytes(hex.as_bytes(), self.det_hash);
        }
    }

    pub fn audit_csv(&mut self, stage_id: &str, path: &str, headers: &[&str], rows: &[Vec<Cell>]) {
        if rows.is_empty() {
            self.add_flag(stage_id, path, "zero_data_rows");
            return;
        }
        for (ci, &col) in headers.iter().enumerate() {
            let mut vals: Vec<f64> = Vec::new();
            let mut nonfinite = false;
            for r in rows {
                match &r[ci] {
                    Cell::Int(v) => vals.push(*v as f64),
                    Cell::Float(v) => {
                        if !v.is_finite() {
                            nonfinite = true;
                        } else {
                            vals.push(*v);
                        }
                    }
                    Cell::Str(_) => {}
                }
            }
            if nonfinite {
                self.add_flag(stage_id, path, &format!("nonfinite_in_{}", col));
            }
            if rows.len() >= 3 && !self.exempt_cols.contains(col) && vals.len() == rows.len() {
                let first = vals[0];
                if vals.iter().all(|&v| (v - first).abs() <= 1e-12) {
                    self.add_flag(stage_id, path, &format!("constant_measured_col_{}={}", col, first));
                }
            }
        }
    }

    pub fn register_svg(&mut self, stage_id: &str, filename: &str, family: &str, title: &str, subtitle: &str, content: &str) {
        let disk_path = self.fig_path(filename);
        self.ensure_dir(&disk_path);
        fs::write(&disk_path, content.as_bytes()).expect("write svg failed");
        let bytes = content.len();
        if bytes > 30_720 {
            self.add_flag(stage_id, filename, &format!("svg_oversize_{}", bytes));
        }
        let h = stats::fnv1a_bytes(content.as_bytes(), stats::FNV_OFFSET);
        let rel = if self.small {
            disk_path.to_string_lossy().to_string()
        } else {
            format!("outputs/figures/{}", filename)
        };
        self.files.push(FileEntry {
            path: rel,
            kind: "svg".to_string(),
            family: family.to_string(),
            bytes,
            rows: 0,
            cols: 0,
            fnv1a: format!("{:016x}", h),
        });
        self.svg_catalog.push(SvgCatalogEntry {
            filename: filename.to_string(),
            family: family.to_string(),
            title: title.to_string(),
            subtitle: subtitle.to_string(),
            bytes,
        });
    }

    pub fn write_gallery_html(&mut self) -> (usize, usize) {
        let path = self.day_output_path("atlas_index.html");
        self.ensure_dir(&path);

        let mut cards = String::with_capacity(self.svg_catalog.len() * 180);
        for item in &self.svg_catalog {
            let rel = if self.small {
                format!("../small_figures/{}", item.filename)
            } else {
                format!("../figures/{}", item.filename)
            };
            let title_esc = stats::escape_xml(&item.title);
            let sub_esc = stats::escape_xml(&item.subtitle);
            cards.push_str(&format!(
                "<div class=\"card\" data-fam=\"{fam}\"><a href=\"{rel}\"><img src=\"{rel}\" alt=\"{title}\" loading=\"lazy\"/></a><div class=\"meta\"><span class=\"badge\">{fam}</span><strong>{title}</strong><div class=\"sub\">{sub} ({b} B)</div></div></div>\n",
                fam = stats::escape_xml(&item.family),
                rel = rel,
                title = title_esc,
                sub = sub_esc,
                b = item.bytes
            ));
        }

        let html = format!(
            "<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\"/><title>Kampus Arunika — SchoolHeatAtlas Gallery (day010d)</title><style>body{{font-family:system-ui,-apple-system,sans-serif;margin:20px;background:#f8fafc;color:#0f172a}}header{{margin-bottom:18px;border-bottom:2px solid #cbd5e1;padding-bottom:10px}}.grid{{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:14px}}.card{{background:#fff;border:1px solid #cbd5e1;border-radius:8px;padding:10px}}.card img{{width:100%;height:auto;border-radius:4px;background:#fff}}.meta{{margin-top:6px;font-size:12px}}.badge{{display:inline-block;background:#e2e8f0;color:#1e293b;padding:1px 6px;border-radius:4px;margin-right:6px;font-weight:600}}.sub{{color:#475569;margin-top:2px}}</style></head><body><header><h1>SchoolHeatAtlas — Kampus Arunika (day010d)</h1><p>Synthetic thermal resilience atlas: 12 zones, 3 buildings, 10,240 factorial scenarios, {n_svg} SVGs (no external JS). Synthetic model parameters only.</p></header><div class=\"grid\">\n{cards}</div></body></html>\n",
            n_svg = self.svg_catalog.len(),
            cards = cards
        );

        fs::write(&path, html.as_bytes()).expect("write atlas_index.html failed");
        let base_dir = path.parent().unwrap_or_else(|| Path::new("."));
        let mut broken = 0usize;
        let links = self.svg_catalog.len() * 2;
        for item in &self.svg_catalog {
            let rel = if self.small {
                format!("../small_figures/{}", item.filename)
            } else {
                format!("../figures/{}", item.filename)
            };
            if !base_dir.join(&rel).exists() {
                broken += 1;
            }
        }
        (links, broken)
    }

    pub fn write_results_json(
        &mut self,
        worker_hashes: &[u64; 3],
        repeat_identical: bool,
    ) {
        let path = self.day_output_path("results.json");
        self.ensure_dir(&path);

        let csv_files: usize = self.files.iter().filter(|f| f.kind == "csv").count();
        let svg_files: usize = self.files.iter().filter(|f| f.kind == "svg").count();
        let csv_bytes: usize = self.files.iter().filter(|f| f.kind == "csv").map(|f| f.bytes).sum();
        let svg_bytes: usize = self.files.iter().filter(|f| f.kind == "svg").map(|f| f.bytes).sum();

        let mut fam_counts: BTreeMap<String, usize> = BTreeMap::new();
        for f in &self.files {
            *fam_counts.entry(f.family.clone()).or_insert(0) += 1;
        }

        let tercapai = self.criteria.values().filter(|c| c.status == "tercapai").count();
        let sebagian = self.criteria.values().filter(|c| c.status == "sebagian").count();
        let lainnya = self.criteria.len() - tercapai - sebagian;

        let mut out = String::with_capacity(16_384);
        out.push_str("{\n");
        out.push_str("  \"session\": \"day010d\",\n");
        out.push_str("  \"project_path\": \"projects/rust/day010d_school_heat_atlas_rust\",\n");
        out.push_str("  \"scientific_scope\": \"synthetic_campus_kampus_arunika_no_health_or_code_claim\",\n");
        out.push_str(&format!("  \"scale\": \"{}\",\n", if self.small { "small" } else { "full" }));
        out.push_str(&format!("  \"master_seed\": {},\n", crate::rng::MASTER_SEED));
        out.push_str(&format!("  \"workers\": {},\n", self.workers));
        out.push_str("  \"run_completed_without_errors\": true,\n");
        out.push_str("  \"machine\": {\n");
        out.push_str(&format!("    \"arch\": \"{}\",\n", stats::escape_json(&self.arch)));
        out.push_str(&format!("    \"cores\": {},\n", self.cores));
        out.push_str(&format!("    \"rust_version\": \"{}\"\n", stats::escape_json(&self.rust_ver)));
        out.push_str("  },\n");
        out.push_str("  \"code_metrics\": {\n");
        out.push_str(&format!("    \"rust_effective_lines\": {},\n", self.rust_lines));
        out.push_str(&format!("    \"stages_completed\": {},\n", self.stages.len()));
        out.push_str(&format!("    \"total_output_files\": {},\n", self.files.len() + 2));
        out.push_str(&format!("    \"csv_files\": {},\n", csv_files));
        out.push_str(&format!("    \"svg_files\": {},\n", svg_files));
        out.push_str(&format!("    \"csv_total_bytes\": {},\n", csv_bytes));
        out.push_str(&format!("    \"svg_total_bytes\": {},\n", svg_bytes));
        out.push_str("    \"files_per_family\": {\n");
        for (idx, (k, v)) in fam_counts.iter().enumerate() {
            let comma = if idx + 1 < fam_counts.len() { "," } else { "" };
            out.push_str(&format!("      \"{}\": {}{}\n", stats::escape_json(k), v, comma));
        }
        out.push_str("    },\n");
        out.push_str(&format!("    \"total_elapsed_sec\": {:.4}\n", self.total_elapsed_sec));
        out.push_str("  },\n");
        out.push_str("  \"determinism\": {\n");
        out.push_str(&format!("    \"combined_deterministic_csv_fnv1a\": \"{}\",\n", self.combined_csv_hash_hex()));
        out.push_str(&format!(
            "    \"workers_1_2_4_identical\": {},\n",
            worker_hashes[0] == worker_hashes[1] && worker_hashes[1] == worker_hashes[2]
        ));
        out.push_str(&format!("    \"two_runs_identical\": {},\n", repeat_identical));
        out.push_str(&format!("    \"worker_hash_1p\": \"{:016x}\",\n", worker_hashes[0]));
        out.push_str(&format!("    \"worker_hash_2p\": \"{:016x}\",\n", worker_hashes[1]));
        out.push_str(&format!("    \"worker_hash_4p\": \"{:016x}\"\n", worker_hashes[2]));
        out.push_str("  },\n");
        out.push_str("  \"criteria_summary\": {\n");
        out.push_str(&format!("    \"total\": {},\n", self.criteria.len()));
        out.push_str(&format!("    \"tercapai\": {},\n", tercapai));
        out.push_str(&format!("    \"sebagian\": {},\n", sebagian));
        out.push_str(&format!("    \"lainnya\": {}\n", lainnya));
        out.push_str("  },\n");
        out.push_str("  \"criteria\": {\n");
        let mut crit_keys: Vec<&String> = self.criteria.keys().collect();
        crit_keys.sort_by_key(|k| k.trim_start_matches('c').parse::<usize>().unwrap_or(999));
        for (idx, k) in crit_keys.iter().enumerate() {
            let c = &self.criteria[*k];
            let comma = if idx + 1 < crit_keys.len() { "," } else { "" };
            out.push_str(&format!(
                "    \"{}\": {{\"status\": \"{}\", \"measured\": \"{}\", \"threshold\": \"{}\"}}{}\n",
                stats::escape_json(k),
                stats::escape_json(&c.status),
                stats::escape_json(&c.measured),
                stats::escape_json(&c.threshold),
                comma
            ));
        }
        out.push_str("  },\n");
        out.push_str("  \"vacuous_flags\": [\n");
        for (idx, vf) in self.vacuous_flags.iter().enumerate() {
            let comma = if idx + 1 < self.vacuous_flags.len() { "," } else { "" };
            out.push_str(&format!(
                "    {{\"stage\": \"{}\", \"file\": \"{}\", \"reason\": \"{}\"}}{}\n",
                stats::escape_json(&vf.stage),
                stats::escape_json(&vf.file),
                stats::escape_json(&vf.reason),
                comma
            ));
        }
        out.push_str("  ],\n");
        out.push_str("  \"stages\": [\n");
        for (idx, st) in self.stages.iter().enumerate() {
            let comma = if idx + 1 < self.stages.len() { "," } else { "" };
            out.push_str(&format!(
                "    {{\"id\": \"{}\", \"name\": \"{}\", \"elapsed_sec\": {:.4}, \"files\": {}}}{}\n",
                stats::escape_json(&st.id),
                stats::escape_json(&st.name),
                st.elapsed_sec,
                st.files,
                comma
            ));
        }
        out.push_str("  ]\n}\n");
        fs::write(&path, out.as_bytes()).expect("write results.json failed");
    }
}
