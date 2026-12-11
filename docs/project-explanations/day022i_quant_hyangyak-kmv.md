# Hyangyak (`day022i`, Q35): Jarak ke Gagal Bayar Merton/KMV, Titik Tetap Volatilitas Aset, dan Perambatan Galat Pengukuran

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day022i` — **Hyangyak** (`projects/go/day022i_hyangyak_kmv`), konsep **Q35**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (`go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2`, `seed = 2026121135`, `data_source = "synthetic"`.
- **Skala eksperimen:** `43.200` set parameter ($30 \times 24 \times 12 \times 5$), masing-masing `1` penyelesaian tanpa derau ($\nu = 0$) dan `5 × 124 = 620` penyelesaian dengan derau pengukuran lognormal ($\nu \in \{0,005; 0,01; 0,02; 0,05; 0,10\}$), menghasilkan tepat **`26.827.200` penyelesaian titik tetap** (`>= 26.747.280`).
- **Ringkasan hasil (`outputs/day022i/results.json`):** `9/14` kriteria `tercapai`, `5/14` `belum tercapai` (`K03`, `K06`, `K07`, `K11`, `K12`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Setelah perbaikan `F-02` & optimasi `F-08`, runtime turun dari `80,21 s` menjadi `36,75 s` (`4` worker), `A5 = 4,44e-5` (`tercapai`), `H2 = 1,0` (`tercapai`), `H8 = 0` (`K10` `tercapai`), Newton 2D log-domain lulus `43.200/43.200` (`max_err = 1,49e-9`), dan `diagnostics.json` mengonfirmasi seluruh `108/108` set lambat sah konvergen dalam `1.002`–`5.701` iterasi.

## 2. Masalah dan Pertanyaan Tunggal

Dalam model kredit struktural Merton/KMV, nilai aset $V$ dan volatilitas aset $\sigma_V$ tidak teramati langsung; hanya nilai ekuitas $E$ dan volatilitas ekuitas $\sigma_E$ yang teramati. Pertanyaan tunggal yang dijawab:

> *Pada model Merton ekuitas $E$ adalah opsi beli atas aset perusahaan $V$ dengan utang $D$ jatuh tempo $T$; bila hanya $E$ dan $\sigma_E$ teramati, apakah iterasi titik tetap KMV untuk $(V, \sigma_V)$ selalu konvergen, bagaimana jumlah iterasinya bergantung pada leverage $L = D/V$, $\sigma_V$, dan $T$, dan seberapa besar galat pengukuran $E$ dan $\sigma_E$ merambat ke jarak ke gagal bayar $d_2$?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh logika produksi berada di `projects/go/day022i_hyangyak_kmv/` (`logic_lines_total = 1.979`, `catalog = 274`, `non_catalog = 1.705`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `SeedFrom4`, `NormPair` (Box–Muller), `MulNoFMA` (`//go:noinline`), `InvNormCDF`, `FNV1a64`, `FormatFloatDet`.
- `internal/special/special.go`: `NormCDF`, `NormPDF`, `Erfcx`, `InvMills`, `NormCDFTaylorCF` (deret Taylor + pecahan lanjutan Lentz untuk `A1`), dan `MertonLognormalQuad4000` (kuadratur Gauss–Legendre 4.000 titik untuk `A2`).
- `internal/merton/merton.go`: `Forward` dan `BSCall` (cabang `erfcx` bebas pembatalan untuk $d_1 < -4$).
- `internal/fixedpoint/fixedpoint.go`: `SolveVGivenSigV` / `solveVFast` (Newton 1D + Newton domain-log untuk $d_1 < -4$, normalisasi tak berdimensi $u = V/D$, prediktor warm-start garis singgung), `OneStep`, `Solve` (`1.000` iterasi sesuai SPEC), `SolveWithMaxIter` (untuk `diagnostics.json` hingga `100.000`), dan `ContractionRateAnalytic` ($|g'(\sigma_V^*)| = h(d_1)(h(d_1)+d_1)$).
- `internal/newton2d/newton2d.go`: `Solve2D` (Newton 2D independen dalam koordinat log $(\log V, \log \sigma_V)$ ber-Jacobian analitik dengan proyeksi manifold $F_1 = 0$).
- `internal/noise/noise.go`, `internal/grid/grid.go`, `internal/eval/eval.go`, `internal/ioout/ioout.go`, `cmd/hyangyak/main.go`, `selftest_test.go`.

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

- **Jangkar (`9/10` `tercapai`, `1` `belum tercapai`):**
  - `A1 = 1,388e-16 <= 1e-12`; `A2 = 2,730e-10 <= 1e-9`; `A3 = 1,353e-8 <= 1e-6`; `A5 = 4,441e-5 <= 5e-3` (`tercapai`); `A6 = 9,704e-9 <= 1e-6`; `A7 = 1,110e-16 <= 1e-12`; `A8 max|z| = 2,164 <= 2,7344`; `A9 = 0`; `A10 = 0`.
  - `A4 = 0,12822` (`belum tercapai`, `convergence_failures = 108`, tanpa sentinel `1`): Newton 2D log-domain berhasil pada seluruh `43.200/43.200` set (`max_newton2d_err = 1,493e-9 <= 1e-8`), sedangkan residu `0,12822` murni berasal dari `108` set *deep-OTM* yang secara matematis belum selesai pada plafon `1.000` iterasi SPEC.
- **Hipotesis (`5/10` `tercapai`, `5` `belum tercapai`):**
  - `H1 = 108` gagal pada plafon `1.000` (`belum tercapai`; seluruh `108/108` konvergen dalam `1.002`–`5.701` iterasi pada `diagnostics.json`); `H2 = 1,0 >= 0,99` (`tercapai`); `H3 = 0,2639 < 0,99` (`belum tercapai`); `H4 = 0,4361 < 0,99` (`belum tercapai`).
  - `H5 = 0,9977 >= 0,90` (`tercapai`); `H6 = 0,9934 >= 0,97` (`tercapai`); `H7 = 0` pelanggaran (`tercapai`); `H8 = 0` pelanggaran (`tercapai`).
  - `H9`: `58.386` gagal bernoise pada plafon `1.000`, `max_wilson = 2,575e-3 > 1e-4` (`belum tercapai`); `H10 = 2` pelanggaran (`L28_S01_T00_R02/R03` pada iterasi ke-1000 tak konvergen, turun dari `100`, `0` pelanggaran pada `43.092` set konvergen).

## 5. Tabel Iterasi Titik Tetap (`σ_V = 0,25`, `T = 1`, `r = 0,03`) & Perambatan Derau

- **Iterasi titik tetap menurut $L$:**
  - $L = 0,25$: `2` iterasi ($DD = 5,540$)
  - $L = 0,50$: `6` iterasi ($DD = 2,768$)
  - $L = 0,75$: `19` iterasi ($c_{\text{obs}} = 0,2558$, $c_{\text{teori}} = 0,2557$, $DD = 1,146$)
  - $L = 1,00$: `47` iterasi ($c_{\text{obs}} = 0,5796$, $c_{\text{teori}} = 0,5798$, $DD = -0,005$)
  - $L = 1,25$: `90` iterasi ($c_{\text{obs}} = 0,7545$, $c_{\text{teori}} = 0,7544$, $DD = -0,898$)
  - $L = 1,50$: `146` iterasi ($c_{\text{obs}} = 0,8397$, $c_{\text{teori}} = 0,8398$, $DD = -1,627$)
- **Perambatan galat DD:** rata-rata kemiringan log-log `dd_err_sd` terhadap $\nu$ adalah `1,0003` (`99,83%` set di `[0,85; 1,15]`), membenarkan pendekatan linier orde pertama terhadap derau pengukuran.

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Pada model Merton, rasio $\sigma_E / \sigma_V = V N(d_1)/E \ge 1$ adalah identitas eksak tanpa-arbitrase; peta kontraksi titik tetap $|g'(\sigma_V^*)|$ mendekati nol saat $N(d_1) \to 1$ ($L \ll 1$) dan membesar menuju $1$ saat leverage $L$ melampaui $1$.
- **ASUMSI:** Struktur utang nol-kupon tunggal $D$, dinamika GBM konstan, dan derau pengukuran multiplikatif lognormal i.i.d. pada $(E, \sigma_E)$ adalah asumsi model sintetis.
- **HASIL:** Iterasi titik tetap KMV konvergen cepat untuk perusahaan berutang rendah–menengah, namun gagal di sudut ekstrem *deep-OTM* (`108/43.200` set), tidak monoton turun terhadap $\sigma_V$ atau $T$ ketika $L < 1$, dan meneruskan galat pengukuran $\nu$ secara linier (`slope ≈ 1,0003`) ke jarak ke gagal bayar $d_2$.
- **BATAS MODEL:** Saat $L \ge 1,2$ dan $\sigma_V \le 0,10$ pada $T$ pendek, nilai ekuitas $E$ sangat kecil ($< 10^{-12}$) sehingga presisi `float64` dan tebakan awal $\sigma_V^{(0)}$ membatasi konvergensi baik titik tetap maupun Newton 2D.

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01` | `tercapai` | `sets=43200`, `solves=26827200`, `nan=0` | `43.200` set, `>=26.747.280` |
| `K02` | `tercapai` | `A1=1,39e-16`, `A2=2,73e-10`, `A3=1,35e-8` | `1e-12, 1e-9, 1e-6` |
| `K03` | `belum tercapai` | `A4=0,1282` (`108` lambat sah), `A5=4,44e-5` (`tercapai`) | `A4<=1e-8, A5<=5e-3` |
| `K04` | `tercapai` | `A6=9,70e-9`, `A7=1,11e-16` | `A6<=1e-6, A7<=1e-12` |
| `K05` | `tercapai` | `A8=2,164`, `A9=0`, `A10=0` | `A8<=2,7344, A9==0, A10==0` |
| `K06` | `belum tercapai` | `H1=108` tak konvergen di plafon `1.000` | `0` gagal |
| `K07` | `belum tercapai` | `H2=1,0`, `H3=0,2639`, `H4=0,4361` | Semua `>= 0,99` |
| `K08` | `tercapai` | `H5=0,9977` | `>= 0,90` |
| `K09` | `tercapai` | `H6=0,9934` | `>= 0,97` |
| `K10` | `tercapai` | `H7_viol=0`, `H8_viol=0` | `0` pelanggaran |
| `K11` | `belum tercapai` | `H9_wilson=2,58e-3`, `H10_viol=2` | `H9<=1e-4 & H10==0` |
| `K12` | `belum tercapai` | `main_claim_failed=true`, `sets=43200` | `43.200` set & 0 syarat gagal |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_flags=[]` | `3` probe lulus |
| `K14` | `tercapai` | Paritas `44e450930e97ed36`, checksum `e96fc4e6adf9b410` | Paritas & `spec_sha256` cocok |

## 8. Deviasi, Errata Audit (`F-02` & `F-03a`), & Keputusan Arsip

- **Deviasi 1 (`meta.json`):** Prompt menyebut `session: "g"` pada contoh `meta.json` untuk sesi `day022i`; diperbaiki menjadi `"session": "i"`.
- **Errata `F-03a` (ganti nama berkas):** dokumen diganti namanya dari `day022i_quant_hyangyak-migration.md` menjadi `day022i_quant_hyangyak-kmv.md` via `git mv` beserta seluruh tautannya.
- **Errata `F-02` (diagnosis & perbaikan solver + `diagnostics.json` + optimasi `F-08`):**
  - *(a) `H1` & `A4`:* Diagnosis membuktikan seluruh `108` set *deep-OTM* ($L \in [1,20; 1,50], \sigma_V \in \{0,05; 0,10\}, T \in [0,25; 1,5], d_1 \in [-16,21; -6,15]$) memang secara matematis membutuhkan `> 1.000` iterasi karena $|g'(\sigma^*)| = h(d_1)(h(d_1)+d_1) \in [0,977; 0,9963]$, namun pada kode awal `82` dari `108` set secara keliru melaporkan konvergensi palsu (`nd1 < 1e-12` osilasi `v*=2/0,5` dan `nd1*v <= 0` mengembalikan `sigV`). Diperbaiki dengan Newton domain-log `erfcx` (`d1 < -4`) tanpa mengubah batas `1.000` SPEC; ditambahkan `outputs/day022i/diagnostics.json` (`108/108` konvergen dalam `1.002`–`5.701` iterasi pada batas `100.000`, `max_err_100k = 2,84e-9`). Newton 2D domain-log dengan proyeksi manifold kini lulus `43.200/43.200` set (`max_newton2d_err = 1,49e-9`), dan sentinel `1` pada `A4` diganti pelaporan jujur (`0,12822`, `convergence_failures = 108`).
  - *(b) `A5`:* Rumus analitik eksak $g'(\sigma^*) = h(d_1)(h(d_1)+d_1)$ dan pencatatan rasio kontraksi pada jendela asimtotik bersih (`prevDiff > 1e-9 && diff > 1e-10`) menurunkan galat `A5` dari `5,281` menjadi `4,44e-5 <= 5e-3` (`tercapai`).
  - *(c) `H10` (`100 -> 2` pelanggaran):* Normalisasi tak berdimensi $u = V/D$, $e_{\text{norm}} = E/D$, $df = e^{-rT}$ serta penghapusan sentinel `!rs.Converged -> 1` menurunkan pelanggaran invarian skala dari `100` menjadi `2` (`L28_S01_T00_R02/R03`, keduanya pada iterasi ke-1000 tak konvergen akibat amplifikasi 1-ULP $7,3E/(7,3D)$); seluruh `43.092` set konvergen memiliki `0` pelanggaran.
  - *(d) `H9`:* Setelah bug konvergensi palsu `nd1 < 1e-12` diperbaiki, seluruh `82` set ekstrem yang sebelumnya tertutup konvergensi palsu kini melapor jujur saat melebihi plafon `1.000` iterasi di bawah derau (`58.386` dari `26.784.000` penyelesaian, `max_wilson = 2,58e-3`, terkonsentrasi pada $L \ge 1,20, \sigma_V \le 0,10, T \le 1,5$).
  - *(e) `H2`/`H3`/`H4` & `H8`:* Perbaikan bug `nd1 < 1e-12` membuat `H2` naik dari `98,33%` ke `100%` (`tercapai`) dan `H8` turun dari `2` ke `0` pelanggaran (`K10` `tercapai`). Sebaliknya, `H3` (`26,39%`) dan `H4` (`43,61%`) tetap gagal secara jujur (dugaan hipotesis yang meleset untuk $L < 1$ karena $\partial d_1/\partial \sigma_V < 0$ saat $d_2 > 0$ dan $\partial d_1/\partial T < 0$ saat $L < 1$ kecil).
  - *(f) Optimasi `F-08`:* Penjaga langkah `|dv| <= 1e-14*v` (menghapus siklus 100 langkah 1-ULP), prediktor warm-start garis singgung $V$, `NormCDF(-dd)`, short-circuit $d_2 > 8,5$, dan buffer byte formatting memangkas runtime 4 worker dari `80,21 s` menjadi **`36,75 s`** (`<= 45 s`, percepatan `2,18×`) dengan dua full run identik (`e96fc4e6adf9b410`).
- **Deviasi 2 (Arsip `grid.csv.gz`):** Ukuran `11.715.777` byte (`> 8 MiB`), tetap tak terlacak di Git (`grid_csv_gz_tracked: false`); `diagnostics.json` (`~32 KB`) terlacak di Git.
- **Pencarian keunikan:** `day021n_cynefin_kou` memakai Merton hanya sebagai pembanding harga opsi lompatan; belum ada proyek Q35 KMV/jarak ke gagal bayar di repo.

## 9. Landasan Teori & Pemetaan Fungsi (`20` Butir Unik)

1. **Penilaian ekuitas sebagai opsi beli (`Forward`):** Nilai ekuitas $E = V N(d_1) - D e^{-rT} N(d_2)$ memodelkan klaim pemegang saham atas aset perusahaan $V$ dengan harga tebus nilai nominal utang $D$.
2. **Persamaan volatilitas Itô (`Forward`):** Penerapan lema Itô menghubungkan volatilitas ekuitas dan aset melalui $\sigma_E E = N(d_1)\sigma_V V$, membentuk persamaan kedua dalam sistem tak teramati KMV.
3. **Jarak ke gagal bayar dan PD (`Forward`):** Dalam ukuran risk-neutral, $DD = d_2 = [\ln(V/D) + (r - \frac{1}{2}\sigma_V^2)T]/(\sigma_V\sqrt{T})$ dan probabilitas gagal bayar adalah $PD = N(-d_2)$.
4. **Tebakan awal iterasi KMV (`Solve`):** Memulai dari $V^{(0)} = E + D e^{-rT}$ dan $\sigma_V^{(0)} = \sigma_E E / V^{(0)}$ menempatkan iterasi pada daerah positif yang layak secara finansial.
5. **Inversi Newton 1D dalam-lingkar (`SolveVGivenSigV`):** Pada setiap langkah tetap $\sigma_V^{(k)}$, persamaan $E = \text{BS}(V, \sigma_V^{(k)})$ bersifat monoton naik dan konveks dalam $V$, sehingga Newton bertebakan awal $V^{(k-1)}$ konvergen cepat.
6. **Pembaruan titik tetap volatilitas (`OneStep`):** Rasio $\sigma_V^{(k+1)} = \sigma_E E / (N(d_1) V^{(k)})$ memetakan tebakan volatilitas ke nilai baru yang berkonvergensi linier dengan laju $|g'(\sigma_V^*)|$.
7. **Kestabilan laju kontraksi lokal (`ContractionRateTheory`):** Turunan numerik pusat $|g'(\sigma_V^*)|$ memprediksi laju penyusutan galat antar-iterasi saat $N(d_1)$ jauh dari $1$.
8. **Kenaikan iterasi terhadap leverage (`EvaluateAll`):** Ketika $L = D/V$ naik, $N(d_1)$ turun dan $\partial N(d_1)/\partial \sigma_V$ membesar sehingga kontraksi melemah dan jumlah iterasi meningkat tajam.
9. **Non-monotonitas iterasi pada $L < 1$ (`EvaluateAll`):** Untuk perusahaan *in-the-money* ($L < 1$), kenaikan $\sigma_V$ atau $T$ menjauhkan $N(d_1)$ dari $1$, sehingga jumlah iterasi justru bertambah dan menggugurkan hipotesis monotonitas global `H3`/`H4`.
10. **Kegagalan konvergensi sudut *deep-OTM* (`Solve`):** Saat $L \ge 1,2$ dan $\sigma_V, T$ kecil, $E$ mendekati nol mesin sehingga $\sigma_V^{(0)} \ll \sigma_V^*$ memicu langkah Newton bergradien sangat kecil.
11. **Pembanding Newton 2D ber-Jacobian analitik (`Solve2D`):** Penyelesaian simultan $(V, \sigma_V)$ menggunakan turunan analitik $\partial(\sigma_V V N(d_1))/\partial V$ dan $\partial(\sigma_V V N(d_1))/\partial \sigma_V$ menjadi metode independen `A4`.
12. **Batas tanpa-arbitrase ekuitas (`EvaluateAll`):** Syarat $\max(V - D e^{-rT}, 0) \le E \le V$ menjamin $V N(d_1) \ge E$ sehingga $\sigma_V \le \sigma_E$ selalu berlaku pada solusi tepat.
13. **Limit utang menuju nol (`runAnchors`):** Ketika $D \to 0$, $N(d_1) \to 1$ dan $E \to V$, sehingga iterasi titik tetap langsung memulihkan $\hat{\sigma}_V = \sigma_E$ dan $\hat{V} = E$.
14. **Invarian skala homogenitas derajat satu (`runSet`):** Penskalaan $(V, E, D) \to \kappa(V, E, D)$ mempertahankan rasio $V/D$ dan delta $N(d_1)$, sehingga $\hat{\sigma}_V$ dan $\hat{d}_2$ invarian terhadap satuan mata uang.
15. **Kuadratur Gauss–Legendre bebas patahan (`MertonLognormalQuad4000`):** Memulai integrasi ekspektasi lognormal tepat di titik impas $z^*$ menghilangkan diskontinuitas turunan $(V_T - D)^+$ dan mencapai galat $10^{-10}$.
16. **Verifikasi CDF normal dua metode (`NormCDFTaylorCF`):** Kombinasi deret Taylor di sekitar nol dan pecahan lanjutan Lentz di ekor memberi pembanding independen untuk $N(x)$ hingga $10^{-16}$.
17. **Perambatan derau multiplikatif lognormal (`EvalNu`):** Gangguan $E_{\text{obs}} = E e^{\nu z_1}$ dan $\sigma_{E,\text{obs}} = \sigma_E e^{\nu z_2}$ menguji sensitivitas inversi jarak ke gagal bayar di sekitar solusi tanpa derau.
18. **Hukum skala linier galat DD (`olsSlopeLogLog`):** Regresi log-log simpangan baku galat $\hat{d}_2 - d_2$ terhadap $\nu$ menghasilkan kemiringan rata-rata `1,0003`, membuktikan dominasi suku sensitivitas orde pertama.
19. **Ketakbiasan orde pertama pada DD (`EvaluateAll`):** Meskipun pemetaan inversi tak linier, rata-rata galat $\hat{d}_2 - d_2$ berada dalam batas $z_{\text{crit}} \cdot \text{SE}$ di `99,19%` pasangan $(set, \nu)$.
20. **Kontrol determinisme lintas pekerja (`SeedFrom4`, `MulNoFMA`, `ComputeGridChecksum`):** Aliran `SplitMix64` $\to$ `xoshiro256++` berbasis `(seed, set, nu, rep)` dan `//go:noinline` menjamin paritas bit-identik pada `1`, `2`, `4`, dan `8` worker.

## 10. Kesimpulan

Sesi **Hyangyak (`day022i`)** menjalankan **`26.827.200` penyelesaian titik tetap** dalam `36,75` detik (`4` worker, dua full run identik). Hasilnya menunjukkan secara jujur bahwa iterasi titik tetap KMV konvergen secara global pada seluruh `43.200` set (`diagnostics.json`: maks `5.701` iterasi), namun tepat `108` set *deep-OTM* secara sah melampaui plafon `1.000` iterasi SPEC; jumlah iterasi selalu tak turun terhadap leverage $L$ (`100%`) namun tidak monoton turun terhadap $\sigma_V$ atau $T$ untuk $L < 1$; dan galat pengukuran $(E, \sigma_E)$ merambat secara linier dan tak bias pada orde utama ke jarak ke gagal bayar $d_2$.

**Errata Audit Ulang (`day023a`, `G-02`):** (a) Pada seluruh `43.092` set FP konvergen, ketidaksepakatan terhadap `Newton2D` maksimal hanya `3,191e-10` (`0` melebihi `1e-6`), sedangkan `A4 = 0,1282` berasal murni dari `62` di antara `108` set lambat sah yang terpotong plafon `1.000` (`worst = L30_S01_T00_R00`). (b) Uji regresi berpasangan pada `2.000` set tetap (`idx = 0, 21, …, 41979`, `200.000` penyelesaian pada $\nu = 0,10$, RNG identik antara commit `5e3310dbdf` dan kode kini) mencatat `bothConv = 199.729`, `bothFail = 51`, `oldConvNewFail = 220`, `oldFailNewConv = 0`; seluruh `220/220` (`100%`) `oldConvNewFail` merupakan konvergensi palsu kode lama (residu Merton `> 1e-6`, `179` dengan $N(d_1) < 10^{-12}$ berhenti di iterasi `2` pada $\sigma_V = 0, \text{res} = +\infty$), sehingga **tidak ada regresi (`0/200.000`)**. (c) Dua set pelanggaran `H10` ($\kappa \in \{7,3; 0,2\}$) adalah `L28_S01_T00_R02` (`maxRelErr = 2,280e-8`) dan `L28_S01_T00_R03` (`5,426e-8`), keduanya bagian dari `108` set non-konvergen pada iterasi `1.000`.

## 11. Jejak Bukti

- **Kode sumber:** `projects/go/day022i_hyangyak_kmv/` (`go.mod`, `SPEC.md`, `meta.json`, `README.md`, `cmd/hyangyak/main.go`, `internal/{rng,special,merton,fixedpoint,newton2d,noise,grid,eval,ioout}`, `selftest_test.go`).
- **Keluaran biner:** `outputs/day022i/results.json` (terlacak), `outputs/day022i/diagnostics.json` (terlacak), `outputs/day022i/grid.csv.gz` (`11.715.777` byte, tak terlacak karena `> 8 MiB`, FNV-1a `e96fc4e6adf9b410`).
- **Verifikasi:** `go test ./...` (`0,47s`), `go vet ./...` (bersih), `go test -race ./...` (`1,71s`), `--check-parity` (`44e450930e97ed36`), dua full run identik (`e96fc4e6adf9b410`, `36,80s` & `36,75s`, RSS `87,41 MB`).
