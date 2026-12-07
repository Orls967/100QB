//! 165 tahapan wajib `S001`–`S165` dalam 8 kelompok A–H untuk Kairos (S33).

use std::fs::{self, File};
use std::io::Write;
use std::path::Path;

pub const STAGE_COUNT: usize = 165;

pub fn kairos_stage_group(idx_1based: usize) -> (char, &'static str) {
    match idx_1based {
        1..=20 => ('A', "Fondasi dan Registry S33"),
        21..=45 => ('B', "Proses Triase, Dispatch, dan Serah Terima IGD"),
        46..=75 => ('C', "30 Ekosistem Layanan Gawat Darurat"),
        76..=95 => ('D', "Audit All-Pairs 1.039.380"),
        96..=115 => ('E', "Grid 97.200 Skenario dan 9 Kebijakan"),
        116..=135 => ('F', "CRN, Hipotesis, Trade-off, dan Plasebo"),
        136..=150 => ('G', "Visualisasi 6.600 SVG dan Audit Bitmap"),
        _ => ('H', "Benchmark, Integritas Arsip, dan Laporan"),
    }
}

pub fn write_stages(out_dir: &Path, run_hash: &str) -> std::io::Result<usize> {
    let sdir = out_dir.join("stages");
    fs::create_dir_all(&sdir)?;
    for idx in 1..=STAGE_COUNT {
        let (grp, desc) = kairos_stage_group(idx);
        let mut f = File::create(sdir.join(format!("S{idx:03}.txt")))?;
        writeln!(f, "stage=S{idx:03}\ngroup={grp}\ndesc={desc}\nref_hash={run_hash}")?;
    }
    Ok(STAGE_COUNT)
}
