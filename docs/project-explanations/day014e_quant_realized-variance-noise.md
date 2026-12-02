# Day 014e — Estimasi Varians Terintegrasi di Bawah Derau Mikrostruktur (Go Murni)

- **Kode sesi**: `day014e` (`quant`, sesi ke-97 repo, `go` ≥ 1.22, stdlib saja, tanpa cgo, tanpa dependensi eksternal)
- **Direktori proyek**: [projects/go/day014e_realized_variance_noise/](../../projects/go/day014e_realized_variance_noise/)
- **Spesifikasi terkunci**: [SPEC.md](../../projects/go/day014e_realized_variance_noise/SPEC.md) (`sha256 = 73056fb11418678d0958d417933790e1bc9359623e3ed7abbea85e1fa8a68843`)
- **Artefak keluaran**: [outputs/day014e/results.json](../../outputs/day014e/results.json), [outputs/day014e/grid_results.csv](../../outputs/day014e/grid_results.csv), [outputs/day014e/rv_gallery.html](../../outputs/day014e/rv_gallery.html) (`14` grafik SVG)

---

## 1. Ringkasan Eksekutif

- **FAKTA**: Proyek Go murni `day014e_realized_variance_noise` memodelkan estimasi *Integrated Variance* ($IV = \sigma^2 T = 4{,}0 \times 10^{-4}$) di bawah derau mikrostruktur melalui 7 estimator kuadratik (`RV`, `RV_sparse`, `TSRV`, `MSRV`, `PA`, `RK_Parzen`, `RK_TH`), 2 estimator tahan lompatan (`BV`, `TRV`), uji lompatan BNS (mentah & *pre-averaged*), serta 2 estimator varians derau ($\hat{\omega}^2_{\text{Oomen}}, \hat{\omega}^2_{\text{RV}}$). Sifat sampel-hingga eksak seluruh estimator kuadratik dihitung lewat aljabar matriks berpita (*banded*) $O(n \cdot b)$ tanpa matriks padat.
- **HASIL PERINTAH**: Dua eksekusi penuh pada `darwin/arm64` (`go1.27.4`, `seed = 20261203`, `n_sentinel = 200.000`, `n_grid = 5.000`) selesai dalam **`126,143 s`** (`workers = 8`) dan **`205,232 s`** (`workers = 4`) dengan *checksum* deterministik **`0x437d407923ab4576`** dan `grid_results.csv` (`353 KB`, `2.160` baris) yang **100% bit-identik**. Dari 14 kriteria a priori: **`13 tercapai`**, **`1 belum tercapai`** (`C10`, karena hipotesis `H2` terfalsifikasi oleh data empiris), **`0 hampa`**.
- **HIPOTESIS**: **H1** terkonfirmasi (`RV` bias `+200,1%`, `TSRV` `-0,13%`, `PA` `-4,69%`), **H3** terkonfirmasi (uji BNS mentah *over-reject* `8,60% ± 0,40%` pada $\xi = 0{,}5$ tanpa lompatan), kontrol negatif plasebo tidak signifikan ($t = -0{,}59$), sedangkan **H2** gagal (`TSRV` sedikit mengungguli `RK_Parzen` pada $n = 4{,}680$, sementara `RK_Parzen` sedikit mengungguli `TSRV` pada $n = 78$).
- **BATAS MODEL**: Seluruh data bersifat sintetis; asumsi grid waktu seragam $\Delta = T/n$ dan ketiadaan *rounding* asimetris atau *asynchronous trading* membatasi generalisasi langsung ke data transaksi nyata.

---

## 2. Masalah & Konteks

Pada frekuensi ultra-tinggi ($n = 23{,}400 \approx$ 1 detik/hari), *Realized Variance* standar ($RV_n$) meledak sebesar $2n\omega^2$ akibat *bid-ask bounce* dan derau mikrostruktur. Berbagai estimator (*Sparse RV*, *TSRV*, *MSRV*, *Pre-Averaging*, *Realized Kernel*) menukar bias derau terhadap varians sampel-hingga. Karena seluruhnya merupakan bentuk kuadrat $Q = r^T A r$ atas vektor return Gaussian $r$ berkovarians tridiagonal $\Sigma$, kita dapat menghitung **RMSE sampel-hingga eksak** $\sqrt{\mathrm{bias}^2 + \mathrm{var}}$ secara analitik-numerik eksak tanpa Monte Carlo, mengoptimalkan *tuning parameter* tiap estimator, lalu menguji ketahanannya di bawah salah-spesifikasi derau.

**Cek Duplikasi & Pembeda**: Pencarian di `docs/`, `ROADMAP.md`, `projects/go/`, dan `projects/rust/` mengonfirmasi tidak ada proyek estimasi RV di bawah derau mikrostruktur (`day002b` membahas kovarians portofolio; `day005i` memodelkan peramalan HAR-RV dari RV bebas derau).

---

## 3. Arsitektur & Alur Implementasi

Proyek dibangun sebagai modul Go stdlib murni (`go 1.22`, tanpa `require`, tanpa cgo):
- `internal/rng`, `internal/special`, `internal/linalg`, `internal/covar`, `internal/exact`: inti numerik eksak $O(n \cdot b)$ dan optimisasi *golden-section* diskret.
- `internal/estimators`, `internal/jump`, `internal/mc`, `internal/grid`, `internal/stats`: evaluator jalur $O(n)$ dan simulasi paralel deterministik (`BlockSize = 1024`).
- `internal/svg`, `internal/jsonout`, `cmd/run`, `cmd/selftest`, `selftest_test.go` (tepat `1` tes `TestSelftest`).

---

## 4. Anchor Eksak (A1–A7) & Hasil Verifikasi

| Anchor | Deskripsi | Terukur | Ambang |
|---|---|---|---|
| **A1** (`C01`) | Rumus tertutup RV vs `tr(IΣ)` & `2tr(Σ²)` | `7,340e-14` | `<= 1e-12` |
| **A2** (`C02`) | 20 uji mean/var eksak vs MC (`200k`, Bonferroni $\alpha=0{,}01$) | `max\|z\| = 2,223` | `<= 3,4808` |
| **A3** (`C03`) | Bias eksak TSRV & MSRV | `1,369e-14` | `<= 1e-12` |
| **A4** (`C04`) | Identitas batas $\omega=0$ & $\sigma=0$ | `7,645e-15` | `<= 1e-12` |
| **A5** (`C05`) | Konsistensi subsampel $K=1$ & $k_n=1$ | `1,220e-15` | `<= 1e-12` |
| **A6** (`C06`) | Kuadratur $\psi_1 = 1$, $\psi_2 = 1/12$ | `5,551e-16` | `<= 1e-12` |
| **A7** (`C07`) | *Signature plot* eksak & MC (`200k`) | `1,60e-14`, `max\|z\| = 1,313` | `<= 1e-12` & `<= 3,481` |

---

## 5. Bagian Unik: Peta Estimator-Optimal Eksak & Uji Salah-Spesifikasi

- **Kecocokan peringkat (`C08`)**: Pada seluruh `30` sel $(n, \xi)$ model dasar `iid`, pemenang RMSE eksak cocok **30/30 (`0/30` ketidakcocokan, 100%)** dengan pemenang RMSE Monte Carlo. Pada $\xi = 0$ dan $\xi = 0{,}1$ ($n \le 4{,}680$), `RV` menang; pada $\xi = 0{,}5$, `RK_Parzen` mendominasi; pada $\xi \ge 1{,}0$ ($n = 23{,}400$), `RK_TH` dan `PA` bergantian menjadi pemenang.
- **Uji salah-spesifikasi (`C09`)** pada $n = 1{,}170$, $\xi \in \{0{,}5, 1{,}0, 2{,}0\}$:
  - `hetero`: meleset sangat kecil (`1,0%`–`1,8%`), **`0/3`** pergeseran pemenang.
  - `tick` ($\delta = 5 \times 10^{-4}$): meleset hingga `24,3%` pada $\xi = 0{,}5$, **`1/3`** pergeseran pemenang (`RK_Parzen` $\to$ `RK_TH`).
  - `ar1` ($\rho = 0{,}5$): meleset hingga **`342,5%`** (`max_rmse_rel_miss = 3,425`) pada $\xi = 2{,}0$, **`3/3`** pergeseran pemenang (`PA`/`RK` $\to$ `RV_sparse`).
  - Kedua *falsifier* terpicu tepat pada salah-spesifikasi non-i.i.d. (`4/9` pergeseran pemenang).

---

## 6. Grid Monte Carlo, Uji Hipotesis (H1–H3) & Kontrol Negatif

- **Grid penuh**: `240` sel (`5 × 6 × 2 × 4`) × `9` estimator = **`2.160` baris** pada `R = 5.000` (disesuaikan dari `20.000` agar durasi penuh $\le 10$ menit; `R = 200.000` tetap dipakai pada seluruh sel sentinel A2 dan A7).
- **H1**: Pada $\xi = 1{,}0, n = 1{,}170$, bias relatif `RV = +200,14%` (`> 100%`), `TSRV = -0,13%` (`< 5%`), `PA = -4,69%` (`< 5%`) $\implies$ **terkonfirmasi**.
- **H2**: Pada $\xi = 1{,}0$: di $n = 4{,}680$, `RK_Parzen RMSE = 2,025e-5` vs `TSRV = 2,003e-5` (TSRV lebih baik); di $n = 78$, `RK_Parzen = 1,564e-4` vs `TSRV = 1,568e-4` $\implies$ **gagal/terfalsifikasi**, dilaporkan apa adanya (`C10 = belum tercapai`).
- **H3**: Pada $\xi = 0{,}5, n = 1{,}170$ tanpa lompatan, uji BNS mentah menolak `8,60%` (`SE = 0,40%`, $> 5\% + 3\,\mathrm{SE}$) $\implies$ **terkonfirmasi**.
- **Kontrol Negatif Plasebo**: Permutasi tanda acak simetris CRN antara `TSRV` dan `PA` menghasilkan `mean_diff = -3,32e-7`, `t = -0,59` (`|t| <= 2,5`) $\implies$ tidak signifikan.

---

## 7. Ringkasan 14 Kriteria A Priori & Status Evaluasi

| ID | Status | Terukur | Ambang |
|---|---|---|---|
| `C01` A1 tertutup vs *trace* | `tercapai` | `7,340e-14` | `<= 1e-12` |
| `C02` A2 20 uji MC Bonferroni | `tercapai` | `max\|z\| = 2,223` | `<= 3,4808` |
| `C03` A3 bias eksak TSRV/MSRV | `tercapai` | `1,369e-14` | `<= 1e-12` |
| `C04` A4 identitas batas | `tercapai` | `7,645e-15` | `<= 1e-12` |
| `C05` A5 subsampel $K=1, k_n=1$ | `tercapai` | `1,220e-15` | `<= 1e-12` |
| `C06` A6 kuadratur $\psi_1, \psi_2$ | `tercapai` | `5,551e-16` | `<= 1e-12` |
| `C07` A7 *signature plot* | `tercapai` | `1,60e-14`, `max\|z\| = 1,313` | `<= 1e-12` & `<= 3,481` |
| `C08` Peta pemenang & 30 peringkat | `tercapai` | `0/30` ketidakcocokan | `<= 10%` |
| `C09` Uji salah-spesifikasi | `tercapai` | `4/9` pergeseran pemenang | terlapor jujur |
| `C10` Hipotesis H1–H3 & plasebo | `belum tercapai` | `H1=true H2=false H3=true pl_t=-0,59` | semua `true` |
| `C11` Determinisme & paritas | `tercapai` | `0x437d407923ab4576` | bit-identik |
| `C12` *Finite* & varians > lantai SE | `tercapai` | `finite=true var=true` | `true & true` |
| `C13` Konsistensi skema & `tests=1` | `tercapai` | `2160` baris, `tests=1` | `2160` baris |
| `C14` Dokumen $\ge 25$ poin teori | `tercapai` | `check_docs=0` | `0` pelanggaran |

---

## 8. Determinisme, Invariansi Worker & Penanganan Go FMA

- **Go FMA**: Perkalian pada akumulator inti dibungkus eksplisit `float64(x*y) + z` di [banded.go](../../projects/go/day014e_realized_variance_noise/internal/linalg/banded.go), [estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), dan [mc.go](../../projects/go/day014e_realized_variance_noise/internal/mc/mc.go) untuk mencegah fusi FMA otomatis pada `arm64` (catatan batas: verifikasi lintas arsitektur dijalankan pada `darwin/arm64`; `amd64` tidak tersedia secara lokal).
- **Paritas *worker***: `workers ∈ {1, 2, 4, 8}` pada mode `--small` menghasilkan `0xc42f7a78c9519d94` identik; dua *full run* (`workers = 8` `126,143 s` vs `workers = 4` `205,232 s`) menghasilkan `0x437d407923ab4576` dan `grid_results.csv` **100% bit-identik**.

---

## 9. Dasar Teori & Formulasi Matematis

Berikut 25 butir landasan teori yang merujuk langsung berkas dan fungsi Go nyata:

1. **Proses Harga Efisien & Integrated Variance** ([mc.go](../../projects/go/day014e_realized_variance_noise/internal/mc/mc.go), `SimulatePath`): $dX_t = \sigma(t)\,dW_t + dJ_t$ dengan $IV = \int_0^T \sigma(t)^2\,dt = \sigma^2 T$.
2. **Model Pengamatan Mikrostruktur Aditif** ([mc.go](../../projects/go/day014e_realized_variance_noise/internal/mc/mc.go), `SimulatePath`): $Y_i = X_{t_i} + \varepsilon_i$ dengan $\mathrm{Var}(\varepsilon_i) = \omega^2$.
3. **Kovarians Return Tridiagonal $\Sigma$** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `TridiagSigma`): $\Sigma_{ii} = \sigma^2\Delta + 2\omega^2$ dan $\Sigma_{i, i\pm 1} = -\omega^2$ untuk derau i.i.d.
4. **Bentuk Kuadrat Gaussian** ([banded.go](../../projects/go/day014e_realized_variance_noise/internal/linalg/banded.go), `TraceASigma`): untuk $Q = r^T A r$, $\mathbb{E}[Q] = \mathrm{tr}(A\Sigma)$ dalam kompleksitas $O(n)$.
5. **Varians Bentuk Kuadrat Berpita** ([banded.go](../../projects/go/day014e_realized_variance_noise/internal/linalg/banded.go), `VarQuadratic`): $\mathrm{Var}(Q) = 2\,\mathrm{tr}(A\Sigma A\Sigma)$ dihitung dalam $O(n \cdot b)$ tanpa alokasi matriks padat.
6. **Rumus Tertutup RV (A1)** ([exact.go](../../projects/go/day014e_realized_variance_noise/internal/exact/exact.go), `A1ClosedForm`): $\mathbb{E}[RV_n] = \sigma^2 T + 2n\omega^2$ dan $\mathrm{Var}(RV_n) = 2n(\sigma^2\Delta + 2\omega^2)^2 + 4(n-1)\omega^4$.
7. **Ledakan Bias Frekuensi Ultra-Tinggi** ([estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), `EvalRV`): rasio *noise-to-signal* $\xi = \omega/(\sigma\sqrt{\Delta})$ menyebabkan bias relatif $RV_n$ sebesar $2\xi^2$.
8. **Sparse RV Subsampling** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `BuildSparseRV`): mengorbankan $(1 - 1/S)$ data agar suku bias turun dari $2n\omega^2$ menjadi $2(n/S)\omega^2$.
9. **TSRV Zhang–Mykland–Aït-Sahalia** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `BuildTSRV`): mengombinasikan $RV^{(K\text{-avg})}$ dan $-\frac{\bar{n}_K}{n} RV_n$ dengan koreksi sampel-hingga $c_{\text{TSRV}} = \frac{(n-K+1)(K-1)}{nK}$.
10. **Ketakbiasan Eksak TSRV** ([exact.go](../../projects/go/day014e_realized_variance_noise/internal/exact/exact.go), `EvalQuadraticExact`): pembagi $c_{\text{TSRV}}$ menjamin $\mathbb{E}[\widehat{IV}^{\text{TSRV}}] = \sigma^2 T$ untuk semua $K \ge 2$ dan $\omega \ge 0$.
11. **MSRV Multi-Skala Zhang (2006)** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `MSRVWeights`): memproyeksikan bobot asimtotik ke kendala sampel-hingga $\sum \alpha_k \frac{n-k+1}{n} = 1$ dan $\sum \alpha_k \frac{n-k+1}{k} = 0$.
12. **Fungsi Bobot Pre-Averaging** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `PreAvgWeight`): $g(x) = \min(x, 1-x)$ menghasilkan $\psi_1 = \int_0^1 (g'(x))^2 dx = 1$ dan $\psi_2 = \int_0^1 g(x)^2 dx = 1/12$.
13. **Evaluator Pre-Averaging $O(n)$** ([estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), `EvalPreAveraging`, `FillPrefixY`): memanfaatkan bentuk tenda $g(x)$ dan *prefix sum* $Y$ agar $\bar{Y}_i$ dihitung dalam $O(1)$ per titik.
14. **Koreksi Bias Pre-Averaging** ([estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), `EvalPreAveraging`): penskalaan $\frac{n}{k_n(n-k_n+1)\psi_2^{(k_n)}}$ dan pengurangan $\frac{\psi_1^{(k_n)}}{2k_n^2\psi_2^{(k_n)}} RV_n$.
15. **Kernel Parzen Flat-Top** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `ParzenKernel`): kernel kubik $C^2$ dengan $k(0) = 1$ pada lag $h = 1$ untuk membatalkan autokovarians lag-1.
16. **Kernel Tukey–Hanning ($TH_2$)** ([covar.go](../../projects/go/day014e_realized_variance_noise/internal/covar/covar.go), `TukeyHanningKernel`): $k(x) = \sin^2(\frac{\pi}{2}(1-x)^2)$ dengan sifat spektral positif.
17. **Estimator Varians Derau Oomen** ([estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), `NoiseEstimators`): $\hat{\omega}^2_{\text{Oomen}} = -\gamma_1/(n-1)$ tak bias untuk derau i.i.d.
18. **Bipower Variation (BV)** ([jump.go](../../projects/go/day014e_realized_variance_noise/internal/jump/jump.go), `BipowerVariation`): $\frac{\pi}{2}\frac{n}{n-1}\sum |r_i||r_{i-1}|$ tahan terhadap lonjakan terisolasi.
19. **Threshold Realized Variance (TRV)** ([jump.go](../../projects/go/day014e_realized_variance_noise/internal/jump/jump.go), `ThresholdRV`): membuang return $|r_i| > 3{,}5\sqrt{BV}\Delta^{0{,}49}$ untuk memisahkan komponen kontinu.
20. **Uji Lompatan BNS & Distorsi Derau** ([jump.go](../../projects/go/day014e_realized_variance_noise/internal/jump/jump.go), `BNSJumpTestRaw`, `BNSJumpTestPreAveraged`): autokovarians negatif derau mendistorsi $BV/RV$ pada data mentah, sedangkan *pre-averaging* memulihkan ukuran nominal.
21. **Optimisasi Parameter Golden-Section** ([special.go](../../projects/go/day014e_realized_variance_noise/internal/special/special.go), `GoldenSectionInt`): meminimalkan $\mathrm{RMSE}_{\text{eksak}}$ pada ruang parameter diskret.
22. **Salah-Spesifikasi Derau AR(1)** ([mc.go](../../projects/go/day014e_realized_variance_noise/internal/mc/mc.go), `SimulatePath`): autokorelasi derau $\rho = 0{,}5$ melanggar struktur tridiagonal $\Sigma$ sehingga $k(0)=1$ pada kernel dan $\gamma_1$ pada PA meleset hingga $342\%$.
23. **Koreksi Multiplisitas Bonferroni** ([grid.go](../../projects/go/day014e_realized_variance_noise/internal/grid/grid.go), `RunPipeline`): untuk $m = 20$ uji A2 pada $\alpha = 0{,}01$, ambang kritis terkunci $z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/40) = 3{,}4808$.
24. **Varians Asimtotik & Cakupan CI Pre-Averaging** ([estimators.go](../../projects/go/day014e_realized_variance_noise/internal/estimators/estimators.go), `AsymptoticVariancePA`): mengevaluasi cakupan empiris selang kepercayaan 95% JLMPV (2009).
25. **Determinisme Blok Tetap & RNG** ([rng.go](../../projects/go/day014e_realized_variance_noise/internal/rng/rng.go), [mc.go](../../projects/go/day014e_realized_variance_noise/internal/mc/mc.go)): `SplitMix64` $\to$ `Xoshiro256Pp` dengan blok tetap `BlockSize = 1024`.

---

## 10. Deviasi & Batas Model

- **Deviasi `NGrid`**: Ukuran sampel grid penuh disesuaikan dari `20.000` menjadi **`5.000`** (dengan `NSentinel = 200.000` tetap penuh) agar tiap *full run* selesai dalam ~2–3 menit ($\le 10$ menit); tercatat di `SPEC.md` sebelum eksekusi penuh.
- **Deviasi `BNSJumpTestRaw`**: Menggunakan uji dua sisi $|z| > 1{,}96$ karena autokorelasi negatif derau i.i.d. mendorong $BV > RV$ ($z < 0$).
- **Batas Model**: Data sintetis, grid waktu seragam, tanpa biaya transaksi atau *microstructure rounding* asimetris; bukan nasihat investasi.

---

## 11. Jejak Bukti & Reproduksibilitas

```bash
cd projects/go/day014e_realized_variance_noise
go build ./... && go vet ./... && go test -v ./...
go run ./cmd/run --check-parity --small
go run ./cmd/run --workers 8 --out-dir ../../../outputs/day014e
```

Artefak: [SPEC.md](../../projects/go/day014e_realized_variance_noise/SPEC.md), [README.md](../../projects/go/day014e_realized_variance_noise/README.md), [results.json](../../outputs/day014e/results.json), [grid_results.csv](../../outputs/day014e/grid_results.csv), [rv_gallery.html](../../outputs/day014e/rv_gallery.html), dan 14 SVG di [outputs/day014e/svgs/](../../outputs/day014e/svgs/).
