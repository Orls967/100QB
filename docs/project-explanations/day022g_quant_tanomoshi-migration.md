# Tanomoshi (`day022g`, Q34): Migrasi Kredit, Embeddability Generator Markov, dan Kegagalan Estimasi Kohort Berhingga

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day022g` — **Tanomoshi** (`projects/go/day022g_tanomoshi_migration`), konsep **Q34**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (diuji pada `go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = d3d26a4905031f9815a1648e46401e617fc4890d052e1b11c1d49db7774ffa61`, `seed = 2026121134`, `data_source = "synthetic"`.
- **Skala eksperimen:** `768` sel (`96` kelompok `(family, K, h, dscale)` $\times$ `8` ukuran kohort $N$), `R = 300` replikasi kohort per sel (`230.400` matriks estimasi + `768` pembulatan sisa terbesar + `768` matriks populasi = `231.936` matriks), serta `53.361` matriks kisi `3×3` ($231^2$ pada simpleks langkah `0,05`).
- **Ringkasan hasil (`outputs/day022g/results.json`):** `12/14` kriteria `tercapai`, `2/14` `belum tercapai` (`K07`, `K12`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Setelah perbaikan `LogmDB` (`F-01`), syarat gagal (a) bernilai `false` (`A1`, `A7`, `H9` seluruhnya `tercapai`); hanya syarat gagal (c) yang aktif secara jujur akibat sifat batas kerucut generator tridiagonal pada `G1`/`G4`.

## 2. Masalah dan Pertanyaan Tunggal

Dalam pemodelan risiko kredit sintetis, matriks transisi peringkat tahunan $\hat{P}$ sering diestimasi dari hitungan perpindahan kohort berhingga berukuran $N$ per peringkat hidup, lalu dicari generator Markov waktu-kontinu $Q$ melalui $\log(\hat{P})$ untuk interpolasi sub-tahunan atau penskalaan horizon. Pertanyaan tunggal yang dijawab sesi ini:

> *Bila migrasi peringkat kredit dihasilkan oleh generator Markov waktu-kontinu $Q$, kapan matriks transisi $\hat{P}$ yang diestimasi dari kohort $N$ debitur per peringkat masih embeddable (punya logaritma yang merupakan generator sah), bagaimana laju kegagalan embeddability bergantung pada ukuran kohort, jumlah peringkat, horizon, struktur transisi jauh, dan intensitas gagal bayar, dan apakah syarat perlu $\det(\hat{P}) > 0$ mendeteksi sebagian besar kegagalan?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh logika produksi berada di `projects/go/day022g_tanomoshi_migration/` (`logic_lines_total = 2.353`, `catalog = 409`, `non_catalog = 1.944`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `SeedFrom3`, `MulNoFMA` (`//go:noinline` mencegah kontraksi `FMADDD` pada `arm64`), dan `InvNormCDF`.
- `internal/linalg/linalg.go`: `SetIdentity`, `MulInto`, `NormInf`, `MaxAbsDiff`, `DetLU`, `InvertGJFullDet` / `InvertGJ` (Gauss–Jordan berpivot penuh baris+kolom), dan `HasNaNInf`.
- `internal/expm/expm.go`: `ExpmTaylor` / `ExpmTaylorInto` (*scaling & squaring* Taylor orde 20) dan metode independen `ExpmUniformize` (uniformisasi Poisson $\Lambda = \max_i |Q_{ii}|$).
- `internal/logm/logm.go`: `LogmDB` (*inverse scaling & squaring* memakai iterasi akar kuadrat Denman–Beavers bentuk produk dengan penskalaan determinan + `InvertGJFullDet` dan deret Mercator 40 suku).
- `internal/generator/generator.go`: `BuildQ` untuk empat keluarga `G1`–`G4` pada $K \in \{4,6,8\}$ serta `Exact2x2Exp` untuk kasus 2 peringkat tertutup.
- `internal/cohort/cohort.go`: `Binomial` (inversi eksak untuk $np < 10$ dan algoritma BTRS Hörmann 1993 untuk $np \ge 10$), `MultinomialRow`, `SampleCohortMatrix`, dan pembulatan sisa terbesar `LargestRemainderRow` / `RoundingMatrix`.
- `internal/embed/embed.go`: `Evaluate` yang memeriksa $\det(\hat{P}) > 0$, eksistensi logaritma nyata `LogmDB` dengan verifikasi round-trip $\|\exp(L) - \hat{P}\|_\infty \le 10^{-7}$, serta syarat generator $L_{ij} \ge -10^{-12}$ ($i \neq j$) dan $|\sum_j L_{ij}| \le 10^{-9}$.
- `internal/repair/repair.go`: `DiagonalAdjustment` untuk perbaikan diagnostik $\tilde{Q}$ dan galat $\max|\exp(\tilde{Q}) - \hat{P}|$.
- `internal/lattice/lattice.go`: `Evaluate3x3Lattice` yang menyapu `53.361` matriks `3×3` dengan cabang utama dan enumerasi cabang kompleks $k \in \{-6 \dots 6\}$.
- `internal/grid/grid.go`, `internal/eval/eval.go`, `internal/ioout/ioout.go`, `cmd/tanomoshi/main.go`, `selftest_test.go`.

## 4. Uraian Metode dan Verifikasi Numerik

1. **Eksponen dan logaritma matriks:** `ExpmTaylor` dan `ExpmUniformize` sepakat di seluruh `768` sel dengan galat maksimum `6,883e-15 <= 1e-10` (`A2`). Kasus 2 peringkat tertutup (`A3`) cocok hingga `2,887e-15 <= 1e-12`, sifat stokastik (`A4`) hingga `8,216e-15 <= 1e-12`, dan identitas Liouville (`A5`) hingga `5,637e-11 <= 1e-10`.
2. **Sampler & pembulatan:** `Binomial` dan `MultinomialRow` diuji pada `12` uji mean/varians (`A6`) dengan `max |z| = 1,526 <= 2,8653`. Pembulatan sisa terbesar (`A9`) menghasilkan jumlah baris tepat $N$ dan galat elemen $\le 1/N$ di seluruh `768` sel.
3. **Pemulihan logaritma populasi pada sudut stres (`G4_K8_h5_d3`):** Meskipun $\kappa_2(P) \approx 7,85\times 10^{12}$ dan $\det P(5) \approx 4,28\times 10^{-25}$, iterasi Denman–Beavers bentuk produk dengan penskalaan determinan dan inversi Gauss–Jordan berpivot penuh memulihkan seluruh `768/768` matriks populasi (`A1 = 4,645e-11 <= 1e-8`, `H9 min_margin = -4,156e-14 >= -1e-12`) serta seluruh `100/100` matriks `A7` (`4,291e-10 <= 1e-8`) tanpa nilai sentinel.

## 5. Target dan Ringkasan Eksperimen Utama

- **Tabel `fail_rate` keluarga `G2`, `h = 1`, `dscale = 3`:**
  - `K=4`: `0,8533` ($N=250$) $\to$ `0,3233` ($1.000$) $\to$ `0,0333` ($2.500$) $\to$ `0` ($N \ge 10.000$), $N^* = 2.500$.
  - `K=6`: `0,9967` ($250$) $\to$ `0,6000` ($1.000$) $\to$ `0,1833` ($2.500$) $\to$ `0,0067` ($10.000$) $\to$ `0` ($N \ge 25.000$), $N^* = 10.000$.
  - `K=8`: `1,0` ($250$) $\to$ `1,0` ($1.000$) $\to$ `0,9900` ($2.500$) $\to$ `0,3300` ($10.000$) $\to$ `0,0467` ($25.000$) $\to$ `0` ($N \ge 100.000$), $N^* = 25.000$.
- **Atribusi penyebab kegagalan (`230.400` matriks):** `148.372` gagal (`64,40%`): `138.569` (`93,39%` dari kegagalan) akibat luar-diagonal negatif, `9.134` (`6,16%`) akibat $\det(\hat{P}) \le 0$, dan `669` (`0,45%`) akibat logaritma tak nyata.
- **Kisi `3×3` (`53.361` matriks):** `51.620` nyata, `0` kompleks, `1.741` singular; `27.337` memiliki $\det \le 0$; `14.710` embeddable pada cabang utama maupun enumerasi cabang; `0` pelanggaran $\det \le 0$.

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Identitas Liouville $\det\exp(hQ) = \exp(h\,\text{tr}\,Q) > 0$ adalah sifat matematis generator Markov waktu-kontinu; pada matriks `3×3` berbaris stokastik dengan `0,05` grid, seluruh spektrum blok hidup pada kisi ini bernilai eigen nyata atau singular.
- **ASUMSI:** Struktur empat keluarga `G1`–`G4`, bobot transisi jauh, intensitas gagal bayar `base`, dan sampel multinomial i.i.d. per peringkat adalah konstruksi sintetis model, bukan kalibrasi pasar kredit nyata.
- **HASIL:** Pada keluarga berbatas nol (`G1`, `G4`), laju kegagalan embeddability mendekati `100%` bahkan pada $N = 1.000.000$ untuk $K \ge 6$; pada keluarga interior (`G2`, `G3`), $N^*$ berlipat saat $K$ naik; dan $\det(\hat{P}) \le 0$ hanya menangkap `6,16%` kegagalan.
- **BATAS MODEL:** Generator tridiagonal `G1`/`G4` berada tepat di batas kerucut embeddable ($Q_{ij}=0$ untuk $|i-j|>1$), sehingga fluktuasi sampling kohort berhingga selalu mendorong sebagian entri luar-diagonal $\log(\hat{P})$ ke negatif.

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01` | `tercapai` | `768` sel, `230.400` est, `53.361` kisi, `0` NaN | Lengkap & `0` NaN |
| `K02` | `tercapai` | `A1 = 4,65e-11`, `A2 = 6,88e-15`, `A3 = 2,89e-15` | `A1<=1e-8, A2<=1e-10, A3<=1e-12` |
| `K03` | `tercapai` | `A4 = 8,22e-15`, `A5 = 5,64e-11` | `A4<=1e-12, A5<=1e-10` |
| `K04` | `tercapai` | `A6 max_z = 1,526`, `A9 = 0` | `A6<=2,8653, A9<=1e-15` |
| `K05` | `tercapai` | `A7 = 4,29e-10`, `A8 = 1,11e-16`, `A10 = 0` | `A7<=1e-8, A8<=1e-12, A10==0` |
| `K06` | `tercapai` | `H1`: `0` pelanggaran $\det \le 0$ | `0` pelanggaran |
| `K07` | `belum tercapai` | `H2 = 0,6667`, `H3 = 0,4688` | `H2>=0,95, H3>=0,90` |
| `K08` | `tercapai` | `H4 = 1,0` (`32/32`) | `>= 0,90` |
| `K09` | `tercapai` | `H5 = 0,9896` (`95/96`) | `>= 0,95` |
| `K10` | `tercapai` | `H6 z=24,495`, `H7 z=17,529`, `H8 z=7,781` | `z >= 2,8070` |
| `K11` | `tercapai` | `H9` (`4,65e-11`, `-4,16e-14`), `H10` (`3,70e-12`, `0`) | Semua lulus |
| `K12` | `belum tercapai` | `96` kelompok, syarat gagal (a)=false, (c)=true | `96` kelompok & 0 syarat gagal |
| `K13` | `tercapai` | `detector_3_probes = true`, `vacuous_flags = []` | `3` probe lulus |
| `K14` | `tercapai` | Paritas `7f1f5c2896e02e7c`, checksum `53eeac84480c13f6` | Paritas & `spec_sha256` cocok |

## 8. Analisis Kesalahan, Deviasi, dan Errata (`F-01`)

- **Errata `F-01` (perbaikan bug `internal/logm` & `internal/linalg` + penghapusan sentinel):**
  - *Akar masalah:* Iterasi Denman–Beavers dua-matriks $(Y_k, Z_k)$ pada implementasi awal tidak stabil secara numerik pada matriks tak terkondisi baik (Higham 2008 §6.3) dan memakai Gauss–Jordan pivot parsial, sehingga gagal konvergen pada `G4_K8_h5_d3` ($\kappa_2 \approx 7,85\times 10^{12}$) serta `3` matriks $P^2$ di `A7` (`i = 71, 83, 95`), memicu sentinel `1`/`-1` pada `A1`, `A7`, dan `H9`.
  - *Perbaikan:* Diganti ke **Denman–Beavers bentuk produk dengan penskalaan determinan** (Higham 2008 Pers. 6.29–6.30), identitas eksak iterasi awal $Y_1 = \frac{1}{2}(gP + g^{-1}I)$, dan **Gauss–Jordan berpivot penuh** (`InvertGJFullDet`) sesuai definisi `SPEC.md` (tanpa mengubah `SPEC.md`), serta penghapusan sentinel `1`/`-1` dengan pelaporan eksplisit `convergence_failures`.
  - *Dampak terukur:* `A1` (`1 -> 4,65e-11`), `A7` (`1 -> 4,29e-10`), `H9` (`{1,-1} -> {4,65e-11, -4,16e-14, conv_fails=0}`), `K02`/`K05`/`K11` beralih menjadi `tercapai` (`9/14 -> 12/14`). Pada `230.400` matriks estimasi, `669/670` kegagalan `CauseLogNonReal` adalah matriks dengan nilai eigen negatif nyata sejati; hanya `1` replikasi (`G4_K8_h5_d3_N100000`) berpindah dari `CauseLogNonReal` (`670 -> 669`) ke `CauseOffDiagNeg` (`138.568 -> 138.569`), tanpa mengubah `total_failed` (`148.372`), `H2` (`64/96`), `H3` (`45/96`), atau `K07`. Pada `K12`, syarat gagal (a) menjadi `false`, namun (c) tetap `true` secara jujur.
- **Deviasi (`H2`/`H3`):** Ketidakmonotonan pada `G1`/`G4` ($1,0 \to 1,0$) dan gagalnya ambang `95%`/`90%` dilaporkan jujur sebagai `belum tercapai` sesuai aturan `keduanya 0/1 ditolak`.
- **Pencarian keunikan:** `grep -rilE "embeddab|migrasi|matrix\.log|logm"` di `docs/project-explanations/` dan `projects/` tidak menemukan proyek quant Q34 atau embeddability generator Markov sebelumnya; proyek kredit/term-structure lama (`day002d`, `day004a`) membahas Vasicek dan AFNS, bukan logaritma matriks migrasi.

## 9. Landasan Teori (20 Butir Unik)

1. **Generator waktu-kontinu matriks migrasi (`BuildQ`):** Matriks $Q \in \mathbb{R}^{K \times K}$ menjadi generator Markov sah apabila $Q_{ij} \ge 0$ untuk seluruh $i \neq j$ dan $\sum_j Q_{ij} = 0$, dengan baris peringkat gagal bayar $K-1$ bernilai nol seluruhnya sebagai keadaan penyerap.
2. **Peta eksponensial ke semigrup transisi (`ExpmTaylor`):** Untuk setiap horizon $h > 0$, $P(h) = \exp(hQ)$ dihitung lewat *scaling and squaring* Deret Taylor orde 20 setelah penyekalaan $\|hQ\|_\infty / 2^s \le 0,5$, menjamin pemetaan generator ke matriks stokastik.
3. **Uniformisasi rantai subordinat (`ExpmUniformize`):** Metode independen menulis $\exp(hQ) = \sum_{k=0}^\infty \text{Poisson}(\Lambda h; k)(I + Q/\Lambda)^k$ dengan $\Lambda = \max_i |Q_{ii}|$, menafsirkan evolusi kontinu sebagai rantai diskret berjam Poisson.
4. **Identitas Liouville untuk determinan transisi (`DetLU`):** Karena $\det(\exp(hQ)) = \exp(h\,\text{tr}\,Q) > 0$, setiap matriks transisi embeddable wajib memiliki determinan positif tegas; pelanggaran determinan langsung menggugurkan embeddability.
5. **Batas kerucut generator pada nol luar-diagonal (`BuildQ` keluarga `G1`/`G4`):** Ketika $Q_{ij} = 0$ untuk $|i-j| > 1$, matriks populasi $P(h)$ tetap memiliki $\log P(h)_{ij} = 0$ secara eksak, sehingga berada tepat di batas kerucut matriks embeddable.
6. **Kerapuhan batas di bawah derau multinomial (`SampleCohortMatrix`):** Untuk $Q$ di batas kerucut, penaksir kohort $\hat{P}$ berfluktuasi simetris di sekitar $P(h)$, sehingga sekitar separuh peluang per entri nol akan mendorong komponen luar-diagonal $\log(\hat{P})$ ke sisi negatif berapapun besarnya $N$.
7. **Penumpukan peluang kegagalan berdimensi $K$ (`Evaluate`):** Dengan $K$ peringkat dan banyak entri batas nol antar peringkat tidak bertetangga, probabilitas minimal satu entri $\log(\hat{P})_{ij} < -10^{-12}$ tumbuh menuju $1 - 2^{-m}$ sehingga `fail_rate` naik tajam dari $K=4$ ke $K=8$.
8. **Akar kuadrat matriks Denman–Beavers (`LogmDB`):** Iterasi berpasangan $Y_{k+1} = \frac{1}{2}(Y_k + Z_k^{-1})$ dan $Z_{k+1} = \frac{1}{2}(Z_k + Y_k^{-1})$ dimulai dari $Y_0 = P, Z_0 = I$ memusat secara kuadratik menuju $P^{1/2}$ dan $P^{-1/2}$ apabila tidak ada nilai eigen negatif nyata.
9. **Inverse scaling and squaring dengan deret Mercator (`LogmDB`):** Setelah $s$ kali penarikan akar kuadrat hingga $\|I - P^{1/2^s}\|_\infty \le 0,25$, logaritma utama dihitung lewat $-2^s \sum_{k=1}^{40} (I - P^{1/2^s})^k / k$ untuk menghindari konvergensi lambat di dekat tepi spektrum.
10. **Kehilangan kondisi pada horizon stres (`InvertGJ`):** Saat laju gagal bayar $\lambda_i$ besar dan horizon $h$ panjang, nilai eigen terkecil $\exp(-\lambda_i h)$ menyusut eksponensial sehingga bilangan kondisi $\kappa(P) \sim 10^{12}$ membatasi ketelitian inversi Gauss–Jordan dalam presisi `float64`.
11. **Kegagalan mayoritas di kuadran determinan positif (`Evaluate`):** Di ruang matriks stokastik, himpunan matriks embeddable jauh lebih sempit daripada himpunan $\det(P) > 0$; akibatnya sebagian besar estimasi kohort gagal karena entri luar-diagonal logaritma negatif meski $\det(\hat{P}) > 0$.
12. **Ketidakcukupan uji determinan sebagai detektor (`EvaluateAll`):** Proporsi kegagalan yang tertangkap $\det(\hat{P}) \le 0$ hanya sekitar `6,16%`, membuktikan perlunya evaluasi eksplisit logaritma matriks alih-alih sekadar memeriksa tanda determinan.
13. **Perluasan struktur transisi jauh (`G2` vs `G3`):** Pemberian intensitas lompatan jauh positif ($Q_{ij} > 0$ untuk $|i-j| > 1$) menggeser $Q$ ke interior kerucut generator sehingga fluktuasi kohort $O(N^{-1/2})$ dapat ditampung saat $N$ melampaui ambang $N^*$.
14. **Ketergantungan horizon pada tingkat migrasi (`BuildQ` + `ExpmTaylor`):** Pada horizon $h$ yang lebih panjang, probabilitas perpindahan multi-langkah membesar sementara probabilitas bertahan diagonal mengecil, memperdekat spektrum ke nol dan memperbesar sensitivitas $\log(\hat{P})$ terhadap galat sampling.
15. **Perbaikan penyesuaian diagonal (`DiagonalAdjustment`):** Memproyeksikan $L = \log(\hat{P})$ ke kerucut generator lewat pemangkasan $L_{ij}^+ = \max(0, L_{ij})$ ($i \neq j$) dan penyeimbangan diagonal $\tilde{Q}_{ii} = -\sum_{j\neq i}\tilde{Q}_{ij}$ menurunkan galat rekonstruksi $\max|\exp(\tilde{Q}) - \hat{P}|$ secara konsisten seiring membesarnya $N$.
16. **Klasifikasi spektral blok hidup `2×2` (`Evaluate3x3Lattice`):** Untuk matriks `3×3` dengan satu keadaan penyerap, embeddability sepenuhnya ditentukan oleh blok hidup $2\times 2$ melalui diskriminan $(a_0+b_1)^2 - 4(a_0 b_1 - a_1 b_0)$ dan kolom gagal bayar $-A\mathbf{1}$.
17. **Enumerasi cabang logaritma kompleks `2×2` (`Evaluate3x3Lattice`):** Jika nilai eigen blok hidup merupakan pasangan konjugat kompleks $\alpha \pm i\beta$, cabang logaritma ke-$k$ diberikan secara tertutup oleh $\ln(r)I + \frac{\theta + 2\pi k}{\beta}(B - \alpha I)$ tanpa memerlukan inversi vektor eigen kompleks.
18. **Pembulatan sisa terbesar deterministik (`LargestRemainderRow`):** Pemetaan $N \cdot P_{i\cdot}$ ke bilangan bulat kohort dengan sisa pecahan terbesar menjamin jumlah baris tepat $N$ dan simpangan per elemen tidak melebihi $1/N$ sebagai batas deterministik diskretisasi kohort.
19. **Penarikan binomial campuran inversi–BTRS (`Binomial`):** Penggunaan inversi CDF eksak untuk $np < 10$ menghindari bias normal di ekor jarang gagal bayar, sedangkan algoritma BTRS Hörmann menjaga kompleksitas $O(1)$ per sampel hingga $N = 1.000.000$.
20. **Kontrol determinisme lintas goroutine (`SeedFrom3`, `MulNoFMA`, `ComputeGridChecksum`):** Penurunan stream `SplitMix64` $\to$ `xoshiro256++` per indeks `(seed, sel, replikasi)` dan pembatasan FMA via `//go:noinline` menjamin hasil bit-identik pada `1`, `2`, `4`, dan `8` worker.

## 10. Kesimpulan

Eksperimen **Tanomoshi (`day022g`)** menjawab pertanyaan tunggal secara kuantitatif dan jujur: pada model migrasi dengan transisi jauh interior (`G2`, `G3`), embeddability pulih seiring naiknya ukuran kohort $N$ melewati ambang $N^*$; namun pada generator batas tanpa transisi jauh (`G1`, `G4`), kegagalan tetap bertahan hampir $100\%$ bahkan pada $N = 1.000.000$. Lebih jauh, syarat perlu $\det(\hat{P}) > 0$ hanya mendeteksi `6,16%` dari seluruh kegagalan estimasi (`9.134` dari `148.372`), sementara `93,39%` kegagalan terjadi pada matriks berdeterminan positif yang menghasilkan entri luar-diagonal negatif pada $\log(\hat{P})$.

## 11. Jejak Bukti

- **Kode sumber:** `projects/go/day022g_tanomoshi_migration/` (`go.mod`, `SPEC.md`, `meta.json`, `README.md`, `cmd/tanomoshi/main.go`, `internal/{rng,linalg,expm,logm,generator,cohort,embed,repair,lattice,metrics,grid,eval,ioout}`, `selftest_test.go`).
- **Keluaran biner:** `outputs/day022g/results.json`, `outputs/day022g/grid.csv.gz`, `outputs/day022g/lattice.csv.gz` (checksum grid final `53eeac84480c13f6`, runtime `2,885 s`, `2` worker, RSS `15,45 MB`).
- **Verifikasi:** `go test ./...` (`0,35s`), `go vet ./...` (bersih), `go test -race ./...` (`1,56s`), `--check-parity` (`7f1f5c2896e02e7c`), dua full run identik (`53eeac84480c13f6`).
