# Mesta (`day023b`, Q50): Indeks Gittins Bandit Bernoulli Berdiskon, Keoptimalan Kebijakan Indeks, dan Celah Kebijakan Serakah

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day023b` — **Mesta** (`projects/go/day023b_mesta_gittins`), konsep **Q50**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (`go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = 038f619dd3925634ec461aeee9171a0b7eeb5c667795a6acf78a0815aa010d65`, `seed = 2026121250`, `data_source = "synthetic"`.
- **Skala eksperimen:** `17.304` sel total = `16.872` sel indeks (`4` $\beta$ × `6` prior Beta × `703` keadaan $s+f \le 36$) + `432` sel kebijakan dua lengan (`36` pasangan prior terurut × `4` $\beta$ × `3` horizon $N \in \{24, 30, 36\}$), `10` jangkar (`A1`–`A10`), `10` hipotesis (`H1`–`H10`), dan `14` kriteria (`K01`–`K14`).
- **Ringkasan hasil (`outputs/day023b/results.json`):** **`14/14` kriteria `tercapai`**, `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar dan `10/10` hipotesis `tercapai`; seluruh syarat gagal klaim utama `(a)–(d)` bernilai `false`.

## 2. Masalah dan Pertanyaan Tunggal

Dalam masalah bandit multi-lengan (*multi-armed bandit*) Bernoulli berdiskon dengan faktor diskon $\beta \in (0, 1)$ dan prior konjugat $\text{Beta}(a, b)$, pengambil keputusan dihadapkan pada dilema klasik eksplorasi versus eksploitasi. Teorema Indeks Gittins menyatakan bahwa pada horizon tak hingga, kebijakan optimal bersifat terdekomposisi: cukup hitung satu indeks skalar $\nu(s, f)$ per lengan secara terpisah lalu tarik lengan berindeks tertinggi. Pertanyaan tunggal yang dijawab:

> *Pada bandit Bernoulli berdiskon $\beta$ dengan prior Beta, apakah indeks Gittins $\nu(s, f)$ (nilai pensiun $M$ yang membuat pemain tak peduli antara melanjutkan dan pensiun) memenuhi $\nu \ge \text{rata-rata posterior}$, naik dalam $s$, turun dalam $f$, naik dalam $\beta$; apakah kebijakan "tarik lengan berindeks tertinggi" pada dua lengan mencapai nilai harapan mendekati optimum pemrograman dinamik; dan seberapa jauh kebijakan serakah (rata-rata posterior tertinggi) tertinggal?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh kode produksi berada di `projects/go/day023b_mesta_gittins/` (`logic_lines_total = 1.943`, `catalog = 43`, `non_catalog = 1.900`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `Float64`, `Exp1`, `Intn`, `MulNoFMA` (`//go:noinline`), `FNV1aUpdate`, `FormatFloatDet`, `InvNormCDF`.
- `internal/beta/beta.go`: `LockedPriors` (`6` prior `B11`, `B21`, `B12`, `B22`, `B13`, `B31`), `PosteriorMean`, `PosteriorParams`, `SampleIntBeta`.
- `internal/gittins/gittins.go`: `DepthForBeta`, `NewScratch`, `EvalRetirementDP`, `CalibrateIndex` (`50` iterasi bisection), `ForwardMemoW` (rekursi maju independen untuk `A2`).
- `internal/restart/restart.go`: `ComputeIndexKV` (metode independen *restart-in-state* Katehakis–Veinott 1987 untuk `A1`).
- `internal/twoarm/twoarm.go`: `NewScratch` (dua lapisan datar per waktu $t$ untuk $V^*, V_{\text{Gi}}, V_{\text{Gr}}$), `CountStates` ($\binom{N+3}{4}$), `EvaluateExact`, `ForwardMemoOptimal` (rekursi maju bermemo terpisah untuk `A6`).
- `internal/policy/policy.go`: `DecideFirstPull` (pemecah seri deterministik $10^{-12}$ memilih lengan `0`).
- `internal/grid/grid.go`: `BuildFullIndexSpecs` (`16.872` sel), `BuildFullPolicySpecs` (`432` sel), `BuildMiniGrids`, `RunIndexGrid`, `BuildNuLookupTable`, `RunPolicyGrid`, `ComputeGridChecksum`.
- `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuous`, `EvaluateAll` (`A1`–`A10`, `H1`–`H10`, `K01`–`K14`, paritas worker `1` vs `4` in-run, detektor `hampa` 3-probe), `ComputeSpecSHA256`, `CountLogicLines`.
- `internal/ioout/ioout.go`, `cmd/mesta/main.go`, `selftest_test.go` (`1` fungsi tes `TestMestaSelftest`).

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

### Jangkar (`10/10` `tercapai`)

| ID | Deskripsi | `estimate` / `abs_error` | `tolerance` | `method` | Status |
|---|---|---:|---:|---|---|
| `A1` | Kalibrasi pensiun vs *restart-in-state* Katehakis–Veinott (`48` keadaan) | `6,095e-14` | `1e-8` | `independent_method` | `tercapai` |
| `A2` | Rekursi maju independen `ForwardMemoW(nu)` vs $\nu/(1-\beta)$ (`48` keadaan) | `0` | `1e-8` | `independent_method` | `tercapai` |
| `A3` | Pergeseran posterior $\nu((a,b), s, f) == \nu((a+s, b+f), 0, 0)$ | `0` | `1e-12` | `exact` | `tercapai` |
| `A4` | Nilai terbitan $\beta = 0,9, \text{Beta}(1,1)$: `0,702889` vs `0,7029` ($D=250$) | `1,081e-5` | `3e-4` | `independent_method` | `tercapai` |
| `A5` | Batas lengan diketahui $\text{Beta}(10^6, 10^6)$ ($\beta \in \{0,5; 0,8\}$) vs `0,5` | `2,500e-7` | `1e-4` | `independent_method` | `tercapai` |
| `A6` | Dua metode $V^*$: DP mundur vs rekursi maju bermemo (`20` sel $N=24$) | `0` | `1e-12` | `independent_method` | `tercapai` |
| `A7` | Konservasi probabilitas $m + (1-m) = 1$, $m \in (0,1)$, `0` NaN | `0` | `1e-12` | `exact` | `tercapai` |
| `A8` | Pemecah seri deterministik: prior simetris pilih lengan `0`, identik | `0` | `0` | `exact` | `tercapai` |
| `A9` | PRNG, `MulNoFMA`, z-skor mean/var $\text{Beta}(1,1)$ & $\text{Beta}(2,2)$ (`m_A=4`) | `1,3831` | `2,4977` | `exact` | `tercapai` |
| `A10` | `PLB_ORDER`: pengacakan urutan sel memberi `grid_checksum_fnv1a` identik | `0` | `0` | `exact` | `tercapai` |

### Hipotesis (`10/10` `tercapai`)

- **`H1` (`tercapai`):** `0` pelanggaran $\nu \ge m - 10^{-9}$ di seluruh `16.872` sel indeks (`min_bonus = 2,474e-4`).
- **`H2` (`tercapai`):** `0` pelanggaran $\nu(s+1, f) \ge \nu(s, f) - 10^{-9}$ di seluruh tetangga kisi.
- **`H3` (`tercapai`):** `0` pelanggaran $\nu(s, f+1) \le \nu(s, f) + 10^{-9}$ di seluruh tetangga kisi.
- **`H4` (`tercapai`):** `0` pelanggaran $\nu$ tak turun dalam $\beta \in \{0,3; 0,5; 0,7; 0,8\}$.
- **`H5` (`tercapai`):** `0` pelanggaran; bonus eksplorasi $\nu - m$ turun tegas sepanjang diagonal $s = f$ (`1..18`) untuk seluruh `(β, prior)`.
- **`H6` (`tercapai`):** `432/432` (`1,0 >= 0,95`) sel kebijakan memenuhi `gap_gi <= 1e-3`, dengan `max_gap_gi = 1,207e-5` (terbatas hanya oleh efek horizon berhingga $N = 24$ pada $\beta = 0,8$; pada $N = 36$, `max_gap_gi = 6,073e-7`).
- **`H7` (`tercapai`):** `432/432` (`1,0 >= 0,95`) sel kebijakan memenuhi `gap_gi <= gap_gr + 1e-9`; kebijakan indeks tak pernah kalah dari kebijakan serakah, sementara serakah tertinggal hingga `max_gap_gr = 0,07495`.
- **`H8` (`tercapai`):** `0` pelanggaran `v_opt >= v_gittins - 1e-12` dan `v_opt >= v_greedy - 1e-12`.
- **`H9` (`tercapai`):** Plasebo tukar lengan `PLB_SWAP` memberi `0` pelanggaran (`max_dv_opt = 0`, `max_dv_gi = 0`).
- **`H10` (`tercapai`):** Stabilitas pemotongan teruji pada `2.411/2.411` (`1,0 >= 0,99`) sampel (setiap sel indeks ke-`7`), dengan `max_diff = 1,776e-15 <= 1e-8`.

## 5. Bagian Unik: Peta Bonus Eksplorasi dan Celah Kebijakan Serakah

### Peta Bonus Eksplorasi $\nu - m$ (Pilihan Prior & $\beta$)

| $\beta$ | Prior | $\nu(0,0)$ | $m(0,0)$ | Bonus `(0,0)` | Bonus `(5,5)` | Bonus `(15,15)` | Rata-rata Bonus |
|---:|---|---:|---:|---:|---:|---:|---:|
| `0,3` | `B11` `Beta(1,1)` | `0,5300` | `0,5000` | `0,0300` | `0,0070` | `0,0027` | `0,0030` |
| `0,5` | `B11` `Beta(1,1)` | `0,5590` | `0,5000` | `0,0590` | `0,0140` | `0,0055` | `0,0062` |
| `0,5` | `B12` `Beta(1,2)` | `0,3758` | `0,3333` | `0,0425` | `0,0130` | `0,0054` | `0,0061` |
| `0,5` | `B31` `Beta(3,1)` | `0,7772` | `0,7500` | `0,0272` | `0,0121` | `0,0052` | `0,0058` |
| `0,7` | `B11` `Beta(1,1)` | `0,6046` | `0,5000` | `0,1046` | `0,0259` | `0,0104` | `0,0119` |
| `0,8` | `B11` `Beta(1,1)` | `0,6413` | `0,5000` | `0,1413` | `0,0367` | `0,0149` | `0,0170` |
| `0,8` | `B12` `Beta(1,2)` | `0,4430` | `0,3333` | `0,1096` | `0,0340` | `0,0143` | `0,0166` |
| `0,8` | `B31` `Beta(3,1)` | `0,8157` | `0,7500` | `0,0657` | `0,0315` | `0,0141` | `0,0158` |

### Celah Kebijakan Indeks (`gap_gi`) vs Serakah (`gap_gr`) per $(\beta, N)$

| $\beta$ | $N$ | Sel | Rata-rata `gap_gi` | Maks `gap_gi` | Rata-rata `gap_gr` | Maks `gap_gr` | Kasus `gap_gr > 1e-4` |
|---:|---:|---:|---:|---:|---:|---:|---:|
| `0,3` | `24` | `36` | `1,85e-17` | `2,22e-16` | `0,00040` | `0,01217` | `6 / 36` |
| `0,3` | `36` | `36` | `0` | `0` | `0,00040` | `0,01217` | `6 / 36` |
| `0,5` | `24` | `36` | `1,12e-11` | `2,27e-11` | `0,00101` | `0,02499` | `13 / 36` |
| `0,5` | `36` | `36` | `2,56e-15` | `5,11e-15` | `0,00101` | `0,02499` | `13 / 36` |
| `0,7` | `24` | `36` | `1,27e-7` | `2,33e-7` | `0,00275` | `0,04919` | `28 / 36` |
| `0,7` | `36` | `36` | `1,42e-9` | `2,64e-9` | `0,00275` | `0,04919` | `28 / 36` |
| `0,8` | `24` | `36` | `7,21e-6` | `1,21e-5` | `0,00565` | `0,07469` | `35 / 36` |
| `0,8` | `30` | `36` | `1,61e-6` | `2,71e-6` | `0,00572` | `0,07489` | `35 / 36` |
| `0,8` | `36` | `36` | `3,70e-7` | `6,07e-7` | `0,00574` | `0,07495` | `35 / 36` |

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Pada bandit Bernoulli berdiskon independen berhorizon tak hingga, Teorema Gittins membuktikan kebijakan tarik lengan berindeks $\nu(s, f)$ tertinggi adalah optimal eksak; indeks $\nu$ selalu melampaui rata-rata posterior $m$ sebesar bonus informasi (*uncertainty bonus*), naik dalam $s$ dan $\beta$, serta turun dalam $f$ dan ukuran sampel $s+f$.
- **ASUMSI:** Kedua lengan Bernoulli independen berdistribusi $\text{Beta}(a, b)$ tanpa biaya pergantian (*switching cost*) dan tanpa imbalan tertunda; kalibrasi memakai kedalaman pemotongan $D(\beta)$ dengan $\beta^D \le 10^{-10}$ dan bisection `50` iterasi; evaluasi kebijakan dua lengan bersifat eksak atas horizon berhingga $N \in \{24, 30, 36\}$ (`data_source = "synthetic"`, `seed = 2026121250`).
- **HASIL:** Seluruh `10/10` jangkar, `10/10` hipotesis, dan `14/14` kriteria `tercapai`. Kebijakan indeks meleset $\le 1,21 \times 10^{-5}$ dari optimum $V^*$ (bahkan $\le 6,07 \times 10^{-7}$ di $N=36$), sementara kebijakan serakah tertinggal hingga `0,07495` (`~123.000×` lebih buruk pada $\beta = 0,8, N = 36$).
- **BATAS MODEL:** Pada horizon berhingga $N$, indeks Gittins horizon tak hingga tetap memiliki celah kecil `gap_gi > 0` di dekat akhir horizon ($t \to N$) karena sisa waktu tak cukup untuk memetik manfaat penuh eksplorasi; selain itu DP dua lengan berskala $\mathcal{O}(N^4)$ sehingga dibatasi hingga $N \le 36$.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023b/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `index=16872`, `policy=432`, `total=17304`, `idx_gz=401888`, `pol_gz=12131`, `0` NaN | `17304` sel, arsip `<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=6,095e-14`, `A2=0`, `A3=0` | `A1<=1e-8`, `A2<=1e-8`, `A3<=1e-12` |
| `K03` | `tercapai` | `A4=1,081e-5`, `A5=2,500e-7` | `A4<=3e-4`, `A5<=1e-4` |
| `K04` | `tercapai` | `A6=0`, `A7=0`, `A8=0` | `A6<=1e-12`, `A7<=1e-12`, `A8==0` |
| `K05` | `tercapai` | `A9_max_z=1,3831`, `A10=0` | `A9<=2,4977`, `A10==0` |
| `K06` | `tercapai` | `H1_viol=0`, `H2_viol=0`, `H3_viol=0` | `H1==0`, `H2==0`, `H3==0` |
| `K07` | `tercapai` | `H4_viol=0`, `H5_viol=0` | `H4==0`, `H5==0` |
| `K08` | `tercapai` | `H6_prop=1`, `H7_prop=1`, `max_gap_gi=1,207e-5`, `max_gap_gr=0,07495` | `H6>=0,95`, `H7>=0,95` |
| `K09` | `tercapai` | `H8_viol=0` | `H8==0` |
| `K10` | `tercapai` | `H9_viol=0`, `H10_prop=1`, `H10_max_diff=1,776e-15` | `H9==0`, `H10>=0,99` |
| `K11` | `tercapai` | `A10_order_diff=0` | `A10==0` (invarian urutan) |
| `K12` | `tercapai` | `total_cells=17304`, `main_claim_failed=false`, syarat `(a)–(d)=false` | `17304` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`145fd454b229af48`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):**
  - Run 1: `elapsed = 1,978 s`, `peak_rss = 20,92 MB`, `grid_checksum_fnv1a = 9770b726adb36fa9`, `index_gz = 401.888`, `policy_gz = 12.131`.
  - Run 2 (final): `elapsed = 1,980 s`, `peak_rss = 21,94 MB`, `grid_checksum_fnv1a = 9770b726adb36fa9`, `index_gz = 401.888`, `policy_gz = 12.131`.
  - `cmp -s` pada `index.csv.gz` dan `policy.csv.gz` serta perbandingan JSON non-runtime **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):** `145fd454b229af48` identik pada `--check-parity` (`1/2/4/8`) maupun `K14` in-run (`1` vs `4`).
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` lulus (`0,749 s`, `1` `TestMestaSelftest`), `go test -race -count=1 ./...` bersih (`4,333 s`), dan uji salinan mandiri di `/tmp` lulus (`0,709 s`).

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q50/Indeks Gittins)

1. **Keluarga konjugat Beta–Bernoulli (`PosteriorMean` dan `PosteriorParams` di `internal/beta/beta.go`):** Memperbarui keyakinan peluang sukses lengan Bernoulli setelah $s$ sukses dan $f$ gagal menjadi $\text{Beta}(a+s, b+f)$ dengan rata-rata posterior $m = (a+s)/(a+b+s+f)$.
2. **Kalibrasi pensiun Gittins sebagai masalah penghentian optimal (`EvalRetirementDP` di `internal/gittins/gittins.go`):** Membandingkan imbalan pensiun tetap $R = M/(1-\beta)$ terhadap nilai melanjutkan satu tarikan $m(1 + \beta W(s+1, f)) + (1-m)\beta W(s, f+1)$ untuk menentukan titik impas $W_M = R$.
3. **Batas atas terminal dan pemotongan geometris (`DepthForBeta` di `internal/gittins/gittins.go`):** Memilih kedalaman $D(\beta)$ sehingga $\beta^D \le 10^{-10}$ dengan nilai terminal lengan diketahui $m/(1-\beta)$, membatasi galat pemotongan secara eksak (`H10`).
4. **Pencarian bisection indeks Gittins (`CalibrateIndex` di `internal/gittins/gittins.go`):** Memanfaatkan sifat monoton turun fungsi selisih $W_M(s, f) - M/(1-\beta)$ dalam $M \in [0, 1]$ untuk menjamin konvergensi `50` iterasi bisection hingga lebar $2^{-50} \approx 8,88 \times 10^{-16}$.
5. **Rekursi maju bermemo untuk identitas kalibrasi (`ForwardMemoW` di `internal/gittins/gittins.go`):** Menguji secara independen bahwa pada $M = \nu(s, f)$, evaluasi maju ke kedalaman $D$ menghasilkan $W_\nu(s, f) = \nu/(1-\beta)$ hingga galat `0` (`A2`).
6. **Formulasi *restart-in-state* Katehakis–Veinott (`ComputeIndexKV` di `internal/restart/restart.go`):** Mengonfirmasi kesetaraan teoretis antara kalibrasi pensiun dan masalah pengulangan keadaan $V(x) = \max\{\text{lanjut}(x), \text{lanjut}(x_0)\}$ melalui iterasi nilai hingga `6,095e-14` (`A1`).
7. **Invarian pergeseran posterior (`runAnchors` `A3` di `internal/eval/eval.go`):** Membuktikan bahwa indeks Gittins hanya bergantung pada parameter posterior terkini $(a+s, b+f)$, bukan pada riwayat bagaimana amatan itu terkumpul (`A3`).
8. **Validasi tolok ukur terbitan Gittins dan batas lengan diketahui (`runAnchors` `A4` & `A5` di `internal/eval/eval.go`):** Mencocokkan $\nu(0,0) = 0,702889$ pada $\beta = 0,9, \text{Beta}(1,1)$ terhadap nilai pustaka `0,7029` serta mengonfirmasi konvergensi ke rata-rata sejati $0,5$ saat presisi prior $\to \infty$ (`A5`).
9. **Bonus eksplorasi dan dominansi indeks atas rata-rata posterior (`RunIndexGrid` di `internal/grid/grid.go`):** Karena hak opsi pensiun (*option value of learning*) selalu bernilai non-negatif, indeks $\nu(s, f)$ selalu $\ge m(s, f)$ (`H1`, `min_bonus = 2,474e-4`).
10. **Monotonitas indeks terhadap sukses dan gagal (`H2` & `H3` di `internal/eval/eval.go`):** Tambahan sukses menggeser distribusi posterior secara dominan stokastik orde pertama sehingga menaikkan $\nu$, sedangkan tambahan gagal menurunkannya (`0` pelanggaran).
11. **Sensitivitas indeks terhadap faktor diskon $\beta$ (`H4` di `internal/eval/eval.go`):** Kenaikan $\beta$ memperbesar bobot imbalan masa depan dan nilai informasi pembelajaran, menaikkan $\nu(s, f)$ secara seragam di seluruh keadaan (`H4`).
12. **Penyusutan bonus eksplorasi sepanjang diagonal berimbang (`H5` di `internal/eval/eval.go`):** Saat $s = f$ bertambah besar, rata-rata posterior tetap konstan namun varians posterior menyusut seperti $\mathcal{O}(1/(s+f))$, sehingga bonus $\nu - m$ turun tegas menuju nol (`H5`).
13. **Pemetaan keadaan dua lengan dalam lapisan waktu datar (`NewScratch` dan `CountStates` di `internal/twoarm/twoarm.go`):** Memanfaatkan struktur asiklik $t = s_1+f_1+s_2+f_2$ untuk menyimpan hanya dua lapisan bersebelahan berukuran $\le 8.436$ skalar dari total $\binom{N+3}{4} = 82.251$ keadaan pada $N=36$.
14. **Persamaan Bellman dua lengan untuk nilai optimum $V^*$ (`EvaluateExact` di `internal/twoarm/twoarm.go`):** Memaksimumkan nilai harapan terdiskon antara kedua lengan di setiap keadaan $(s_1, f_1, s_2, f_2)$ sebagai batas atas kinerja kebijakan apa pun (`H8`).
15. **Verifikasi independen $V^*$ via rekursi maju bermemo (`ForwardMemoOptimal` di `internal/twoarm/twoarm.go`):** Mengecek konsistensi pemrograman dinamik mundur terhadap evaluasi rekursif maju pada `20` sel kebijakan `N=24` hingga galat `0` (`A6`).
16. **Keoptimalan asimtotik kebijakan indeks Gittins pada dua lengan (`EvaluateExact` & `H6` di `internal/eval/eval.go`):** Menunjukkan bahwa meskipun horizon $N \in \{24, 30, 36\}$ berhingga, kebijakan berbasis indeks terdekomposisi mencapai celah `gap_gi <= 1,207e-5` (dan `<= 6,073e-7` pada $N=36$), memvalidasi Teorema Gittins secara kuantitatif (`H6`).
17. **Miopia kebijakan serakah dan hilangnya nilai eksplorasi (`gap_gr` di `internal/twoarm/twoarm.go` & `H7`):** Kebijakan yang hanya memaksimalkan $m_\ell$ menghentikan tarikan pada lengan yang baru mengalami kegagalan awal atau memiliki varians awal lebih tinggi, menghasilkan kerugian terdiskon hingga `0,07495` pada $\beta = 0,8, N = 36$ (`H7`).
18. **Pemecah seri deterministik dan simetri lengan (`DecideFirstPull` di `internal/policy/policy.go` & `A8`):** Menjamin bahwa ketika dua lengan memiliki indeks atau rata-rata identik dalam $10^{-12}$, lengan `0` selalu dipilih secara konsisten (`A8`).
19. **Simetri pertukaran lengan sebagai plasebo struktur (`H9` `PLB_SWAP` di `internal/eval/eval.go`):** Menukar prior `(p1, p2)` menjadi `(p2, p1)` tidak mengubah nilai optimum $V^*$ maupun nilai kebijakan indeks $V_{\text{Gi}}$ (`max_dv_opt = 0`, `max_dv_gi = 0`).
20. **Penarikan sampel Beta eksak dari aliran PRNG untuk uji distribusi (`SampleIntBeta` di `internal/beta/beta.go`):** Memakai penjumlahan peubah eksponensial $-\ln U$ dari `Xoshiro256PP` untuk memvalidasi momen Beta secara statistik dengan ambang Bonferroni $z_{\text{crit},A}$ (`A9`).
21. **Invarian urutan pemrosesan dan paritas lintas-worker (`RunIndexGrid`, `RunPolicyGrid`, `ComputeGridChecksum` di `internal/grid/grid.go`):** Pengurutan hasil kanonik dan pemformatan float deterministik (`FormatFloatDet`, `MulNoFMA`) menjamin hash FNV-1a identik di bawah pengacakan urutan (`A10`, `K11`) dan worker `1/2/4/8` (`K14`).
22. **Evaluasi kriteria bebas literal dan detektor statistik hampa (`EvaluateCriterion` dan `CheckVacuous` di `internal/eval/eval.go`):** Menjaga keterlacakan status dari nilai terukur terhadap `SPEC.md` serta memverifikasi detektor `hampa` melalui tiga probe sintetis dalam setiap run (`K13`).

## 10. Deviasi dan Pencarian Keunikan

1. **Pencarian keunikan Q50 sebelum menulis kode:** Menjalankan `git grep -ilE "gittins|bandit|multi.armed|indeks gittins|kalibrasi pensiun|restart.in.state|thompson|exploration" -- docs projects` memastikan konsep **Q50** (indeks Gittins bandit Bernoulli berdiskon dan perbandingan DP dua lengan vs kebijakan serakah) belum pernah dipakai pada proyek mana pun (hanya tercantum di `docs/PENGEMBANGAN_200QB.md` dan `docs/standar/README.md`).
2. **Tidak ada deviasi spesifikasi maupun kegagalan kriteria:** Seluruh `10/10` jangkar, `10/10` hipotesis, dan `14/14` kriteria `tercapai` tanpa modifikasi `SPEC.md`, seed, atau ambang.

## 11. Jawaban Jujur atas Pertanyaan Tunggal

Ya, seluruh klaim mekanisme indeks Gittins terkonfirmasi secara eksak pada `17.304` sel (`16.872` sel indeks + `432` sel kebijakan): (1) indeks kalibrasi pensiun $\nu(s, f)$ selalu memenuhi $\nu \ge m$ (`min_bonus = 2,474e-4`), naik dalam $s$, turun dalam $f$, naik dalam $\beta$, serta bonus $\nu - m$ menyusut tegas sepanjang diagonal $s = f$ (`0` pelanggaran pada `H1`–`H5`); (2) kebijakan tarik lengan berindeks Gittins tertinggi pada dua lengan hampir menyamai optimum pemrograman dinamik $V^*$ di seluruh `432/432` sel dengan celah maksimal hanya `1,207e-5` (dan `6,073e-7` pada $N=36$, `H6`); serta (3) kebijakan serakah tertinggal jauh hingga `0,07495` pada $\beta = 0,8, N = 36$ (lebih dari `123.000×` lebih besar daripada celah Gittins pada horizon yang sama) karena mengabaikan nilai informasi dari eksplorasi.
