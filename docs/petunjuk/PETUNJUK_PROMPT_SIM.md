# Petunjuk Penyusunan Prompt Simulasi (`sim`) 200QB

## 1. Tujuan, Cakupan, dan Pemetaan Bahasa ke Tier

Panduan ini dipakai untuk menyusun prompt sesi `sim` baru pada seluruh `7` bahasa standar (`SIM-16`, `SIM-17`, `SLB-01`–`SLB-07`). Sesi `quant` tidak tercakup di sini.

| Bahasa | Tier wajib (`SIM-16`) | Skenario | Target runtime (8 worker) | Perkiraan runtime |
|---|---|---:|---|---|
| `c` | `11e` atau `11e15` | 64.800 / 97.200 | ≤ 15 menit (`11e15`) | 1–4 menit |
| `cpp` | `11e` atau `11e15` | 64.800 / 97.200 | ≤ 15 menit (`11e15`) | 1–4 menit |
| `rust` | `11e` atau `11e15` | 64.800 / 97.200 | ≤ 15 menit (`11e15`) | 1–4 menit |
| `go` | `11e` atau `11e15` | 64.800 / 97.200 | ≤ 15 menit (`11e15`) | 2–6 menit |
| `typescript` | `11e` atau `11e15` | 64.800 / 97.200 | ≤ 15 menit (`11e15`) | 5–15 menit |
| `python` | hanya `11e15r` | 9.720 | ≤ 45 menit (`11e15r`) | 5–25 menit (NumPy) |
| `ruby` | hanya `11e15r` | 9.720 | ≤ 45 menit (`11e15r`) | 15–45 menit (`--yjit`) |

## 2. Bagian TETAP (Jangan Diubah Sembarangan)

- **Angka tiap tier (`SIM-01`, `SIM-02`, `SIM-10`, `SIM-16`):**
  - `11e`: 680 entitas, 220 peran (22×10), 20 ekosistem (34/eko), 64.800 skenario, 461.720 pasangan, 420 langkah, 110 tahap, 15 kriteria, SVG ≥ 4.370 (≤ 15.360 B, ≥ 6 jenis), manifest ≥ 70.313, baris logika ≥ 1.850, maks 10 commit, maks 60 berkas terlacak.
  - `11e15`: 1.020 entitas, 330 peran (22×15), 30 ekosistem (34/eko), 97.200 skenario (10×9×5×4×6×9), 1.039.380 pasangan, 630 langkah, 165 tahap, 15 kriteria, SVG ≥ 6.555 (≤ 15.360 B, ≥ 6 jenis), manifest ≥ 105.470, baris logika ≥ 2.775, teori ≥ 35, maks 15 commit, maks 60 berkas terlacak.
  - `11e15r`: sama dengan `11e15` kecuali **9.720 skenario** (10×6×3×2×3×9) dan **manifest ≥ 19.440**; paritas worker 1/2/4/8 boleh diuji di mode `small`, dua full run wajib identik.
- **Isian KARTU STANDAR tetap:** `jenis: sim`, `jumlah_kriteria: 15`, `maks_berkas_terlacak: 60`, `jumlah_tes: 1`, `maks_commit` (`10` untuk `11e`, `15` untuk `11e15`/`11e15r`).
- **Urutan bagian prompt:** (1) `KARTU STANDAR` → (2) `Langkah 0: Gerbang Praflight` → (3) `Studi kasus` → (4) `Skala` → (5) `Pelajaran audit` → (6) `Pemeriksaan awal & perlindungan repo` → (7) `Registry` → (8) `Interaksi all-pairs` → (9) `Model` → (10) `Implementasi <Bahasa>` → (11) `Tahapan` → (12) `Output ramping` → (13) `results.json + 15 kriteria` → (14) `Verifikasi, dokumentasi, Git` → (15) `Laporan akhir`.
- **Aturan wajib disebut:** `Ikuti standar <versi_standar>` plus seluruh ID `[wajib]` (`UMM-01`–`UMM-12`, `SIM-01`–`SIM-17`, `SLB-01`–`SLB-07`, dan `C`/`CPP`/`RST`/`GO`/`TS`/`PY`/`RB-01`–`07`).
- **Struktur 15 kriteria (`C01`–`C15`):** dimensi → peran → all-pairs bitmap + lubang + sensitivitas → trace referensi → ledger independen → batas finite → fixture hitung tangan → pembeda 30 ekosistem → determinisme 2 full run & workers → volume output → 0 kolom konstan → anti-vacuous → CRN 9 kebijakan + **3 hipotesis tunggal (termasuk ≥ 1 trade-off non-monoton) + plasebo (`SIM-13`)** → arsip & skema + `spec_lock_hash` → cakupan sintetis, portabilitas, baris logika, teori.
- **Perintah Makefile (`SIM-17`, `SIM-15`):** tepat 6 target (`make`, `make selftest`, `make small`, `make run`, `make workers`, `make verify`), `OUT_DIR ?= out`, `RUN_DIR ?= ../../../outputs/<hari>`.
- **Struktur `results.json` (`SIM-06`, `SIM-11`, `SIM-12`, `SIM-17`):** `project_id`, `project_title`, `day`, `session`, `spec_lock_hash`, `synthetic_scope_disclaimer`, `run_completed_without_errors`, `runtime`, `counts` (wajib memuat `logical_lines` dan `total_lines`), `determinism` (`det_csv_fnv1a`, `det_svg_fnv1a`, `worker_parity_fnv1a`, `run1_hash`, `run2_hash`, `small_csv_fnv1a`), `all_pairs_audit` (`self_pairs == 0`), `vacuous_flags`, `schema_audit`, `criteria` (15), `policy_crn_summary` (9).

## 3. Bagian BERUBAH Tiap Sesi (Checklist)

- [ ] `kode_konsep` (`S01`–`S48` yang belum terpakai di `docs/PENGEMBANGAN_200QB.md`).
- [ ] `nama_proyek` (1 kata dari `reference.md` yang belum dipakai).
- [ ] `nomor_hari_sesi` (`dayNNNx`), `tanggal_wita` (`TZ=Asia/Makassar date +%F`), dan nomor sesi `README.md`.
- [ ] `versi_standar` (selalu baca ulang dari baris terakhir `docs/standar/STANDAR.lock`).
- [ ] `4` ekosistem awal terkunci + `26` ekosistem tambahan (total `30`).
- [ ] `9` kebijakan (`POL_0` kontrol + `8` intervensi), `10` gangguan, dan dimensi rezim grid sesuai tier (hasil kali wajib persis `97.200` atau `9.720`).
- [ ] `3` hipotesis tunggal dengan *falsifier* (termasuk ≥ 1 trade-off non-monoton) dan definisi plasebo.
- [ ] Unit akuntansi, persamaan neraca independen, serta mekanisme inti + nama fungsi nyata.
- [ ] Jalur folder proyek, `meta.json`, nama dokumen `docs/project-explanations/dayNNNx_sim_<nama>-<akhiran>.md`.
- [ ] Daftar sesi lama yang tak boleh disentuh, acuan runtime, `3` sim terbaru sebagai pembanding `compare_sim_code.py`, dan daftar berkas kotor pengguna saat ini.

## 4. Aturan Keunikan Kasus (`SIM-14`)

- Mekanisme inti domain baru ditulis di `SPEC.md` dengan nama fungsi nyata di kode sumber (bukan kerangka generik).
- Bentuk distribusi dan dinamika berbeda dari `3` sim terakhir (misalnya Zipf, Poisson-compound, antrean kapasitas, difusi graf, lelang).
- Minimal `1` kebijakan menghasilkan trade-off non-monoton (satu metrik membaik, metrik lain memburuk); `POL_8` tidak otomatis terbaik di semua metrik.
- Satuan metrik beragam (rasio, waktu tunggu, biaya, kedalaman antrean), tidak semua seragam `[0, 1]`.
- Uji `8/8` tuas kebijakan hidup pada `make small` sebelum mengunci `SPEC.md`; perbaiki model bila ada intervensi berefek nol.
- Baris logika domain-spesifik `>= 70%` terhadap `3` sim terbaru (apa pun bahasanya, `SLB-07`).

## 5. Tabel Perbedaan Per Bahasa

| Aspek | `c` | `cpp` | `rust` | `go` | `typescript` | `python` | `ruby` |
|---|---|---|---|---|---|---|---|
| Folder & akhiran | `c/dayNNNx_<n>_c` | `cpp/dayNNNx_<n>_cpp` | `rust/dayNNNx_<n>_rs` | `go/dayNNNx_<n>_go` | `typescript/dayNNNx_<n>_ts` | `python/dayNNNx_<n>_py` | `ruby/dayNNNx_<n>_rb` |
| Berkas tes & perintah | `tests/selftest.c` (`./build/selftest`) | `tests/selftest.cpp` (`./build/selftest`) | `tests/selftest.rs` (`cargo test --release`) | `selftest_test.go` (`go test ./...`) | `tests/selftest.test.ts` (`npm test`) | `tests/test_selftest.py` (`.venv/bin/pytest -q tests/test_selftest.py`) | `test/test_selftest.rb` (`ruby -Ilib:test test/test_selftest.rb`) |
| Perintah `make` | `cc -std=c11 -O2 ...` | `c++ -std=c++20 -O2 ...` | `cargo build --release` | `go build -o build/<bin> ./cmd/...` | `npm run build` (`tsc`) | `.venv/bin/python -m py_compile ...` | `ruby -c lib/**/*.rb bin/*` |
| Paralelisme | `pthread` | `std::thread` | `std::thread::scope` | goroutine + channel/WaitGroup | `node:worker_threads` | `multiprocessing` (`spawn`) | `Process.fork` + pipa |
| PRNG | SplitMix64 → xoshiro256++ | SplitMix64 → xoshiro256++ (tanpa `<random>` dist) | SplitMix64 → Xoshiro256Pp | SplitMix64 → xoshiro256++ | SplitMix64 → xoshiro256++ (pasangan `Uint32`) | `Generator(PCG64)` + hash `uint64` vektor | SplitMix64 → xoshiro256++ (mask 64-bit) |
| Jebakan khusus | FMA, heap hot-loop | FMA, `unordered_*`, `<random>` | `.mul_add(`, `unsafe`, crate | FMA `arm64` (`//go:noinline`), race | `BigInt` di hot-loop, `dist/` terlacak | BLAS threads, loop Python, `np.random.seed` | GVL (`Thread`), `Ractor`, overflow bit |
| Uji portabilitas | `-O0` vs `-O2` (small) | `-O0` vs `-O2` (small) | `release` vs `dev` (small) | `-gcflags=all=-N -l` vs default | versi Node + `npm ci` + `/tmp` | `OMP/OPENBLAS=1` + `/tmp` | `--yjit` vs tanpa YJIT + `/tmp` |
| ID aturan bahasa | `C-01`–`C-07` | `CPP-01`–`CPP-07` | `RST-01`–`RST-07`, `SLB-01` | `GO-01`–`GO-07`, `SLB-02` | `TS-01`–`TS-07`, `SLB-03` | `PY-01`–`PY-07`, `SLB-04`, `SLB-06` | `RB-01`–`RB-07`, `SLB-05` |
| Nama dokumen | `dayNNNx_sim_<n>-c.md` | `dayNNNx_sim_<n>-cpp.md` | `dayNNNx_sim_<n>-rs.md` | `dayNNNx_sim_<n>-go.md` | `dayNNNx_sim_<n>-ts.md` | `dayNNNx_sim_<n>-py.md` | `dayNNNx_sim_<n>-rb.md` |

## 6. Jebakan Konsistensi

- Hitung ulang seluruh angka turunan grid (`10×9×5×4×6×9 = 97.200` untuk `11e15`, `10×6×3×2×3×9 = 9.720` untuk `11e15r`); prompt `11e15r` yang masih menyebut `97.200` otomatis ditolak `preflight.py`.
- Daftarkan sesi di `scripts/merge_scenarios.py` (`SESSIONS`, `expected_rows` = `97200` atau `9720`) dan `scripts/bundle_svgs.py` (`SETS`).
- Jangan menambahkan sesi baru ke `LEGACY_SIM_PROJECTS` atau `PRE_SIM17_PROJECTS`.
- Jalankan `grep` untuk sisa nama/kode sesi lama sebelum mengirim prompt.
- Pastikan `nomor_hari_sesi` mengikuti `_expected_day_session` (`meta.json` terbaru + tanggal WITA) dan `versi_standar` dibaca ulang tiap kali berkas di `docs/standar/` berubah.

## 7. Urutan Kerja Penyusun Prompt

1. Baca `docs/standar/STANDAR.lock` dan `git log --oneline -5` serta `git status --short`.
2. Cek `kode_konsep` bebas di `docs/PENGEMBANGAN_200QB.md` dan `nama_proyek` bebas di `reference.md`.
3. Salin templat bahasa yang sesuai (`docs/petunjuk/TEMPLAT_SIM_<BAHASA>.md`) ke `/tmp/prompt_<dayNNNx>.md`.
4. Isi seluruh bagian BERUBAH (Checklist Bagian 3) dan verifikasi hasil kali grid.
5. Jalankan `grep` untuk sisa placeholder `<...>` atau nama sesi lama.
6. Validasi dengan `.venv/bin/python scripts/preflight.py --prompt /tmp/prompt_<dayNNNx>.md` (atau `preflight.validate_prompt`).
7. Kirim prompt ke agen eksekutor setelah validasi bersih.
