## KARTU STANDAR

jenis: sim
bahasa: python
kode_konsep: <KODE_KONSEP>
nama_proyek: <NAMA_PROYEK>
skala: 11e15r
jumlah_kriteria: 15
maks_commit: 15
maks_berkas_terlacak: 60
jumlah_tes: 1
versi_standar: <versi_standar>
tanggal_wita: <TANGGAL_WITA>
nomor_hari_sesi: <NOMOR_HARI_SESI>

<!-- petunjuk:
- kode_konsep: S01..S48 yang belum terpakai di docs/PENGEMBANGAN_200QB.md.
- nama_proyek: tepat 1 kata dari reference.md yang belum pernah dipakai.
- versi_standar: salin hash gabungan terbaru dari baris terakhir docs/standar/STANDAR.lock.
- tanggal_wita: hasil `TZ=Asia/Makassar date +%F`.
- nomor_hari_sesi: ikuti aturan _expected_day_session (mis. day017a).
-->

# TUGAS UTAMA: Kerjakan Hari <HARI_ANGKA> sesi <HURUF_SESI>: simulasi federasi sintetis skala 11e15r, bahasa Python 3.11+ + NumPy, konsep <KODE_KONSEP>

Ikuti standar `<versi_standar>` (`docs/standar/UMUM.md` UMM-01, UMM-02, UMM-03, UMM-04, UMM-05, UMM-06, UMM-07, UMM-08, UMM-09, UMM-10, UMM-11, UMM-12; `docs/standar/SIM.md` SIM-01, SIM-02, SIM-03, SIM-04, SIM-05, SIM-06, SIM-07, SIM-08, SIM-09, SIM-10, SIM-11, SIM-12, SIM-13, SIM-14, SIM-15, SIM-16, SIM-17; `docs/standar/SIM_BAHASA.md` SLB-01, SLB-02, SLB-03, SLB-04, SLB-05, SLB-06, SLB-07; dan `docs/standar/BAHASA_PYTHON.md` PY-01, PY-02, PY-03, PY-04, PY-05, PY-06, PY-07). Setiap angka, flag, nama berkas, dan perintah di bawah sudah diselaraskan dengan standar itu; bila ada pertentangan, **standar yang menang** dan pertentangannya dicatat di Deviasi.

Kerjakan sepenuhnya sendiri, tanpa bertanya, tanpa batas waktu (santai). Bila ada yang ambigu, ambil pembacaan paling masuk akal, catat di bagian Deviasi dokumen, lanjut.

## Langkah 0: Gerbang Praflight (WAJIB, sebelum perubahan apa pun)

1. Simpan teks prompt ini **persis apa adanya** (dari baris `## KARTU STANDAR` sampai akhir) ke `/tmp/prompt_<NOMOR_HARI_SESI>.md` (di luar repo; jangan di-commit).
2. Jalankan dari root repo: `.venv/bin/python scripts/preflight.py --prompt /tmp/prompt_<NOMOR_HARI_SESI>.md`
3. Bila keluar dengan kode selain `0` atau mencetak `GAGAL PRAFLIGHT`: **berhenti seketika**, pastikan `scripts/rollback.py` sudah mengembalikan repo ke baseline (`git status --short` sama dengan sebelum mencoba), lalu laporkan daftar pelanggaran dan jangan melanjutkan tugas apa pun. Jangan memperbaiki prompt, standar, `reference.md`, atau skrip agar gerbang lulus.
4. Bila lulus, lanjut. Baseline tercatat di `.git/qb_baseline.json`; biarkan sampai sesi selesai.

## Studi kasus (SUDAH DITENTUKAN, konsep <KODE_KONSEP>: jangan diganti)

<!-- petunjuk: isi domain terkunci dari baris <KODE_KONSEP> di docs/PENGEMBANGAN_200QB.md, pembeda terhadap 3 sim terbaru, unit akuntansi, persamaan neraca independen, mekanisme inti + nama fungsi nyata, 4+26 ekosistem, 9 kebijakan (termasuk trade-off non-monoton), dan 10 gangguan. -->

**<JUDUL_STUDI_KASUS>, sintetis.** Nama proyek **<NAMA_PROYEK>** (dari `reference.md`; berkas lokal ter-gitignore, JANGAN di-commit). Domain terkunci (SIM-07): **<DOMAIN_TERKUNCI>**.

Pembeda dari proyek lain (tulis di dokumen): bandingkan secara spesifik terhadap tiga sim terbaru (`<PEMBANDING_SIM_1>`, `<PEMBANDING_SIM_2>`, `<PEMBANDING_SIM_3>`). Fokus <NAMA_PROYEK>: **<FOKUS_DOMAIN_UNIK>**.

Unit akuntansi: **"<UNIT_AKUNTANSI>"** (sintetis). Neraca teraudit: `<PERSAMAAN_NERACA_INDEPENDEN>`, tiap komponen dihitung independen (bukan sisa `total − lainnya`).

**Mekanisme inti (SIM-14, wajib ditulis di SPEC dengan nama fungsi Python 3.11+ + NumPy nyata):** (1) `<MEKANISME_INTI_1>`; (2) `<MEKANISME_INTI_2>`; (3) `<MEKANISME_INTI_3>`. Bentuk distribusi dan dinamika (`<BENTUK_DISTRIBUSI>`) harus berbeda dari tiga sim terakhir.

**30 ekosistem (tepat, 34 entitas masing-masing).** Empat awal terkunci: <EKOSISTEM_1_4>. Dua puluh enam lainnya: <EKOSISTEM_5_30>. Tiap ekosistem punya aturan operasi/kapasitas, dinamika, bentuk distribusi permintaan (tidak semua sama), dan benchmark sendiri.

**9 kebijakan (SIM-03; semuanya harus hidup, pelajaran 13):** `POL_0` kontrol; `POL_1` <KEBIJAKAN_1>; `POL_2` <KEBIJAKAN_2>; `POL_3` <KEBIJAKAN_3>; `POL_4` <KEBIJAKAN_4>; `POL_5` <KEBIJAKAN_5>; `POL_6` <KEBIJAKAN_6>; `POL_7` <KEBIJAKAN_7>; `POL_8` paket seimbang. **Wajib ada trade-off non-monoton (SIM-14):** `<KEBIJAKAN_TRADEOFF>` memperbaiki `<METRIK_MEMBAIK>` tetapi memperburuk `<METRIK_MEMBURUK>`; `POL_8` tidak boleh otomatis terbaik di semua metrik. **10 profil gangguan:** <SEPULUH_GANGGUAN>. **6 <REZIM_1>, 3 <REZIM_2>, 2 level <KAPASITAS>, 3 <ATURAN>** didefinisikan di SPEC sebelum implementasi.

Semua entitas, parameter, benchmark, dan hasil sintetis; **bukan data atau nasihat dunia nyata**; jangan menyebut institusi, produk, atau wilayah sungguhan. Peran (22 keluarga × 15) disusun agen untuk domain ini dengan jobdesk unik.

## Skala 11e15r (terkunci oleh SIM-16)

Angka SVG, manifest, baris logika, dan butir teori adalah **batas bawah** (boleh lebih besar); entitas, peran, ekosistem, skenario, pasangan, langkah, dan tahap harus tepat.

| Besaran | Nilai wajib |
|---|---|
| Entitas | **1.020** (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | **330** (22 keluarga × 15 peran) |
| Ekosistem | **30** (34 entitas per ekosistem) |
| Skenario | **9.720** |
| Pasangan berarah per skenario | **1.039.380** (`1020 × 1019`) |
| Langkah waktu | **630** |
| Tahap | **165** (`S001`–`S165`) |
| Kriteria a priori | **15** |
| SVG | **≥ 6.555**, tiap berkas ≤ 15.360 byte |
| Entri manifest logis | **≥ 19.440** |
| Baris **logika** Python 3.11+ + NumPy (`run.py`, `<NAMA_PROYEK_LOWER>/*.py`, `tests/test_selftest.py`; tanpa baris kosong, komentar, tabel bangkitan, kode mati) | **≥ 2.775** (total dilaporkan terpisah di `counts.total_lines`) |
| Butir teori di dokumen | **≥ 35** |
| Commit | **≤ 15** |
| Berkas terlacak di folder proyek | **≤ 60** |

Grid faktorial wajib: **10 gangguan × 6 <REZIM_1> × 3 <REZIM_2> × 2 <KAPASITAS> × 3 <ATURAN> × 9 kebijakan = 9.720 skenario**. Acuan runtime sesi sebelumnya: `<ACUAN_RUNTIME_SESI>`. Target runtime: **≤ 45 menit** untuk satu full run dengan 8 worker (`SIM-16`); bila lebih lama, optimalkan implementasi (bukan kurangi skala) dan catat di Deviasi. Bitmap pasangan `1020²` bit per worker.

## Pelajaran audit yang WAJIB diterapkan

1. **Cakupan pasangan dihitung, bukan ditulis.** `observed_pairs` per skenario dari hitungan nyata di loop; `missing_pairs` dan `self_pairs` dari bitmap pasangan `(i,j)` yang dikunjungi. Hasil tiap pasangan bergantung pada atribut KEDUA entitas dan derau pasangan deterministik berbasis hash `(i,j,skenario)`. Selftest memuat kontrol negatif (satu pasangan dilubangi -> `missing_pairs=1`) dan uji sensitivitas pasangan.
2. **SIM-11:** `self_pairs` = jumlah pasangan diri yang **dievaluasi sebagai interaksi** = **0**; diagonal yang dilewati **tidak** dihitung. `scenarios_all.csv` wajib memuat kolom `observed_pairs`, `missing_pairs`, `self_pairs` (`1039380`, `0`, `0`), dan `results.json.all_pairs_audit.self_pairs == 0`.
3. **SIM-12:** `results.json.determinism` memuat `det_csv_fnv1a`, `det_svg_fnv1a`, `worker_parity_fnv1a`, `run1_hash`, `run2_hash`, dan `small_csv_fnv1a`. Rancang agar `run1_hash == det_csv_fnv1a`; bila tidak, tulis `run_hash_definition`. Dokumen penjelasan mencantumkan `det_csv_fnv1a` **dan** `run1_hash`.
4. **SIM-13:** Plasebo = kebijakan berlabel diacak yang memakai **aliran PRNG dan urutan konsumsi identik** dengan kontrol; hanya label yang diacak. `selftest` wajib menguji bahwa pada seed sama plasebo vs kontrol menghasilkan metrik **identik bit-demi-bit** di jalur label-nol. Bila plasebo tetap signifikan di data penuh, laporkan jujur (UMM-03).
5. **SIM-14, SLB-07:** SVG ≥ 6 jenis grafik (struktur/tag berbeda); baris logika domain-spesifik ≥ 70% terhadap sim lain apa pun bahasanya (`scripts/compare_sim_code.py` terhadap `<PEMBANDING_SIM_1>`, `<PEMBANDING_SIM_2>`, `<PEMBANDING_SIM_3>`); `SPEC.md` memuat bagian "Mekanisme inti" dengan nama fungsi nyata dan hipotesis trade-off sebelum dikunci.
6. **SIM-15, SIM-17:** `OUT_DIR ?= out` dipakai oleh `make`, `make selftest`, `make small`. `RUN_DIR ?= ../../../outputs/<NOMOR_HARI_SESI>` hanya dipakai `make run`, `make workers`, `make verify` dan dibuat dengan `mkdir -p` saat dijalankan. Proyek yang disalin ke `/tmp` harus lulus `make selftest` dan `make small`.
7. **Status kriteria sinkron dengan verifikasi.** Jalankan `merge_scenarios.py verify` dan `bundle_svgs.py verify`, lalu tulis `results.json` SESUDAHNYA.
8. **Baris sumber jujur (`SIM-17`).** Registry dibangkitkan saat runtime dari aturan kompak; laporkan `counts.logical_lines` dan `counts.total_lines` terpisah.
9. **Ledger integer independen.** Tiap komponen neraca dihitung sendiri; residu = 0 harus bermakna.
10. **Statistik bermakna (SIM-08).** Replikasi sentinel punya derau stokastik nyata; lantai `se >= 1e-6` dikunci di SPEC; `|t| > 1e3` atau `|d| > 50` ditandai `hampa`. `constant_columns == 0` pada kolom metrik; `loop_allocs == 0`.
11. **Hipotesis jujur** klaim tunggal dengan *falsifier*, dikunci dengan hash SPEC sebelum run; jangan ubah ambang setelah melihat hasil; laporkan yang gagal.
12. **Kunci SPEC dengan benar (UMM-04).** `SPEC.md` dikunci sebelum full run; `spec_lock_hash` = SHA-256 penuh (64 heksadesimal); `SPEC.md` tidak diubah sesudah dikunci.
13. **Tuas kebijakan harus hidup.** Sebelum SPEC dikunci, uji `make small` kontrol vs tiap intervensi; target 8/8 berbeda nyata, termasuk trade-off non-monoton.
14. **Berkas terlacak baru ≤ 150** keseluruhan, **≤ 60 di folder proyek**; tiap berkas terlacak non-arsip ≤ 1 MiB (UMM-06).
15. **SIM-09:** hanya `scripts/bundle_svgs.py bundle <KODE_SESI_PENDEK>`, `verify <KODE_SESI_PENDEK>`, `scripts/merge_scenarios.py merge <KODE_SESI_PENDEK>`, `verify <KODE_SESI_PENDEK>`; tidak pernah tanpa argumen.
16. **Jangan menyentuh sesi lama** (`<DAFTAR_SESI_LAMA>`) dan lindungi berkas kotor pengguna (`<BERKAS_KOTOR_PENGGUNA>`); jangan sentuh branch lain.
17. Tidak ada tautan absolut lokal (skema `file:` atau path home pengguna) di berkas yang di-commit.

## Pemeriksaan awal dan perlindungan repo (setelah gerbang lulus)

1. `git status --short`, `git log --oneline -5`, `git branch`, tanggal `Asia/Makassar` (`<TANGGAL_WITA>`), `.venv/bin/python --version && .venv/bin/python -c 'import numpy; print(numpy.__version__)'`, jumlah CPU, `uname -m`.
2. Baca `RULES.md`, `docs/project-explanations/PROMPT.md`, `docs/standar/*.md`, proyek sim terbaru (`<PEMBANDING_SIM_1>`, `<PEMBANDING_SIM_2>`), `scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`, `scripts/compare_sim_code.py`.
3. **Cek duplikasi** dengan `rg` di `docs/project-explanations/`, `projects/`, `docs/ROADMAP.md` untuk kata kunci domain `<KATA_KUNCI_DUPLIKASI>`; tulis hasilnya di dokumen.
4. Catat semua path kotor sebelum mulai; lindungi perubahan pengguna. Jangan sentuh/centang `ROADMAP.md`; jangan `git add -A`.
5. Identitas git (UMM-08): commit hanya atas nama `Orls967 <2410817210017@mhs.ulm.ac.id>`, tanpa trailer `Co-Authored-By` atau atribusi lain; jangan `git push`.

## Registry

- Tepat **330 peran kanonis** (22 keluarga × 15), tiap peran punya ID, nama, jobdesk unik, otorisasi, dan aksi.
- Tepat **1.020 entitas unik**, 34 per ekosistem, tiap entitas satu `role_id` dan satu `ecosystem_id`. Seluruh 330 peran dipakai, **tiap peran ≥ 3 entitas** (SIM-03).
- Tepat **30 ekosistem**; tiap ekosistem punya benchmark kontrol, tujuan, metrik utama, fixture, dan aturan proses khusus.

## Interaksi all-pairs wajib (setiap skenario penuh)

- Setiap pasangan berarah `(i, j)`, `i != j` berinteraksi minimal sekali: **1.039.380 pasangan** per skenario; kedua arah dievaluasi sendiri-sendiri.
- Per skenario dicatat `expected_pairs=1039380`, `observed_pairs` (hitung), `missing_pairs`, `self_pairs` (bitmap; dua yang terakhir `0`). Jadwal deterministik 630 langkah; audit bitmap setelah semua interaksi.
- Trace lengkap hanya satu skenario referensi, trace kecil untuk sentinel.

## Model

- 630 langkah per skenario; aturan transparan untuk mekanisme domain, kapasitas, biaya, dan dampak sintetis. Ledger per ekosistem; neraca teraudit independen.
- Sembilan kebijakan termasuk kontrol dan paket seimbang. Seed deterministik per skenario/entitas; CRN (`policy_crn_summary` memuat 9 entri); interval kepercayaan dari replikasi sentinel (≥ 3 SE untuk klaim signifikan).
- Metrik umum dengan satuan beragam (`<DAFTAR_METRIK_UTAMA>`) + metrik khusus per ekosistem. Setiap kolom CSV metrik benar-benar bervariasi.

## Implementasi Python 3.11+ + NumPy (`docs/standar/BAHASA_PYTHON.md`, `SIM_BAHASA.md`: SLB-04, SLB-06, SLB-07, SIM-04, SIM-05, SIM-17)

`projects/python/<NOMOR_HARI_SESI>_<NAMA_PROYEK_LOWER>_py/{Makefile,SPEC.md,meta.json,README.md,.gitignore,run.py,<NAMA_PROYEK_LOWER>/*.py,tests/test_selftest.py,out/}` (opsional tepat `1` `report.ipynb`, lihat `SLB-06`)

- **PY-02, SLB-04:** dependensi runtime hanya stdlib Python, `numpy`, dan `scipy` (`0` paket eksternal lain). Tier wajib **`11e15r`** (`SIM-16`, `9.720` skenario, `1.039.380` pasangan terarah penuh per skenario).
- **PY-05, PY-06, SLB-04, SLB-07:** wajib menyetel `os.environ["OMP_NUM_THREADS"] = "1"` dan `os.environ["OPENBLAS_NUM_THREADS"] = "1"` **sebelum** mengimpor `numpy`/`scipy`. RNG memakai `numpy.random.Generator(numpy.random.PCG64(derive_seed(...)))` disertai derau pasangan deterministik berbasis hash `uint64` vektor; dilarang `np.random.seed` dan `random` global; pemformat angka CSV deterministik buatan sendiri; hash FNV-1a 64-bit atas byte CSV identik dengan definisi C.
- **SLB-04:** loop pasangan wajib **tervektorisasi dengan `numpy` per skenario** (bukan loop Python per pasangan agar selesai dalam target ≤ 45 menit); array kerja dan bitmap `uint8` dipra-alokasi per worker; paralelisme memakai `multiprocessing` konteks **`spawn`** dengan pembagian skenario statis dan penggabungan berurut ID; reduksi memakai urutan tetap (`math.fsum` atau penjumlahan berurut pada hasil per skenario).
- **SLB-06 (opsional notebook):** boleh menyertakan tepat `1` `report.ipynb` di folder proyek yang **hanya membaca** `outputs/<NOMOR_HARI_SESI>/` (tanpa menjalankan simulasi, tanpa `def test_`), dieksekusi headless bila `nbclient`/`nbconvert` tersedia di `.venv`, keluaran sel dibersihkan/dibatasi agar berkas `< 1 MiB`, dan dihitung dalam batas `60` berkas terlacak; bila `nbclient`/`nbconvert` tidak tersedia di `.venv`, jangan buat notebook dan catat di Deviasi.
- Modularisasi di `<NAMA_PROYEK_LOWER>/` (`rng.py`, `registry.py`, `<MODUL_DOMAIN_1>.py`, `<MODUL_DOMAIN_2>.py`, `model.py`, `pairs.py`, `scenarios.py`, `audit.py`, `stats.py`, `output.py`, `report_svg.py`, `stages.py`) plus `run.py`.
- **PY-03, SIM-15, SIM-17, SLB-04 (target Makefile persis):** `make` (`.venv/bin/python -m py_compile ...`), `make selftest` (`.venv/bin/pytest -q tests/test_selftest.py`), `make small`, `make run`, `make workers`, `make verify`. `OUT_DIR ?= out`, `RUN_DIR ?= ../../../outputs/<NOMOR_HARI_SESI>`.
- **PY-07:** `.gitignore` proyek mengecualikan `__pycache__/`, `*.py[cod]`, `.pytest_cache/`, `*.egg-info/`, `out/`, `*.csv`, `*.gz`.
- **PY-04, SIM-05, SIM-13 (tepat 1 tes):** tepat `1` fungsi `def test_...` di `tests/test_selftest.py` (`0` berkas `test_*.py` lain), memverifikasi PRNG `PCG64` + hash vektor, ledger, registrasi, all-pairs + lubang, sensitivitas, fixture hitung tangan, paritas worker `1` vs `4` (`spawn`), dan plasebo vs kontrol identik bit-demi-bit di jalur label-nol.
- `meta.json` (UMM-11): `day: <HARI_ANGKA>`, `session: "<HURUF_SESI>"`, `topic_no: null`, `type: "sim"`, `language: "python"`, `topic: "<TOPIK_SINGKAT>"`, `date: "<TANGGAL_WITA>"`.
- Skrip bantu Python yang sudah ada (`update_readme.py`, `check_docs.py`, `merge_scenarios.py`, `bundle_svgs.py`, `compare_sim_code.py`) dipakai hanya untuk dokumentasi/arsip/audit; inti simulasi seluruhnya ditulis dalam Python 3.11+ + NumPy.

## Tahapan wajib `S001`–`S165`

Tiap tahap menghasilkan ≥ 1 artefak tercatat di manifest dan benar-benar melakukan sesuatu. Delapan kelompok: A fondasi & registry · B mekanisme inti domain · C proses 30 ekosistem · D interaksi all-pairs · E kebijakan & grid 9.720 · F CRN & sensitivitas · G visualisasi & audit · H benchmark, integritas, laporan.

## Aturan output RAMPING

- Satu aliran `outputs/<NOMOR_HARI_SESI>/scenarios_all.csv` (kolom pertama `_scenario`; 9.720 baris; wajib kolom `observed_pairs`, `missing_pairs`, `self_pairs`), lalu `gzip -n -9` -> `scenarios_all.csv.gz`. Hanya `.csv.gz` terlacak; `.csv` mentah, `traces/trace_all_*.csv`, dan `svgs/*.svg` di luar 24 sampel tidak terlacak.
- Sampel terlacak: tepat 60 skenario pertama, `samples/sc_00000.csv … sc_00059.csv`. Trace referensi dan sentinel: satu `.csv.gz` gabungan (> 5 MB -> potong ke sentinel + ringkasan referensi dan catat di Deviasi).
- **SVG** ≥ 6.555 ke `outputs/<NOMOR_HARI_SESI>/svgs/` (valid XML, ≤ 15.360 byte, koordinat dibulatkan 1–2 desimal); **≥ 6 jenis grafik berbeda** dari data berbeda; ukuran tidak seragam (min < median < maks); seluruh hash unik. Terlacak hanya 24 pertama + yang dirujuk dokumen; seluruh set di `svgs_all.tar.gz` deterministik.
- Daftarkan `<KODE_SESI_PENDEK>` di `scripts/merge_scenarios.py` (`SESSIONS`, `expected_rows` `9720`) dan `scripts/bundle_svgs.py` (`SETS`); `LEGACY_SIM_PROJECTS` dan `PRE_SIM17_PROJECTS` **tidak** boleh ditambah.
- Entri manifest ≥ 19.440 dihitung dari manifest/arsip, bukan berkas terlacak. Laporkan `git ls-files | wc -l` sebelum/sesudah.
- Bila membuat `report.ipynb` (`SLB-06`), pastikan hanya membaca `outputs/<NOMOR_HARI_SESI>/`, bebas `def test_`, ukuran `< 1 MiB`, dan terhitung dalam `<= 60` berkas terlacak.
- `results.json` < 200 KB; kecuali arsip, tak ada berkas > 1 MiB terlacak.

## `results.json` (SIM-06, SIM-11, SIM-12, SIM-17) dan 15 kriteria

Kunci wajib `outputs/<NOMOR_HARI_SESI>/results.json`: `project_id`, `project_title`, `day`, `session`, `spec_lock_hash`, `synthetic_scope_disclaimer`, `run_completed_without_errors`, `runtime`, `counts` (wajib memuat `logical_lines`, `total_lines`, `svg_chart_types`), `determinism` (`det_csv_fnv1a`, `det_svg_fnv1a`, `worker_parity_fnv1a`, `run1_hash`, `run2_hash`, `small_csv_fnv1a`), `all_pairs_audit` (`self_pairs == 0`), `vacuous_flags`, `schema_audit`, `criteria` (**tepat 15 entri**), `policy_crn_summary` (**9 entri**). Status hanya `tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`.

Kunci rumus dan ambang di SPEC sebelum full run:

1. 1.020 entitas, 330 peran, 30 ekosistem, 630 langkah, 165 tahap, 9.720 skenario.
2. Semua peran dipakai (tiap peran ≥ 3 entitas), jobdesk unik; tiap entitas satu peran dan satu ekosistem.
3. Tiap skenario: `observed_pairs` hasil hitung = 1.039.380, `missing_pairs=0`, `self_pairs=0` (bitmap); kontrol negatif lubang terdeteksi; sensitivitas pasangan lolos.
4. Trace referensi memuat semua pasangan unik, event valid, langkah dalam rentang.
5. Ledger/neraca independen lulus (residu = 0 per skenario dan ekosistem).
6. Semua metrik finite dan dalam batas.
7. Fixture hitung tangan mekanisme inti cocok.
8. Benchmark 30 ekosistem berbeda secara substantif.
9. Paritas worker `1/2/4/8` (`SIM-08`, `SIM-16`) boleh diuji pada mode `small`; **dua full run wajib identik**. Hash CSV/SVG/trace/arsip independen.
10. ≥ 9.720 baris skenario, ≥ 6.555 SVG valid XML ≤ 15.360 byte dengan ≥ 6 jenis grafik, ≥ 19.440 entri manifest.
11. **Audit kolom konstan:** `constant_columns == 0` pada kolom metrik; kolom bukti audit pasangan dikecualikan secara eksplisit dan dijelaskan.
12. `vacuous_flags` kosong atau tiap flag dijelaskan; flag selalu 0/1 dilaporkan, bukan dihitung lulus.
13. Kontras CRN 9 kebijakan vs kontrol (≥ 3 SE, ukuran efek, SE-lantai) plus **tiga hipotesis tunggal** terkunci sebelum run dengan *falsifier*: (a) `<HIPOTESIS_A>`; (b) `<HIPOTESIS_B>`; (c) **trade-off** `<HIPOTESIS_C_TRADEOFF>`; plus satu **kontrol negatif plasebo** (`SIM-13`).
14. Arsip `scenarios_all.csv.gz` dan `svgs_all.tar.gz` lolos `merge_scenarios.py verify <KODE_SESI_PENDEK>` / `bundle_svgs.py verify <KODE_SESI_PENDEK>` bit-per-bit; `results.json` ditulis sesudah verify; `spec_lock_hash` = SHA-256 penuh `SPEC.md`.
15. Cakupan sintetis; portabilitas (`OMP_NUM_THREADS=1`/`OPENBLAS_NUM_THREADS=1` aktif sebelum impor `numpy`, tanpa `np.random.seed`, `make selftest && make small` jalan setelah disalin ke `/tmp` (`SIM-15`), `report.ipynb` mematuhi `SLB-06` (atau dicatat di Deviasi bila tidak dibuat)); berkas terlacak sesuai batas; tak ada path home absolut, skema URL berkas lokal, `reference.md`, `RULES.md`, `PROMPT.md`, biner terlacak; baris logika ≥ 2.775 (`counts.logical_lines`); dokumen ≥ 35 butir teori yang merujuk fungsi nyata.

Konstanta literatur ditulis "dari ingatan literatur" dengan ambang longgar sebelum run. Lapor jujur kriteria yang gagal atau hampa (UMM-03).

## Verifikasi, dokumentasi, Git

- `make selftest`, `make small`, ≥ 3 benchmark run, **dua full run** (`make run`), `make workers`, `make verify`; uji salin ke `/tmp` (`cp -r` lalu `make selftest && make small`); cek `OMP_NUM_THREADS=1`/`OPENBLAS_NUM_THREADS=1` sebelum impor `numpy` dan status `SLB-06` (`report.ipynb`). Laporkan runtime penuh, median/MAD, arsitektur, versi toolchain (`.venv/bin/python --version && .venv/bin/python -c 'import numpy; print(numpy.__version__)'`), worker, memori puncak.
- Jalankan `.venv/bin/python scripts/compare_sim_code.py` terhadap `<PEMBANDING_SIM_1>`, `<PEMBANDING_SIM_2>`, `<PEMBANDING_SIM_3>` dan laporkan persen domain-spesifik (target ≥ 70%).
- Dokumen `docs/project-explanations/<NOMOR_HARI_SESI>_sim_<NAMA_PROYEK_LOWER>-py.md` (UMM-05) dengan tepat 11 bagian `## 1.` s.d. `## 11.`, ≥ 35 butir teori di Bagian 9; pisahkan **FAKTA**, **ASUMSI**, **HASIL**, **BATAS MODEL**; sertakan Deviasi, `det_csv_fnv1a`, dan `run1_hash`. Tambah tautan di `docs/project-explanations/README.md`.
- Tambah `docs/CHANGELOG.md`; jalankan `.venv/bin/python scripts/update_readme.py` (penomoran README per sesi: **ini sesi <SESI_README>**) dan `.venv/bin/python scripts/check_docs.py` sampai 0 pelanggaran. Jangan centang ROADMAP.
- Sebelum commit terakhir jalankan: `.venv/bin/pytest -q`, `.venv/bin/python scripts/check_docs.py`, dan `.venv/bin/python scripts/check_project_standard.py --kind sim --lang python projects/python/<NOMOR_HARI_SESI>_<NAMA_PROYEK_LOWER>_py` (semuanya harus 0 pelanggaran).
- Stage hanya proyek dan dokumen/output sesi ini. Commit kecil bertahap (≤ 12 MB per commit, **maks 15 commit**), Conventional Commits `feat|docs|chore(<NOMOR_HARI_SESI>): …`, tanpa trailer atribusi. **Jangan `git push`.**

## Laporan akhir

Hasil praflight; hasil 30 ekosistem; jumlah entitas/peran/skenario/interaksi; bukti all-pairs dari bitmap dan `self_pairs`; neraca independen; ukuran `scenarios_all.csv.gz` dan `svgs_all.tar.gz`; jumlah SVG, jenis grafik, min/median/maks ukuran, hash unik; jumlah entri manifest; berkas terlacak sebelum -> sesudah; runtime, median/MAD, arsitektur, versi toolchain, worker, memori puncak; hash determinisme (`det_csv_fnv1a`, `run1_hash`, `small_csv_fnv1a`) dan worker parity; status 15 kriteria; jumlah tuas kebijakan hidup (x/8) dan hasil trade-off; hasil plasebo; kolom konstan; `vacuous_flags`; `logical_lines` vs `total_lines`; persen domain-spesifik; kecocokan `spec_lock_hash`; hasil `check_project_standard.py`; hasil cek duplikasi; hasil uji `/tmp` dan portabilitas; deviasi; commit sebelum -> sesudah; hal yang belum tercapai beserta alasannya.
