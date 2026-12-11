# Piaohao (`day022j`, Q32): Run Bank Diamond–Dybvig, Pohon Klasifikasi Ekuilibrium, dan Ambang Sunspot

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day022j` — **Piaohao** (`projects/go/day022j_piaohao_diamond`), konsep **Q32**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (`go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = 2e700696c16ea6e9382a3d3472a5801fc3a0bb1db47ae1de550ca2599f239880`, `seed = 2026121132`, `data_source = "synthetic"`.
- **Skala eksperimen:** `9.801` sel kontrak, `117.612` konfigurasi `(sel, n_e)`, `58.806` kasus sunspot ($\pi \in \{0,05 \dots 0,5\}$), dan enumerasi profil penuh $2^{n_p}$ untuk semua konfigurasi $N \le 8$.
- **Ringkasan hasil (`outputs/day022j/results.json`):** `13/14` kriteria `tercapai`, `1/14` `belum tercapai` (`K08`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh syarat gagal (a)–(d) bernilai `false`.

## 2. Masalah dan Pertanyaan Tunggal

Dalam model perbankan Diamond–Dybvig dengan layanan berurutan, janji pembayaran jangka pendek $c_1 \ge 1$ yang melebihi nilai likuidasi $L$ menciptakan kerapuhan koordinasi antar-deposan sabar. Pertanyaan tunggal yang dijawab:

> *Pada bank Diamond–Dybvig dengan layanan berurutan, kapan ekuilibrium "tidak ada run" ada, kapan ekuilibrium "semua menarik" ada, kapan keduanya ada (ekuilibrium ganda), dan pada probabilitas sunspot berapa deposan ex-ante lebih baik menyimpan sendiri daripada menitipkan ke bank; dan apakah klasifikasi bercabang yang dihitung lewat hitungan jumlah penarik selalu sama dengan enumerasi penuh seluruh profil strategi?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh logika produksi berada di `projects/go/day022j_piaohao_diamond/` (`logic_lines_total = 1.640`, `catalog = 401`, `non_catalog = 1.239`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `Intn`, `MulNoFMA` (`//go:noinline`), `FNV1a64`, `FormatFloatDet`.
- `internal/branches/branches.go`: Definisi `24` cabang bernama (`Tracker`, `MergeTrackers`).
- `internal/bank/bank.go`: `CapacityW`, `CapacityWInteger`, `RunPayoff`, `WaitPayoff`.
- `internal/regime/regime.go`: `ClassifyRegime` (`RG_NOCAP`, `RG_PARTIAL`, `RG_FULL`).
- `internal/equilibrium/equilibrium.go`: `ClassifyConfig`, `AvgPayoff`, dan `EnumerateProfiles2N` ($2^{n_p}$ untuk $N \le 8$).
- `internal/mixed/mixed.go`: `SolveMixed` (`401`-point scan + `60`-step bisection, cabang `MX_*`).
- `internal/sunspot/sunspot.go`: `Evaluate` (`S_NA`, `S_NO_GAIN`, `S_ALWAYS`, `S_THRESH`).
- `internal/grid/grid.go`, `internal/eval/eval.go`, `internal/ioout/ioout.go`, `cmd/piaohao/main.go`, `selftest_test.go`.

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

- **Jangkar (`10/10` `tercapai`):** `A1 = 0`, `A2 = 0`, `A3 = 0` (`0` selisih enumerasi $2^{n_p}$), `A4 = 0`, `A5 = 4,005e-15 <= 1e-9`, `A6 = 2,220e-15 <= 1e-12`, `A7 = 2,220e-16 <= 1e-12`, `A8 = 0`, `A9 = 0`, `A10 = 0`.
- **Hipotesis (`9/10` `tercapai`, `1` `belum tercapai`):**
  - `H1 = 0` (`tercapai`); `H2 = 0,9653 >= 0,95` (`tercapai`); `H3 = 1,0 >= 0,99` (`tercapai`); `H4 = 0,9905 >= 0,97` (`tercapai`); `H5 = 0,9827 >= 0,97` (`tercapai`); `H6 = 0` (`tercapai`).
  - `H7 = 572` pelanggaran (`belum tercapai`): pada seluruh `286` sel $W = 0$ dengan $n_e = 0$ (masing-masing melanggar klausa `EQ_NONE_STRICT` dan `MX_INDIFFERENT`, total `286 × 2 = 572`), penunggu memperoleh `wait(0) = R > run(1) = 0`, sehingga $k = 0$ merupakan ekuilibrium ketat unik (`EQ_UNIQ_NORUN`) dan `g` tidak identik nol (`MX_NONE`), sedangkan seluruh `1.078/1.078` konfigurasi $W = 0, n_e \ge 1$ memenuhi `EQ_NONE_STRICT` dan `MX_INDIFFERENT`.
  - `H8`: `ident_viol = 0` dan `mono_prop = 1,0` (`1.672/1.672` kelompok `S_THRESH` monoton menurun dalam $\pi$, `tercapai` setelah perbaikan arah ketidaksamaan pada `eval.go:352`).
  - `H9 = 0,9991 >= 0,99` (`tercapai`: `1.078/1.079` pada $W=0$, `1` pengecualian `N04_C00_R08_L06_ne03`). `H10 = 0` (`tercapai`).

## 5. Tabel Cakupan Cabang (`24` Cabang) & Ringkasan Sunspot

| Cabang | Hits | Contoh ID | Terjangkau | Cabang | Hits | Contoh ID | Terjangkau |
|---|---|---|---|---|---|---|---|
| `RG_NOCAP` | `286` | `N04_C00_R00_L00` | `true` | `MX_MANY` | `5` | `N08_C01_R00_L08_ne00` | `true` |
| `RG_PARTIAL` | `9.416` | `N04_C00_R00_L01` | `true` | `MX_INDIFFERENT` | `1.079` | `N04_C00_R00_L00_ne01` | `true` |
| `RG_FULL` | `99` | `N04_C00_R00_L08` | `true` | `MX_SKIP_NO_PATIENT` | `0` | — (uji di selftest) | `false` |
| `EQ_UNIQ_NORUN` | `2.976` | `N04_C00_R00_L00_ne00` | `true` | `PAY_RUN_FULL` | `301.554` | `N04_C00_R00_L00_ne00` | `true` |
| `EQ_UNIQ_RUN` | `85.117` | `N04_C00_R00_L01_ne01` | `true` | `PAY_RUN_PRORATA` | `711.216` | `N04_C00_R00_L00_ne00` | `true` |
| `EQ_MULTI` | `28.440` | `N04_C00_R00_L01_ne00` | `true` | `PAY_WAIT_POS` | `291.282` | `N04_C00_R00_L00_ne00` | `true` |
| `EQ_NONE_STRICT` | `1.079` | `N04_C00_R00_L00_ne01` | `true` | `PAY_WAIT_ZERO` | `603.876` | `N04_C00_R00_L00_ne00` | `true` |
| `EQ_NONE_STRICT_W0` | `1.078` | `N04_C00_R00_L00_ne01` | `true` | `PAY_WAIT_UNDEFINED` | `117.612` | `N04_C00_R00_L00_ne00` | `true` |
| `EQ_NONE_STRICT_OTHER` | `1` | `N04_C00_R08_L06_ne03` | `true` | `S_NA` | `19.092` | `N04_C00_R00_L00` | `true` |
| `EQ_TIE_WEAK_ONLY` | `1.079` | `N04_C00_R00_L00_ne01` | `true` | `S_NO_GAIN` | `16.475` | `N04_C00_R00_L01` | `true` |
| `MX_NONE` | `88.137` | `N04_C00_R00_L00_ne00` | `true` | `S_ALWAYS` | `570` | `N04_C00_R08_L06` | `true` |
| `MX_ONE` | `28.391` | `N04_C00_R00_L01_ne00` | `true` | `S_THRESH` | `22.669` | `N04_C00_R00_L07` | `true` |

- `MX_SKIP_NO_PATIENT` bernilai `hits = 0` di grid karena konfigurasi grid hanya mencakup $n_e \in \{0 \dots N-1\}$ ($n_p \ge 1$), namun diuji langsung pada $n_e = N$ di `selftest_test.go`.
- Rata-rata ambang sunspot pada `22.669` kasus `S_THRESH` adalah `mean_s_star_thresh = 0,6443`.

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Pada kontrak likuid penuh ($L=1, c_1=1$), $W=N$ dan pembayaran penunggu selalu $R > 1 = c_1$, sehingga tidak ada insentif untuk ikut menarik.
- **ASUMSI:** Jumlah deposan diskret $N \le 20$, likuidasi berurutan pro-rata deterministik saat $w > W$, dan distribusi Binomial i.i.d. untuk $n_e$ adalah konstruksi sintetis.
- **HASIL:** Hitungan $k$ setara persis dengan enumerasi profil $2^{n_p}$; `EQ_NONE_STRICT` terjadi pada `1.079` konfigurasi (`1.078` pada $W=0, n_e \ge 1$ dan `1` pengecualian pada seri batas $w = W = 3$); dan ambang sunspot $s^*$ menurun terhadap $\pi$.
- **BATAS MODEL:** Batas toleransi ketat $10^{-12}$ mengklasifikasikan seri tepat (`N04_C00_R08_L06_ne03`) sebagai `EQ_TIE_WEAK_ONLY` (`EQ_NONE_STRICT_OTHER`).

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01` | `tercapai` | `cells=9801`, `configs=117612`, `sunspots=58806` | `9.801`, `117.612`, `58.806` |
| `K02` | `tercapai` | `A1=0`, `A2=0` | `A1==0, A2<=1e-12` |
| `K03` | `tercapai` | `A3=0`, `A4=0` | `A3==0, A4==0` |
| `K04` | `tercapai` | `A5=4,00e-15`, `A6=2,22e-15` | `A5<=1e-9, A6<=1e-12` |
| `K05` | `tercapai` | `A7=2,22e-16`, `A8=0`, `A9=0`, `A10=0` | `<=1e-12, <=1e-9, 0, 0` |
| `K06` | `tercapai` | `H1=0`, `H2=0,9653` | `H1==0 & H2>=0,95` |
| `K07` | `tercapai` | `H3=1,0`, `H4=0,9905`, `H5=0,9827` | `>=0,99, >=0,97, >=0,97` |
| `K08` | `belum tercapai` | `H6_viol=0`, `H7_viol=572` | `0` pelanggaran |
| `K09` | `tercapai` | `ident_viol=0`, `mono_prop=1,0` (`1.672/1.672`) | `0` & `>=0,90` |
| `K10` | `tercapai` | `prop=0,9991`, `exceptions=1` | `>= 0,99` |
| `K11` | `tercapai` | `H10_viol=0`, `A10=0` | `0` pelanggaran |
| `K12` | `tercapai` | `branches=24`, `main_claim_failed=false` | `24` cabang & 0 gagal |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | `3` probe lulus |
| `K14` | `tercapai` | Paritas `a0ebf074a8025e44`, checksum `ef1071e8b7460799` | Paritas & `spec_sha256` cocok |

## 8. Deviasi & Pencarian Keunikan

- **Deviasi 1 (`meta.json`):** Prompt menyebut `session: "g"` pada contoh `meta.json`; diperbaiki menjadi `"session": "j"`.
- **Errata `F-03`:**
  - *(a) Ganti nama berkas:* dokumen diganti namanya dari `day022j_quant_piaohao-migration.md` (sisa templat) menjadi `day022j_quant_piaohao-diamond.md` via `git mv` beserta seluruh tautannya.
  - *(b) Perbaikan bug `H8` (`internal/eval/eval.go:352`):* implementasi awal memeriksa `SStar[pi] < SStar[pi-1] - 1e-12` (nondecreasing), padahal `SPEC.md` menuntut monotonitas dalam $\pi$ dan pada model Diamond–Dybvig $s^*$ menurun tegas terhadap $\pi$ pada `1.672/1.672` kelompok (`max(s*[pi] - s*[pi-1]) = -3,86e-5`). Arah perbandingan diperbaiki ke nonincreasing (`>`), sehingga `mono_prop = 1,0` dan `H8`/`K09` menjadi `tercapai` (`13/14 tercapai`, `grid_checksum_fnv1a` tetap `ef1071e8b7460799`).
  - *(c) Verifikasi `H7` (dugaan hipotesis yang meleset, bukan bug):* seluruh `572` pelanggaran berasal dari tepat `286` konfigurasi `W = 0, n_e = 0` (setiap konfigurasi melanggar syarat `EQ_NONE_STRICT` sekaligus `MX_INDIFFERENT` karena `wait(0) = R > 0 = run(1)` memberi `EQ_UNIQ_NORUN` dan `g(q) = -R(1-q)^{n_p-1} < 0` memberi `MX_NONE`); seluruh `1.078/1.078` konfigurasi `W = 0, n_e >= 1` lolos `0` pelanggaran. `H7`/`K08` tetap `belum tercapai` secara jujur.
  - *(d) `MX_SKIP_NO_PATIENT` (`hits = 0`):* didokumentasikan secara resmi sebagai tak terjangkau pada grid karena `grid.go:158` mengiterasi `ne in [0, N-1]` (`n_p = N - n_e >= 1`), dan tetap diverifikasi unit-test di `selftest_test.go`.
- **Pencarian keunikan:** `grep -rilE "diamond|dybvig|bank run|sunspot|sequential service|layanan berurutan"` tidak menemukan proyek Q32 Diamond–Dybvig sebelumnya di repo.

## 9. Landasan Teori & Pemetaan Fungsi (`20` Butir Unik)

1. **Kapasitas likuidasi jangka pendek (`CapacityW`, `CapacityWInteger`):** Jumlah maksimum penarik penuh adalah $W = \lfloor NL/c_1 + 10^{-12}\rfloor$, diverifikasi terhadap pencarian bilangan bulat terbesar $W c_1 \le NL$.
2. **Pembayaran layanan berurutan (`RunPayoff`):** Penarik memperoleh janji penuh $c_1$ apabila $w \le W$ (`PAY_RUN_FULL`) dan dibagi pro-rata $c_1 W / w$ bila melampaui kapasitas (`PAY_RUN_PRORATA`).
3. **Pembayaran penunggu jangka panjang (`WaitPayoff`):** Penunggu menerima bagian sisa aset bertumbuh $(N - w c_1/L)R/(N-w)$ bila $w \le W$ (`PAY_WAIT_POS`), nol bila likuidasi habis (`PAY_WAIT_ZERO`), dan tak terdefinisi jika $w = N$ (`PAY_WAIT_UNDEFINED`).
4. **Klasifikasi rezim kapasitas (`ClassifyRegime`):** Memisahkan ruang kontrak menjadi tanpa kapasitas (`RG_NOCAP`), kapasitas parsial (`RG_PARTIAL`), dan likuid penuh (`RG_FULL`).
5. **Syarat ekuilibrium Nash simetris (`ClassifyConfig`):** Hitungan penarik sabar $k$ adalah ekuilibrium jika pemain yang menarik tak ingin menyimpang ke menunggu dan pemain yang menunggu tak ingin menyimpang ke menarik.
6. **Pemisahan ekuilibrium ketat vs lemah (`isEqCount`):** Memakai margin $10^{-12}$ membedakan ekuilibrium ketat dari kasus seri (`EQ_TIE_WEAK_ONLY`), seperti pengecualian batas `N04_C00_R08_L06_ne03`.
7. **Kesetaraan hitungan terhadap profil penuh (`EnumerateProfiles2N`):** Karena permainan bersifat anonim, setiap hitungan $k$ mewakili tepat $\binom{n_p}{k}$ profil strategi murni pada enumerasi penuh $2^{n_p}$.
8. **Syarat tertutup run penuh dan tanpa-run (`runCell`):** Run penuh $k = n_p$ bersifat lemah jika dan hanya jika $\text{run}(N) \ge \text{wait}(N-1)$, sedangkan tanpa-run $k = 0$ setara $\text{wait}(n_e) \ge \text{run}(n_e+1)$.
9. **Keunikan tanpa-run pada likuid penuh (`EvaluateAll`):** Saat $L = 1$ dan $c_1 = 1$, kapasitas $W = N$ menghilangkan risiko pro-rata sehingga `{0}` menjadi satu-satunya ekuilibrium ketat.
10. **Pengecualian $n_e = 0$ pada rezim $W = 0$ (`ClassifyConfig`):** Meskipun $W = 0$ meniadakan pembayaran bagi $w \ge 1$, pada $n_e = 0$ posisi $k = 0$ tetap memberi $\text{wait}(0) = R > 0$, menghasilkan `EQ_UNIQ_NORUN`.
11. **Indiferensi penuh saat $w \ge 1 > W = 0$ (`SolveMixed`):** Untuk $W = 0$ dan $n_e \ge 1$, seluruh strategi memberi nol sehingga $g(q) \equiv 0$ (`MX_INDIFFERENT`).
12. **Polinom ekuilibrium campuran simetris (`SolveMixed`):** Peluang acak $q \in (0, 1)$ menyamakan nilai harapan menarik dan menunggu via bobot Binomial $\binom{n_p-1}{j} q^j (1-q)^{n_p-1-j}$.
13. **Pencarian akar campuran berurut (`SolveMixed`):** Pemindaian 401 titik ditambah 60 langkah bisection ketat (`gmid == 0` ditangani eksak) menemukan hingga banyak akar (`MX_ONE`, `MX_MANY`) dengan residu $< 10^{-14}$.
14. **Konservasi sumber daya bank (`AvgPayoff`):** Total pembayaran ke seluruh deposan tidak pernah melampaui $N R$ di seluruh 117.612 konfigurasi (`A8`).
15. **Harapan ex-ante atas tipe awal (`sunspot.Evaluate`):** Menggunakan distribusi $\text{Binomial}(N, \pi)$ untuk $n_e \in \{0 \dots N\}$ menghitung nilai harapan bank pada ekuilibrium terbaik $V_0$ dan terburuk $V_1$.
16. **Ambang sunspot penentu partisipasi (`sunspot.Evaluate`):** Bank tetap dipilih secara ex-ante selama probabilitas sunspot $s < s^* = (V_0 - 1)/(V_0 - V_1)$ pada cabang `S_THRESH`.
17. **Penurunan $s^*$ terhadap probabilitas awal $\pi$ (`EvaluateAll`):** Meningkatnya $\pi$ menaikkan likuidasi dini yang tak terhindarkan, menurunkan $V_0$ dan memperkecil batas toleransi sunspot $s^*$.
18. **Pengaruh berlawanan $R$, $c_1$, dan $L$ (`EvaluateAll`):** Imbal hasil $R$ dan nilai likuidasi $L$ memperluas daerah tanpa-run, sedangkan janji jangka pendek $c_1$ mempersempit kapasitas $W$ dan memicu kerapuhan.
19. **Pelacakan cakupan cabang terstruktur (`Tracker`, `MergeTrackers`):** Setiap keputusan bercabang dicatat per pekerja dalam larik tetap dan digabungkan secara deterministik untuk audit keterjangkauan 24 cabang.
20. **Invarian penamaan dan urutan eksekusi (`RunGrid`, `ComputeGridChecksum`):** Pengacakan urutan sel melalui `SplitMix64` $\to$ `xoshiro256++` dan pengurutan ulang berdasarkan ID menjamin `grid_checksum_fnv1a` bit-identik.

## 10. Kesimpulan

Studi **Piaohao (`day022j`)** menunjukkan secara eksak bahwa klasifikasi bercabang berbasis hitungan penarik $k$ identik 100% dengan enumerasi profil penuh $2^{n_p}$ untuk $N \le 8$. Ekuilibrium tanpa-run unik mendominasi kontrak berlikuiditas tinggi ($L=1, c_1=1$), ekuilibrium run ketat hadir pada `96,53%` konfigurasi, dan ketika koordinasi sunspot mungkin terjadi, bank tetap menarik secara ex-ante selama probabilitas sunspot $s$ di bawah ambang $s^*$ (rata-rata `0,6443` pada `22.669` kasus `S_THRESH`, menurun seiring naiknya $\pi$).

## 11. Jejak Bukti

- **Kode sumber:** `projects/go/day022j_piaohao_diamond/` (`go.mod`, `SPEC.md`, `meta.json`, `README.md`, `cmd/piaohao/main.go`, `internal/{rng,branches,bank,regime,equilibrium,mixed,sunspot,grid,eval,ioout}`, `selftest_test.go`).
- **Keluaran biner:** `outputs/day022j/results.json` (`13 KB`), `outputs/day022j/grid.csv.gz` (`316.625` byte, SHA-256 `dbddf265378ae28906adcb7ed0927eaad3d0518408cc7408ad2b013da8b55bcd`), `outputs/day022j/configs.csv.gz` (`709.516` byte, SHA-256 `7b96159ce8989c35b58ea7b5f50c97b2e9916ee1f3992f41d4a1b00d6e4c5062`).
- **Verifikasi:** `go test ./...` (`0,36s`), `go vet ./...` (bersih), `go test -race ./...` (`1,70s`), `--check-parity` (`a0ebf074a8025e44`), dua full run identik (`ef1071e8b7460799`, `3,805 s`, RSS `65,03 MB`).
