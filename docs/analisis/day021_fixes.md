# Laporan Perbaikan Audit Day 21 (`21a`–`21o`)

Dokumen ini mencatat perbaikan atas 12 temuan audit independen pada [day021_review.md](day021_review.md) (`F-01`–`F-12`) tanpa melonggarkan ambang/guard, tanpa menyunting `SPEC.md` sesi mana pun, tanpa menyunting `results.json` secara manual, dan tanpa menambahkan kode pengisi (*padding*).

## 1. Perubahan Standar & `versi_standar`

- **`versi_standar` lama:** `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499`
- **`versi_standar` baru:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Commit standar:** `fb1b3998f8` (`chore(standar): tighten QNT-13/14/18/19 and SIM-10 guards and update STANDAR.lock`)
- **Ringkasan penambahan guard (hanya memperketat, nol pelonggaran):**
  - `QNT-13`: `abs(abs(estimate - anchor_value) - abs_error) <= 1e-9` dan kecocokan status terhadap `abs_error <= tolerance` pada `criteria` dan `anchors`.
  - `QNT-14`: setiap ID di `vacuous_flags` wajib berstatus `hampa` (baik di `criteria` maupun `hypotheses`); hipotesis dengan `se == 0` atau `se < se_floor` wajib `hampa` atau tidak memuat `se`/`t_stat`/`cohen_d`; `vacuous_flags` sim wajib list non-null (`[]`).
  - `QNT-18` (baru): larangan meneruskan literal `true`/`True`/`1` untuk argumen `*_ok`/`trace_valid`/`archive_verified` pada jalur `run`/`verify` dan larangan cek paritas trivial `checksum != ""` (pengecualian eksplisit hanya untuk `tests/`/`selftest`).
  - `QNT-19` (baru) & `SIM-10` (diperketat): `logic_lines_non_catalog` hanya menghitung kode produksi (tidak mengikutsertakan `tests/`/`test/`/`*_test.go`), dengan hitung ulang otomatis terhadap `results.json`.
  - Peringatan non-gagal `SIM-THEORY-DUP`: menghitung Jaccard butir Bagian 9 antar dokumen penjelasan sim dan mencetak peringatan untuk pasangan ≥ 0,50.
  - `scripts/preflight.py` diperbarui agar `QUANT_DAY18_RULE_IDS` mengenali `QNT-11`–`QNT-19`, dan `tests/test_standar_gate.py` diperluas dengan fixture positif/negatif (`13 passed`).
- **Catatan untuk sesi berikutnya:** sesi **`21p`** wajib mencantumkan dan menggunakan hash `versi_standar` baru (`847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).

## 2. Status Per Temuan (`F-01`–`F-12`)

| ID | Keparahan | Sesi | Status | Ringkasan Perbaikan & Bukti |
|---|---|---|---|---|
| `F-01` | Kritis | `21o` | **diperbaiki** | `projects/cpp/day021o_symposion_varswap/src/eval.cpp` menghapus penimpaan literal `"tercapai"` pada `H8_Placebo_P0`; `H8_Placebo_P0` kini berstatus `hampa` sesuai `vacuous_flags` (`QNT-14`), sedangkan `K11` menilai keberhasilan detektor menandai plasebo (`1341c2f479`). |
| `F-02` | Tinggi | `21a`–`21c`, `21f`–`21o` | **diperbaiki** | Seluruh literal `true`/`True`/`1` pada jalur `run`/`verify` dan cek paritas trivial `checksum != ""` diganti cek nyata (paritas mode `small` 1 vs 4/1-2-4-8 worker, probe detektor `hampa`, hook `loop_allocs`, verifikasi `trace_sentinel`, fixture neraca). Cek yang hanya dapat dilakukan di luar biner (`-O0/-O2`, `go vet`/`-race`, uji salinan `/tmp`) dilaporkan jujur sebagai `selftest_only` dan menurunkan status `K14`/`C15` (`1341c2f479`, `278eea1f90`, `c258e65683`, `329cc65f8e`, `e23fd4bf5e`). Guard `QNT-18` ditambahkan (`fb1b3998f8`). |
| `F-03` | Tinggi | `21j`, `21l` (+ bonus `21m`) | **diperbaiki** | `21j` `K03`/`A3_MC_vs_Quad` (`src/eval.cpp`) kini melaporkan `anchor_value` dan `estimate` dari sel penyumbang `max_err` yang sama (`UOC H=125`: `2.55264754575` vs `2.55782087243`, `abs_error = 0.005173326674659`). `21l` `K04`/`A4_MRT_Variance_Order` (`lib/harmonia/eval.rb`) kini memakai pelanggaran ketaksamaan `max(0, sigma_GMV-sigma_ERC, sigma_ERC-sigma_EW)` dengan `anchor_value = 0.0`, `estimate = 0.0`, `abs_error = 0.0` dan ketiga sigma di `measured`. Guard baru juga menangkap `21m` `A4_Opposite_Cega_Sign` (`estimate: -5.97765 -> 0`, `abs_error: 0`) yang ikut diperbaiki (`278eea1f90`, `c258e65683`). |
| `F-04` | Tinggi | `21a`, `21b`, `21c` | **diperbaiki sebagian** | (a) Penyebab `mean_no_show_idle_slot_unit` identik (`310,5`/`468,0`) antara `21a` dan `21c` teridentifikasi: rumus deterministik `(opened * 3) / 100` tanpa suku stokastik + jadwal `baseCrew`/`D8`/`POL_4` identik di `21a` (`internal/peaks/peaks.go:102-108`) dan `21c` (`src/patrol.c:20`), dicatat di errata. (b) Seluruh butir Bagian 9 pada `21a`, `21b`, `21c` ditulis ulang spesifik domain sehingga peringatan `SIM-THEORY-DUP` (Jaccard ≥ 0,50) turun dari `14/12/13` menjadi **`0/0/0`** lintas seluruh repo. (c) Arketipe 9 kebijakan/3 hipotesis/36 kolom CSV tidak dirancang ulang karena hasil terkunci; diakui di errata dan sesi sim berikutnya wajib berbeda mekanisme (`e23fd4bf5e`). |
| `F-05` | Tinggi | `21b`, `21c` (+ konsistensi `21a`) | **diperbaiki** | `tests/` dan `*_test.go` dikecualikan dari `logic_lines_non_catalog` (`21a`: `3107 -> 3058`; `21b`: `2775 -> 2733`; `21c`: `2778 -> 2716`). Tanpa kode pengisi, `C15` pada `21b` dan `21c` turun jujur menjadi `belum tercapai` (`15/15 -> 14/15`), disinkronkan di dokumen penjelasan, README proyek, dan `site/content/summaries.json` (`e23fd4bf5e`). Guard `SIM-10` ditambahkan (`fb1b3998f8`). |
| `F-06` | Sedang | `21a` | **diperbaiki** | `vacuous_flags` di `projects/go/day021a_ondol_go/cmd/ondol/main.go` diinisialisasi via `make([]string, 0)` sehingga terserialisasi `[]` bukan `null` (`e23fd4bf5e`). |
| `F-07` | Sedang | `21n`, `21o` | **diakui, tidak diubah (errata)** | `SPEC.md` terkunci; catatan errata ditambahkan di `docs/project-explanations/day021n_quant_cynefin-kou.md` (`A5` berbagi `kou.Params.CharFunc`) dan `day021o_quant_symposion-varswap.md` (`A3` menguji independensi metode inversi COS vs Gil–Pelaez atas fungsi karakteristik `char_func_log_fwd` yang sama) (`1341c2f479`, `c258e65683`). |
| `F-08` | Sedang | `21a`, `21b`, `21c` | **diperbaiki** | `C14_ArchiveAndSpecLock` pada jalur `verify` ketiganya kini memanggil `scripts/merge_scenarios.py verify <id>` dan `scripts/bundle_svgs.py verify <id>` secara nyata dan menilai kode keluarnya, bukan hanya keberadaan berkas (`e23fd4bf5e`). |
| `F-09` | Rendah | `21n` (`21d`, `21e`) | **diakui, tidak diubah (errata)** | `SPEC.md` terkunci; catatan errata ditambahkan di `docs/project-explanations/day021n_quant_cynefin-kou.md` bahwa `SPEC.md:41` menulis `z_crit_A = 3.914` padahal nilai eksak yang dipakai kode adalah `3.909225` (tidak mengubah keputusan hipotesis mana pun). Pembulatan minor `21d`/`21e` pada `SPEC.md` dibiarkan karena `SPEC.md` terkunci (`c258e65683`). |
| `F-10` | Rendah | `21o` | **diperbaiki** | `projects/cpp/day021o_symposion_varswap/src/io_out.cpp` mengganti format fixed 12 digit menjadi notasi ilmiah (`std::setprecision(12)`) sehingga `A4` (`8.715250743307e-15`) dan `A8`/`K04` (`3.920475055708e-14`) tidak lagi terbulatkan ke `0.0` (`1341c2f479`). |
| `F-11` | Rendah | `21m` | **diperbaiki** | Fungsi *dead code* `forwardPair` dihapus dari `projects/typescript/day021m_oikos_quanto/src/mc2d.ts`; `tsc` dan selftest tetap lulus (`c258e65683`). |
| `F-12` | Rendah | `21m`, `21n` (+ `versi_standar`) | **diperbaiki sebagian** | Bidang `se`, `t_stat`, dan `cohen_d` dihilangkan dari hipotesis analitik/deterministik `H10_Placebo_ZeroFxVol` (`21m`) dan `H11_Placebo_AnalyticEqual` (`21n`) (`c258e65683`). Catatan `versi_standar` pada dokumen sesi lama tidak disisipkan retroaktif ke seluruh 15 dokumen penjelasan; hash baru dicatat pada laporan ini dan `STANDAR.lock`. |

## 3. Kriteria & Hipotesis yang Turun Status Akibat Perbaikan Jujur

| Sesi | Item | Status Lama | Status Baru | Ringkasan Kriteria Lama → Baru | Penyebab Jujur |
|---|---|---|---|---|---|
| `21a` | `C15_PortabilityAndLogicLines` | `tercapai` | `sebagian` | `15/15 tercapai` → `14/15 tercapai, 1 sebagian` | Portabilitas (`-gcflags="all=-N -l"` & `/tmp`) hanya diuji di `selftest`/manual (`port=selftest_only`), bukan di jalur `verify`; `non_cat=3058 >= 2775` tetap lulus. |
| `21b` | `C15_PortabilityAndLogicLines` | `tercapai` | `belum tercapai` | `15/15 tercapai` → `14/15 tercapai, 1 belum tercapai` | `non_cat=2733 < 2775` setelah `tests/` dikecualikan (`SIM-10`) tanpa padding, ditambah `port=selftest_only`. |
| `21c` | `C15_PortabilityAndLogicLines` | `tercapai` | `belum tercapai` | `15/15 tercapai` → `14/15 tercapai, 1 belum tercapai` | `non_cat=2716 < 2775` setelah `tests/` dikecualikan (`SIM-10`) tanpa padding, ditambah `port=selftest_only`. |
| `21n` | `K14` | `tercapai` | `sebagian` | `12/14 tercapai, 2 sebagian` → `11/14 tercapai, 3 sebagian` | `go vet`/`-race` hanya diuji di `selftest`/eksternal (`vet=selftest_only`); paritas & independensi impor diverifikasi nyata di jalur `run`. |
| `21o` | `K14` | `tercapai` | `sebagian` | `9/14 tercapai, 2 sebagian, 3 belum` → `8/14 tercapai, 3 sebagian, 3 belum` | Paritas `-O0` vs `-O2` hanya diuji saat kompilasi luar (`o0_o2=selftest_only`); paritas 1/4 worker & `loop_allocs=0` diverifikasi nyata di `run`. |
| `21o` | `H8_Placebo_P0` (hipotesis) | `tercapai` | `hampa` | (entri `hypotheses`, bukan `criteria`) | Masuk `vacuous_flags` (`se_below_floor`), wajib berstatus `hampa` sesuai `QNT-14`. |

## 4. Tabel Selisih `results.json` & Bukti Determinisme Inti

Seluruh 15 `spec_sha256`/`spec_lock_hash` cocok (`15/15`), seluruh 15 `grid_checksum_fnv1a`/`det_csv_fnv1a` identik bit-demi-bit dengan sebelum perbaikan, dan seluruh 18 arsip (`day021d`–`day021o` `grid.csv.gz`; `day021a`–`day021c` `scenarios_all.csv.gz` dan `svgs_all.tar.gz`) lulus `shasum -a 256 -c` terhadap hash pra-perbaikan (isi CSV terdekompresi seluruh sesi yang diregenerasi terbukti 100% identik bit-demi-bit).

| Sesi | Checksum Inti (Identik) | Kunci `results.json` yang Berubah (`lama -> baru`) |
|---|---|---|
| `21a` | `4c40606d90fb344b` | `vacuous_flags: null -> []`; `counts.logic_lines_non_catalog/logical_lines: 3107 -> 3058`; `logic_lines_total: 3143 -> 3094`; `total_lines: 3616 -> 3559`; `C07.measured/threshold: 'fixtures=verified' -> 'fixtures=true ledger_fail=0'`; `C15.measured: 'port=true allocs=0 non_cat=3107' -> 'port=selftest_only allocs=0 non_cat=3058'`; `C15.status: 'tercapai' -> 'sebagian'`. |
| `21b` | `e8df5b589c76685c` | `counts.logic_lines_non_catalog/logical_lines: 2775 -> 2733`; `logic_lines_total: 2805 -> 2763`; `total_lines: 3181 -> 3127`; `C07.measured/threshold: 'fixtures=verified' -> 'fixtures=true ledger_fail=0'`; `C15.measured: 'allocs=0 non_cat=2775' -> 'port=selftest_only allocs=0 non_cat=2733'`; `C15.threshold: 'allocs=0 non_cat>=2775' -> 'port=true allocs=0 non_cat>=2775'`; `C15.status: 'tercapai' -> 'belum tercapai'`. |
| `21c` | `415259a475ea55d0` | `counts.logic_lines_non_catalog/logical_lines: 2778 -> 2716`; `logic_lines_total: 2805 -> 2743`; `total_lines: 3161 -> 3085`; `C07.measured/threshold: 'fixtures=verified' -> 'fixtures=true ledger_fail=0'`; `C15.measured: 'allocs=0 non_cat=2778' -> 'port=selftest_only allocs=0 non_cat=2716'`; `C15.threshold: 'allocs=0 non_cat>=2775' -> 'port=true allocs=0 non_cat>=2775'`; `C15.status: 'tercapai' -> 'belum tercapai'`. |
| `21d` | `0xd03ef1a0d479a06d` | Tidak diubah (`0` perubahan). |
| `21e` | `0xe4f98694202a0409` | Tidak diubah (`0` perubahan). |
| `21f` | `0x9efa1c0c5650ba20` | `logic_lines_non_catalog: 1186 -> 1198`; `logic_lines_total: 1191 -> 1203`; `runtime.seconds: 6.709 -> 8.318` (cek paritas 1 vs 4 nyata). |
| `21g` | `0x85b31d5f86e6a200` | `logic_lines_non_catalog: 931 -> 951`; `logic_lines_total: 944 -> 964`; `runtime.seconds: 9.523 -> 14.167` (cek paritas 1 vs 4 nyata). |
| `21h` | `0xdb4cacc100cf1824` | `logic_lines_non_catalog: 1358 -> 1377`; `logic_lines_total: 1364 -> 1383`; `runtime.seconds: 0.080 -> 0.140` (cek paritas 1 vs 4 nyata). |
| `21i` | `0xee089103ca3f1903` | `logic_lines_non_catalog: 1562 -> 1591`; `logic_lines_total: 1579 -> 1608`; `runtime.seconds: 0.349 -> 0.622` (cek paritas 1 vs 4 nyata). |
| `21j` | `0x379b816711ae8f37` | `anchors[A3_MC_vs_Quad]` & `criteria[K03]`: `anchor_value: 9.12922065627 -> 2.55264754575`, `estimate: 9.12459906701 -> 2.55782087243` (`abs_error = 0.005173326674659` tetap); `logic_lines_non_catalog: 1821 -> 1893`; `logic_lines_total: 1850 -> 1922`; `runtime.elapsed_sec: 2.619 -> 2.536`. |
| `21k` | `0xa4a530b515cd69c6` | `logic_lines_non_catalog: 1159 -> 1167`; `logic_lines_total: 1178 -> 1186`; `runtime.elapsed_sec: 14.822 -> 17.412`. |
| `21l` | `0x9fb09adb7cc007a4` | `anchors[A4_MRT_Variance_Order]` & `criteria[K04]`: `anchor_value: 0.062661 -> 0.0`, `estimate: 0.118565 -> 0.0`, `K04.measured: 'inequality=true' -> 'viol=0.00e+00 (gmv=0.06266<=erc=0.11857<=ew=0.14855)'`; `logic_lines_non_catalog: 1036 -> 1058`; `logic_lines_total: 1040 -> 1062`; `runtime.elapsed_sec: 6.004 -> 7.995`. |
| `21m` | `0x7de6e3bc8fe8eed3` | `anchors[A4_Opposite_Cega_Sign].estimate: -5.97765 -> 0`; `H10_Placebo_ZeroFxVol`: `se`/`t_stat`/`cohen_d` dihapus; `logic_lines_non_catalog: 3015 -> 3018`; `logic_lines_total: 3019 -> 3022`; `K11.measured` disinkronkan; `runtime.elapsed_sec: 2.344 -> 2.685`. |
| `21n` | `0x1f218cbcf9cf7fae` | `K14.measured`: `'..., vet=true' -> '..., vet=selftest_only'`; `K14.status: 'tercapai' -> 'sebagian'`; `criteria_summary`: `tercapai 12->11, sebagian 2->3`; `H11_Placebo_AnalyticEqual`: `se`/`t_stat`/`cohen_d` dihapus; `logic_lines_non_catalog: 2300 -> 2336`; `logic_lines_total: 2308 -> 2344`; `runtime.elapsed_sec: 1.912 -> 1.959`; `peak_rss_bytes: 53008664 -> 57268504`. |
| `21o` | `0xc481b485acd75ed8` | `A4`: `abs_error/estimate: 0.0 -> 8.715250743307e-15`; `A8` & `K04`: `abs_error/estimate: 0.0 -> 3.920475055708e-14`; `K14.measured`: `'..., o0_o2=true, ...' -> '..., o0_o2=selftest_only, ...'`; `K14.status: 'tercapai' -> 'sebagian'`; `criteria_summary`: `tercapai 9->8, sebagian 2->3`; `H8_Placebo_P0.status: 'tercapai' -> 'hampa'`; `logic_lines_non_catalog: 1749 -> 1790`; `logic_lines_total: 1755 -> 1796`; `runtime.elapsed_sec: 13.768 -> 13.163`; `peak_rss_bytes: 10371072 -> 10403840`. |

## 5. Verifikasi Akhir

- `scripts/check_project_standard.py --lint-standard`: `0 pelanggaran`.
- `scripts/check_project_standard.py` pada seluruh 15 sesi (`21a`–`21o`): **`0 pelanggaran` pada ke-15 proyek**, serta **`0` peringatan `SIM-THEORY-DUP`** pada `21a`, `21b`, `21c`.
- `scripts/check_docs.py`: `0 pelanggaran`.
- `.venv/bin/python scripts/build_book_data.py --check`: `errors: 0` (`missing_en_summary: 0`).
- `.venv/bin/pytest -q tests/test_standar_gate.py`: `13 passed`.
- Selftest cepat (< 20 dtk masing-masing) seluruh 13 proyek yang diubah (`21a`, `21b`, `21c`, `21f`, `21g`, `21h`, `21i`, `21j`, `21k`, `21l`, `21m`, `21n`, `21o`): **13/13 lulus**.
- `git log` identitas author/committer seluruh commit perbaikan: 100% `Orls967 <2410817210017@mhs.ulm.ac.id>`, dan `grep -i -E 'claude|co-authored'` kosong.
- Ukuran tiap commit perbaikan jauh di bawah batas `12 MB` (terbesar ~`374 KiB` pada Commit 6).

## 6. Tidak Diverifikasi

1. **`pytest` seluruh repositori:** sengaja tidak dijalankan sesuai aturan keras (hanya `tests/test_standar_gate.py` dan selftest masing-masing proyek yang diubah).
2. **Eksekusi ulang penuh `21d` & `21e`:** tidak dijalankan ulang karena kode tidak diubah, `check_project_standard.py` mencatat `0` pelanggaran pada guard baru, dan `spec_sha256` serta arsip terverifikasi cocok.
3. **Eksekusi ulang penuh 97.200 skenario `21a`–`21c`:** simulasi 97.200 skenario tidak diubah (hanya jalur `verify` dan penghitung baris logika di `audit`/`stats`/`main`), sehingga dijalankan ulang lewat `make verify` (verifikasi bit `scenarios_all.csv.gz` & `svgs_all.tar.gz`, validasi trace sentinel, fixture neraca, dan regenerasi `results.json`).
4. **Uji portabilitas eksternal (`-O0` vs `-O2`, `-gcflags="all=-N -l"`, `go test -race`, salinan `/tmp`):** tidak dieksekusi di dalam jalur `run`/`verify` proyek; sesuai aturan kejujuran, statusnya dilaporkan sebagai `selftest_only` sehingga menurunkan `C15` (`21a`–`21c`) dan `K14` (`21n`, `21o`).
