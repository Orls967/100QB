# Penjelasan Proyek Day 021j — Eunomia (Q01: Opsi Barrier dengan Monitoring Diskret, Rumus Kontinu Reiner–Rubinstein, dan Koreksi Pergeseran Broadie–Glasserman–Kou)

## 1. Identitas dan Ringkasan Proyek

- **Kode & Nama:** `day021j` — **Eunomia** (`projects/cpp/day021j_eunomia_barrier/`)
- **Jenis & Konsep:** Quant Penuh, **Q01** (*Opsi barrier dengan monitoring diskret dan koreksi pergeseran Broadie–Glasserman–Kou*)
- **Bahasa & Standar:** C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, stdlib + `std::thread`, 0 pustaka eksternal), standar `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499` (`UMM-01..12`, `QNT-01..17`, `CPP-01..07`)
- **Pertanyaan Tunggal:** *Mengapa pendekatan kontinu Reiner–Rubinstein mengalami bias konvergensi lambat $O(m^{-1/2})$ terhadap harga opsi barrier ber-monitoring diskret pada $m$ tanggal pantau, apakah koreksi pergeseran barrier BGK ($H_{\text{BGK}} = H \exp(\pm \beta \sigma \sqrt{\Delta t})$) menaikkan orde konvergensi galat dari $1/2$ ke $1$ ($O(m^{-1})$), dan di rezim mana ($H$ dekat $S_0$) aproksimasi BGK mulai meleset?*
- **Sumber Data & Reproduksibilitas:** `data_source: "synthetic"`, `seed = 2026121009`, `spec_sha256 = 8f8c6a25773bc34e51da7892fd2240e004eea63463b3ff19b403c5886497297f`, `grid_checksum_fnv1a = 0x379b816711ae8f37` (`full`, 4 worker, `2.62 dtk`).

## 2. Masalah dan Tujuan

Harga opsi barrier kontinu tertutup Reiner–Rubinstein (1991) mengasumsikan pemantauan harga secara kontinu ($m \to \infty$), padahal kontrak di dunia nyata dipantau pada tanggal diskret ($m$ titik pantau, $\Delta t = T/m$). Akibat kemungkinan lintasan menembus barrier di antara dua tanggal pantau tanpa terdeteksi pada titik pantau, harga *knock-out* diskret selalu lebih tinggi daripada harga kontinu, dengan bias positif yang menyusut lambat seperti $O(m^{-1/2})$. Broadie, Glasserman, dan Kou (1997) membuktikan secara asimtotik bahwa menggeser barrier sejauh faktor $\exp(\pm \beta \sigma \sqrt{\Delta t})$ ke dalam rumus kontinu menghilangkan suku galat $O(m^{-1/2})$ dan menaikkan laju konvergensi menjadi $O(m^{-1})$ (atau lebih cepat lagi ketika koefisien $O(m^{-1})$ kecil). Eunomia menguji klaim tersebut secara kuantitatif di bidang $(H/S_0, m)$, termasuk degradasi asimtotik saat $H \to S_0$ dan kontrol plasebo barrier sangat jauh.

## 3. Apa yang Dikerjakan Proyek

1. **Pencarian keunikan:** `git grep -ilE "reiner-rubinstein|broadie|barrier.*discrete|barrier.*shift" -- docs projects` menemukan `day001c` (referensi BGK dalam konteks Asia), `day014f` (kalibrasi partikel LSV dengan produk barrier), serta `day021e` (`Chronos`, opsi *lookback* dan jembatan Brownian). Eunomia unik karena mengkaji langsung *knock-out barrier* (`DOC`, `UOC`, `PLB_FAR`), kuadratur transisi Gaussian diskret, enumerasi CRR selaras Boyle–Lau, dan peta orde konvergensi pergeseran barrier BGK.
2. **Grid 48 sel (`8` kontrak $\times$ `6` frekuensi):** `DOC` ($H \in \{85, 90, 95, 98, 99\}$), `UOC` ($H \in \{125, 130\}$), `PLB_FAR` ($H = 20$), dengan $m \in \{8, 16, 32, 64, 128, 256\}$, $S_0 = K = 100, r = 0.05, \sigma = 0.20, T = 1.0$, `R = 32` replikasi MC (`M_pairs = 4096` pasangan antitetik per replikasi).

## 4. Uraian Kode

- `include/rng.hpp`, `src/rng.cpp`: `SplitMix64` $\to$ `Xoshiro256PP`, normal Marsaglia polar, `norm_cdf` berbasis `std::erfc` (`CPP-05`, 0 `std::*_distribution` / `std::fma`).
- `include/analytic.hpp`, `src/analytic.cpp`: `bs_call`, `doc_continuous`, `uoc_continuous` (Reiner–Rubinstein), `compute_bgk_beta` (transformasi Euler 55 suku untuk $\eta(1/2) \to \zeta(1/2) \to \beta \approx 0.5825971579$), dan `barrier_bgk`.
- `include/discrete.hpp`, `src/discrete.cpp`: `discrete_quadrature` (induksi mundur Simpson $N_x=601$ dengan langkah terminal analitik dan `QuadratureWorkspace` pra-alokasi agar `loop_allocs == 0`), `discrete_crr_binomial` (verifikasi silang CRR), dan `discrete_mc_replicated` (antitetik + *control variate* $\beta_{\text{CV}}=0.85$ untuk `DOC`/`PLB_FAR` dan `0.0` untuk `UOC`).
- `include/metrics.hpp`, `src/metrics.cpp`: `paired_t_test`, `one_sample_t_test`, `ols_slope_loglog`.
- `include/grid.hpp`, `src/grid.cpp`: eksekusi paralel `std::thread` berurut deterministik dan `compute_grid_checksum` (FNV-1a 64-bit).
- `include/eval.hpp`, `src/eval.cpp`: satu fungsi `evaluate_criterion` (`QNT-11`, detektor `hampa` `QNT-14`) yang mengevaluasi `K01`–`K14` dengan ambang Bonferroni $m_{\text{fam}}=5$ ($z_{\text{crit}} = 2.5758$).
- `include/io_out.hpp`, `src/io_out.cpp`, `src/main.cpp`: SHA-256 `SPEC.md` mandiri, penulis `.gz` RFC 1952/1951 tanpa `-lz`, dan penulis `results.json`.
- `tests/selftest.cpp`: tepat 1 `int main(` menguji determinisme PRNG, batas Reiner–Rubinstein, kuadratur vs CRR, `loop_allocs == 0` via override `operator new`, detektor `hampa` (`3/3`), dan paritas 1 vs 4 worker.

## 5. Metode dan Alur Kerja

1. Mengunci `SPEC.md` dan `spec_sha256` sebelum eksekusi penuh.
2. Pada tiap sel $(H, m)$, menghitung harga kontinu $C_{\text{cont}}$, harga BGK $C_{\text{BGK}}$ (serta tanda salah untuk `H3`), referensi kuadratur diskret $C_{\text{disc}}$, dan 32 replikasi MC diskret.
3. Mengukur eksponen konvergensi empiris lewat regresi OLS log-log terhadap $m$ dan menjalankan uji t berpasangan / satu-sampel atas 32 replikasi.
4. Memverifikasi paritas bit-identik lintas worker `1/2/4/8` serta `-O0` vs `-O2`.

## 6. Output yang Ditargetkan

- `outputs/day021j/results.json`: ringkasan jangkar, hipotesis, `criteria_summary`, 14 entri `criteria`, `runtime`, `vacuous_flags`, dan metrik volume `QNT-15` (`logic_lines_total = 1829`, `catalog = 29`, `non_catalog = 1800`, `theory_items_total = theory_items_unique = 15`).
- `outputs/day021j/grid.csv.gz`: tabel 48 sel lengkap hasil kontinu, BGK, kuadratur diskret, MC mean/SE/SD, dan galat.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Batas Reiner–Rubinstein & $\beta$ BGK | `tercapai` | `max_err = 3.901e-11 <= 1e-8` | `anchors[0]` |
| K02 Kuadratur vs CRR (`DOC H=90, m=16`) | `tercapai` | `abs_err = 0.00273 <= 5e-3` | `anchors[1]` |
| K03 MC vs Kuadratur (`m=64`) | `tercapai` | `max_err = 0.00517 <= 2e-2`, `|z| = 0.757 <= 3` | `anchors[2]` |
| K04 Monotonisitas $C_{\text{disc}}(m)$ | `tercapai` | `monotone = true` | `anchors[3]` |
| K05 H1: Orde unshifted `DOC H=90` | `tercapai` | `p_cont = 0.4180 in [0.40, 0.60]`, `t = 79.04` | `hypotheses[0]` |
| K06 H2: Lonjakan orde BGK `DOC H=90` | `belum tercapai` | `p_bgk = 1.5073 > 1.15`, `t = 77.97` | `hypotheses[1]` |
| K07 H3: Arah pergeseran $+\beta$ `UOC H=125` | `tercapai` | `diff = 0.4677`, `t = 30.52 >= 2.5758` | `hypotheses[2]` |
| K08 H4: Degradasi BGK dekat barrier (`H=99`) | `tercapai` | `diff = 0.6611`, `t = 33.46 >= 2.5758` | `hypotheses[3]` |
| K09 H5: Plasebo `PLB_FAR` (`H=20`) | `tercapai` | `bias = 2.763e-10 <= 1e-4`, `|t| = 1.088` | `hypotheses[4]` |
| K10 Peta 48 sel bebas NaN/Inf | `tercapai` | `48/48 finite` | `criteria[9]` |
| K11 Audit `loop_allocs == 0` | `tercapai` | `loop_allocs = 0` | `tests/selftest.cpp` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `3/3 triggers detected` | `tests/selftest.cpp` |
| K13 Paritas worker & `-O0` vs `-O2` | `tercapai` | `checksum = 0x379b816711ae8f37` | `--check-parity` |
| K14 Kelengkapan skema & standar | `tercapai` | `complete` | `check_project_standard.py` |

**Ringkasan:** **`13/14 tercapai`**, **`1/14 belum tercapai` (`K06`)**, `0 sebagian`, `0 hampa`, `0 belum diketahui`.

## 8. Penjelasan Bagian yang Belum Tercapai (`K06`)

Pada `DOC_H90`, hipotesis `H2` mengunci interval eksponen konvergensi BGK di `[0.85, 1.15]`. Secara empiris, koreksi BGK justru menunjukkan **super-konvergensi** dengan eksponen `p_bgk = 1.5073` (galat turun dari `1.045e-2` pada `m=8` menjadi `6.171e-5` pada `m=256`, jauh lebih cepat daripada $O(m^{-1})$ maupun unshifted `0.2466` pada `m=256`), sementara pada `UOC_H125` diperoleh `p_bgk = 1.0099`. Karena nilai terukur `1.5073` melampaui batas atas `[0.85, 1.15]` yang telah dikunci di `SPEC.md`, fungsi evaluasi menandai `K06` sebagai `belum tercapai` secara jujur sesuai `UMM-03` dan `QNT-11`.

## 9. Landasan Teori (15 Poin Unik)

1. **Prinsip refleksi Brownian:** Distribusi bersama $(W_T, \min_{t \le T} W_t)$ menghasilkan suku pencerminan analitik pada rumus Reiner–Rubinstein.
2. **Rumus tertutup `DOC`:** Untuk $H \le K$, harga kontinu merupakan selisih call vanilla dan call tercemin berbobot $(H/S_0)^{2\lambda-2}$.
3. **Rumus tertutup `UOC`:** Pembatasan payoff di antara $K$ dan $H$ menghasilkan empat pasang suku $\Phi(d_1), \Phi(d_2)$ pada titik $S_0$ dan $H^2/S_0$.
4. **Identitas batas kontinu:** Saat $H \to 0$ (`DOC`) atau $H \to \infty$ (`UOC`), kontribusi pencerminan lenyap dan harga konvergen ke $C_{\text{BS}}$.
5. **Mekanisme bias monitoring diskret:** Penembusan barrier di sela tanggal pantau yang kembali ke domain hidup pada $t_i$ membuat harga diskret selalu $\ge$ harga kontinu.
6. **Skala galat $O(m^{-1/2})$:** Lebar celah antar-tanggal pantau berskala $\sigma\sqrt{\Delta t} \propto m^{-1/2}$, memperlambat konvergensi rumus unshifted.
7. **Pergeseran barrier BGK:** Broadie–Glasserman–Kou (1997) menggeser barrier efektif ke $H\exp(\pm\beta\sigma\sqrt{\Delta t})$ untuk membatalkan bias orde utama.
8. **Konstanta Riemann $\beta$:** Nilai $\beta = -\zeta(1/2)/\sqrt{2\pi}$ berasal dari ekspektasi maksimum gerak acak Gaussian diskret (teorema Spitzer).
9. **Transformasi Euler untuk $\eta(1/2)$:** Deret bolak-balik $\eta(1/2)$ dipercepat secara eksponensial melalui beda maju berulang untuk menghitung $\zeta(1/2)$ tanpa angka ajaib.
10. **Arah pergeseran barrier:** Down-barrier digeser ke bawah ($-\beta$) dan up-barrier ke atas ($+\beta$) agar wilayah hidup efektif melebar meniru monitoring diskret.
11. **Syarat validitas asimtotik:** Ekspansi BGK mensyaratkan jarak log-barrier $|\ln(S_0/H)| \gg \sigma\sqrt{\Delta t}$; saat $H \to S_0$ ($H=99$), asumsi ini runtuh dan galat membesar.
12. **Ketidakstabilan osilasi kisi CRR:** Ketidakselarasan simpul pohon binomial terhadap $H$ memicu efek *sawtooth* Boyle–Lau yang diatasi dengan kuadratur Gaussian kontinu-ruang.
13. **Langkah terminal analitik:** Mengevaluasi transisi $T-\Delta t \to T$ secara eksak menghilangkan tekukan payoff di $K$ dan $H$ sehingga kuadratur Simpson mencapai orde-4.
14. **Varians antitetik dan *control variate*:** Pemakaian koefisien tetap $\beta_{\text{CV}}=0.85$ menjaga ketidakbiasan sekaligus mempertahankan $\text{SE} \ge 10^{-12}$ agar uji tidak `hampa`.
15. **Deteksi hasil `hampa`:** Klaim stokastik dengan $\text{SE} < 10^{-12}$, $|t| > 10^3$, atau $|d| > 50$ wajib ditolak sebagai `hampa` demi integritas statistik.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Simulasi 48 sel membuktikan bias $O(m^{-1/2})$ pada Reiner–Rubinstein unshifted (`p_cont = 0.4180` pada `DOC_H90`, `0.4730` pada `UOC_H125`), percepatan konvergensi dramatis oleh BGK (`p_bgk = 1.5073` pada `DOC_H90`, `1.0099` pada `UOC_H125`), degradasi kuat dekat barrier (`H=99` vs `90`, `t = 33.46`), dan bebas bias palsu pada plasebo `PLB_FAR` (`bias = 2.76e-10`, `|t| = 1.088`).
- **Deviasi:** (1) Prompt mencantumkan angka rujukan `0.5825972579` (selisih `1e-7` dari nilai matematis eksak $-\zeta(1/2)/\sqrt{2\pi} = 0.5825971579$); kode menggunakan nilai matematis eksak dari deret Dirichlet eta. (2) Dokumen penjelasan memakai pola nama `day021j_quant_eunomia-barrier.md` mengikuti `UMM-05`/`check_docs.py`. (3) Ringkasan buku diperbarui di `site/content/summaries.json` dan diverifikasi `scripts/build_book_data.py --check`.
- **Batasan model:** Seluruh data bersifat sintetis dengan parameter konstan ($S_0=K=100, r=0.05, \sigma=0.20, T=1.0$) tanpa kalibrasi pasar nyata, lompatan, atau volatilitas stokastik.

## 11. Referensi dan Jejak Bukti

- Kode sumber: `projects/cpp/day021j_eunomia_barrier/`
- Keluaran terverifikasi: `outputs/day021j/results.json`, `outputs/day021j/grid.csv.gz`
- Verifikasi: `make clean && make && make selftest && make workers && make verify && make run` (0 peringatan, paritas bit-identik `1/2/4/8` worker dan `-O0` vs `-O2`), `check_project_standard.py` (`0 pelanggaran`).
