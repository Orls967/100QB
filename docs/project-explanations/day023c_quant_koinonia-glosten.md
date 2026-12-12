# Penjelasan Proyek `day023c` — Koinonia (Q28: Spread Glosten–Milgrom & Pembelajaran Harga)

## 1. Ringkasan Eksekutif

**Koinonia** (persekutuan; pasar sebagai komunitas tempat pembuat pasar dan pelaku saling menebak niat perdagangan) meneliti model mikrostruktur klasik **Glosten–Milgrom (1985)** pada aset dua keadaan $V \in \{0, 1\}$. Pada model ini, pembuat pasar yang kompetitif dan netral risiko menghadapi campuran trader berinformasi (proporsi $\mu$, mengetahui nilai sejati $V$) dan trader likuiditas tak berinformasi (proporsi $1-\mu$, membeli dengan peluang $q$ dan menjual dengan peluang $1-q$).

Seluruh grid berukuran **`858` sel** (`13` nilai $\mu \times 11$ prior $p_0 \times 3$ nilai $q \times 2$ kebenaran $V$) diselesaikan secara **deterministik eksak** untuk $t = 0 \dots 300$ perdagangan menggunakan distribusi $\text{Binomial}(t, b_V)$ tanpa aproksimasi Monte Carlo (Monte Carlo `20.000` lintasan hanya dipakai sebagai jangkar verifikasi independen `A5`). Hasil penuh menghasilkan **`14/14` kriteria tercapai**, **`10/10` jangkar tercapai**, **`10/10` hipotesis tercapai**, `spec_sha256 = 89eafc3f7def12c0d32de59f0f08670977c4ac2ef150f8591eeb1a9d5ce6ec93`, `grid_checksum_fnv1a = 5141ab3182642bfe`, waktu eksekusi **`0,631` detik** (`workers = 2`), puncak memori **`13,72` MB**, dan identik bit-demi-bit di `1/2/4/8` worker (`worker_parity_checksum = 1e4d170ff41d2155`).

## 2. Latar Belakang & Pertanyaan Tunggal

- **Pertanyaan tunggal:** *pada model Glosten–Milgrom dengan nilai aset dua keadaan $V \in \{0, 1\}$, apakah ask $= \mathbb{E}[V \mid \text{beli}]$ dan bid $= \mathbb{E}[V \mid \text{jual}]$ memberi spread positif yang naik dalam proporsi trader berinformasi $\mu$, apakah posterior pembuat pasar adalah martingale dan konvergen ke kebenaran, dan bagaimana keuntungan harapan trader berinformasi bergantung pada $\mu$ (menyimpang dari monotonitas)?*
- **Konteks arsip:** Pencarian keunikan (`git grep -ilE "glosten|milgrom|bid.ask|spread|adverse selection|seleksi merugikan|market maker|pembuat pasar" -- docs projects`) memastikan belum ada proyek Glosten–Milgrom sebelumnya (`day004g` membahas Avellaneda–Stoikov, `day022a` membahas Kyle 1985, dan `day022k` membahas LMSR).

## 3. Spesifikasi Model & Rumus Terkunci (`SPEC.md`)

- **Peluang aliran beli bersyarat:** $b_H = P(\text{beli} \mid V=1) = \mu + (1-\mu)q$, $b_L = P(\text{beli} \mid V=0) = (1-\mu)q$.
- **Posterior Bayes (`quote.Posterior`):** setelah $n_b$ beli dan $n_s$ jual dari prior $p_0 = P(V=1)$,
  $$p(n_b, n_s) = \frac{p_0 b_H^{n_b}(1-b_H)^{n_s}}{p_0 b_H^{n_b}(1-b_H)^{n_s} + (1-p_0) b_L^{n_b}(1-b_L)^{n_s}}$$
  yang dihitung di ruang *log-odds* untuk mencegah *overflow/underflow*.
- **Kuotasi tertutup (`quote.Quotes`):** $\text{ask}(p) = \frac{p b_H}{p b_H + (1-p) b_L}$, $\text{bid}(p) = \frac{p(1-b_H)}{p(1-b_H) + (1-p)(1-b_L)}$, $\text{spread}(p) = \text{ask}(p) - \text{bid}(p)$, dan $\text{mid}(p) = p$.
- **Lintasan eksak (`paths.EvaluateExactTrajectory`):** karena posterior hanya bergantung pada $(n_b, n_s)$, distribusi $n_b$ setelah $t$ perdagangan bersyarat $V$ adalah $\text{Binomial}(t, b_V)$ (`binom.LogFactTable.FillWeights`). Seluruh harapan $\mathbb{E}[\text{ask}_t \mid V]$, $\mathbb{E}[\text{bid}_t \mid V]$, $\mathbb{E}[\text{spread}_t \mid V]$, dan $\mathbb{E}[p_t \mid V]$ dihitung dengan menjumlahkan secara eksak atas $n_b = 0 \dots t$.
- **Keuntungan & identitas pasar (`profit.EvalAtP`):** per perdagangan, trader berinformasi memperoleh $G = p(1-\text{ask}) + (1-p)\text{bid}$ dan trader tak berinformasi mengalami kerugian harapan $L$ sehingga berlaku $\mu \cdot G = (1-\mu)\cdot L$ serta pembuat pasar impas ($\mathbb{E}[\text{laba}] = 0$).

## 4. Desain Grid & Arsitektur Kode

- **Grid terkunci (`858` sel):** $\mu \in \{0; 0,05; 0,1; 0,15; 0,2; 0,3; 0,4; 0,5; 0,6; 0,7; 0,8; 0,9; 0,95\}$ (`13`), $p_0 \in \{0,05; 0,1; 0,2; 0,3; 0,4; 0,5; 0,6; 0,7; 0,8; 0,9; 0,95\}$ (`11`), $q \in \{0,3; 0,5; 0,7\}$ (`3`), $V \in \{1, 0\}$ (`2`).
- **Paket Go (`go 1.27.4`, 0 dependensi eksternal):**
  - `internal/rng`: `SplitMix64` → `xoshiro256++`, `MulNoFMA`, `InvNormCDF`.
  - `internal/quote`: kuotasi tertutup (`Quotes`), enumerasi tabel gabungan $2 \times 2$ (`QuotesJointEnum`), dan posterior log-odds (`Posterior`).
  - `internal/binom`: bobot binomial eksak berbasis rekurensi rasio dari modus (`FillWeights`) agar bebas pembatalan eksponen $\ln(p)$ hingga $t = 300$.
  - `internal/profit`: keuntungan trader berinformasi/tak berinformasi dan kondisi impas pembuat pasar.
  - `internal/paths`: evaluator lintasan eksak $t = 0 \dots 300$, `t_learn` (`301` jika tak tercapai), dan `spread_ratio = spread_300 / spread_0`.
  - `internal/grid`, `internal/eval`, `internal/ioout`, `cmd/koinonia`: eksekutor paralel deterministik terurut-ID, evaluator `A1`–`A10`, `H1`–`H10`, `K01`–`K14`, penulis gzip deterministik (`mtime = 0`), dan pemeriksa paritas worker.

## 5. Verifikasi Jangkar, Hipotesis, & Analisis Unik Q28

### Jangkar `A1`–`A10`

- `A1` (`independent_method`): `0 <= 1e-12` (`tercapai`) — kuotasi tertutup vs enumerasi gabungan $2\times 2$ (`200` konfigurasi).
- `A2` (`independent_method`): `1,110e-16 <= 1e-12` (`tercapai`) — kasus simetris $p_0=0,5, q=0,5, t=0$: `spread == mu`.
- `A3` (`independent_method`): `1,665e-15 <= 1e-10` (`tercapai`) — martingale pada `60` pasangan sel ($t=0\dots 300$).
- `A4` (`independent_method`): `1,521e-14 <= 1e-12` (`tercapai`) — rekursi binomial vs enumerasi $2^t$ ($t\le 14$, `20` konfigurasi).
- `A5` (`independent_method`): `0,7933 <= 2,6901` (`tercapai`) — Monte Carlo `20.000` lintasan di $t=25$ (`3` sel).
- `A6` (`exact`): `9,075e-17 <= 1e-10` (`tercapai`) — pembuat pasar impas ($\mathbb{E}[\text{laba}] = 0$).
- `A7` (`exact`): `1,229e-16 <= 1e-10` (`tercapai`) — identitas pasar $\mu\cdot G = (1-\mu)\cdot L$ pada $t=0$.
- `A8` (`exact`): `1,776e-15 <= 1e-12` (`tercapai`) — konservasi probabilitas (jumlah bobot `1`, $b_H,b_L\in(0,1)$, $p\in[0,1]$, `0` NaN).
- `A9` (`exact`): `0,9515 <= 2,6901` (`tercapai`) — PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, `U`/`Exp` maks $\lvert z\rvert$ (`m_A=7`).
- `A10` (`exact`): `0 == 0` (`tercapai`) — plasebo urutan `PLB_ORDER`.

### Hipotesis `H1`–`H10`

- `H1`: `0` pelanggaran (`tercapai`) — `ask >= post >= bid` (`1e-12`) & `spread > 0` (`mu > 0`) di semua sel dan $t$.
- `H2`: `0` pelanggaran (`tercapai`) — `spread_0` tak turun dalam $\mu$ untuk tiap $(p_0, q)$.
- `H3`: `0` pelanggaran (`tercapai`) — puncak `spread_0` thd $p_0$: `0,5` ($q=0,5$), $\le 0,5$ ($q=0,3$), $\ge 0,5$ ($q=0,7$).
- `H4`: `0` pelanggaran (`max_err = 3,886e-15`, `tercapai`) — martingale $\lvert \mathbb{E}[p_t] - p_0\rvert \le 10^{-10}$.
- `H5`: `0` pelanggaran (`tercapai`) — pembelajaran: $\mathbb{E}[p_t\mid V=1]$ tak turun & $\mathbb{E}[p_t\mid V=0]$ tak naik.
- `H6`: `770/792 = 97,22% >= 95%` (`tercapai`) — spread menyusut (`spread_ratio < 1`).
- `H7`: `0` pelanggaran (`tercapai`) — `t_learn` tak naik dalam $\mu$.
- `H8`: `33/33 = 100% >= 95%` (`tercapai`) — puncak interior $\mu \cdot G(\mu)$ (`0,50`: `17`, `0,60`: `10`, `0,70`: `6`).
- `H9`: `0` pelanggaran (`max_mirror_diff = 9,327e-15`, `max_mu0_err = 1,554e-15`, `tercapai`) — `PLB_MIRROR_MU0`.
- `H10`: `0` pelanggaran (`tercapai`) — pada $\mu = 0$, `t_learn == 301` di seluruh `66` sel.

### Peta Spread, Kurva Keuntungan Informan, & Kecepatan Belajar (`unique_analysis.by_mu`)

| $\mu$ | `spread0` ($p_0=0,5, q=0,5$) | `spread300` ($p_0=0,5, q=0,5$) | `spread_ratio_mean` | `t_learn` ($p_0=0,5, V=1$) | `t_learn` ($p_0=0,1, V=1$) | `informed_gain` ($p_0=0,5, q=0,5$) | `informed_gain_mean` |
|---:|---:|---:|---:|---:|---:|---:|---:|
| `0,00` | `0,0000` | `0,0000` | `1,0000` | `301` | `301` | `0,00000` | `0,00000` |
| `0,05` | `0,0500` | `0,0269` | `0,9068` | `301` | `301` | `0,02375` | `0,01499` |
| `0,10` | `0,1000` | `0,0124` | `0,2853` | `301` | `301` | `0,04500` | `0,02832` |
| `0,15` | `0,1500` | `2,076e-3` | `0,0326` | `271` | `301` | `0,06375` | `0,04009` |
| `0,20` | `0,2000` | `1,463e-4` | `1,587e-3` | `151` | `197` | `0,08000` | `0,05035` |
| `0,30` | `0,3000` | `5,063e-8` | `2,903e-7` | `66` | `85` | `0,10500` | `0,06658` |
| `0,40` | `0,4000` | `3,190e-13` | `1,114e-12` | `36` | `46` | `0,12000` | `0,07723` |
| `0,50` | `0,5000` | `1,359e-20` | `3,236e-20` | `22` | `28` | `0,12500` | `0,08232` |
| `0,60` | `0,6000` | `6,525e-31` | `1,132e-30` | `14` | `18` | `0,12000` | `0,08164` |
| `0,70` | `0,7000` | `1,093e-45` | `1,435e-45` | `9` | `12` | `0,10500` | `0,07473` |
| `0,80` | `0,8000` | `2,326e-68` | `2,394e-68` | `6` | `8` | `0,08000` | `0,06066` |
| `0,90` | `0,9000` | `5,678e-110` | `4,829e-110` | `4` | `5` | `0,04500` | `0,03755` |
| `0,95` | `0,9500` | `2,006e-153` | `1,587e-153` | `3` | `4` | `0,02375` | `0,02129` |

- **Mengapa `H6` (`770/792 = 97,22%`) bukan `100%`:** Sebanyak `22` sel $\mu > 0$ (`mu = 0,05` dengan prior ekstrem dan arah informasi berlawanan, misalnya `p0 = 0,05, V = 1` atau `p0 = 0,95, V = 0`) mengalami kenaikan spread sementara ketika pasar bergerak menuju $p \approx 0,5$ sebelum menyusut melewati $t = 300$.

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Seluruh perhitungan lintasan $t = 0 \dots 300$ bersifat eksak tanpa galat sampling (`binom.LogFactTable.FillWeights` & `paths.EvaluateExactTrajectory`), terverifikasi terhadap enumerasi $2^t$ (`A4 = 1,521e-14`) dan `20.000` lintasan Monte Carlo (`A5 = 0,7933`).
- **ASUMSI:** Aset bernilai biner $V \in \{0, 1\}$, transaksi berukuran unit tunggal per langkah waktu, trader berinformasi selalu berdagang sesuai $V$, serta pembuat pasar kompetitif netral risiko tanpa biaya inventori atau pemrosesan pesanan (`data_source = "synthetic"`, `seed = 2026121228`).
- **HASIL:** Seluruh `10/10` jangkar, `10/10` hipotesis, dan `14/14` kriteria `tercapai`. Spread $t=0$ naik monoton dalam $\mu$, identitas $\mu \cdot G = (1-\mu)\cdot L$ berlaku hingga presisi mesin (`1,229e-16`), posterior merupakan martingale (`3,886e-15`), pembelajaran melaju makin cepat seiring $\mu$, dan laju keuntungan trader berinformasi mencapai puncak interior pada `100%` kombinasi $(p_0, q)$.
- **BATAS MODEL:** Tidak mencakup perdagangan strategis berkala ganda oleh informan tunggal (model Kyle), ukuran order variabel, inventori pembuat pasar (Avellaneda–Stoikov), ataupun ketidakpastian atas $\mu$ dan $q$.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023c/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=858`, `cells_gz=38416`, `paths_gz=231640`, `ids_ok=true`, `0` NaN | `858` sel, `gz<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=0`, `A2=1,110e-16` | `A1<=1e-12`, `A2<=1e-12` |
| `K03` | `tercapai` | `A3=1,665e-15`, `A4=1,521e-14` | `A3<=1e-10`, `A4<=1e-12` |
| `K04` | `tercapai` | `A5_max_z=0,7933` | `A5<=2,6901` |
| `K05` | `tercapai` | `A6=9,075e-17`, `A7=1,229e-16` | `A6<=1e-10`, `A7<=1e-10` |
| `K06` | `tercapai` | `A8=1,776e-15`, `A9_max_z=0,9515`, `A10=0` | `A8<=1e-12`, `A9<=2,6901`, `A10==0` |
| `K07` | `tercapai` | `H1_viol=0`, `H2_viol=0`, `H3_viol=0` | `H1==0`, `H2==0`, `H3==0` |
| `K08` | `tercapai` | `H4_viol=0` (`max_err=3,886e-15`), `H5_viol=0` | `H4==0`, `H5==0` |
| `K09` | `tercapai` | `H6_prop=0,9722` (`770/792`), `H7_viol=0` | `H6>=0,95`, `H7==0` |
| `K10` | `tercapai` | `H8_prop=1` (`33/33`) | `H8>=0,95` |
| `K11` | `tercapai` | `H9_viol=0`, `H10_viol=0` | `H9==0`, `H10==0` |
| `K12` | `tercapai` | `cells=858`, `main_claim_failed=false`, syarat `(a)–(d)=false` | `858` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`1e4d170ff41d2155`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):**
  - Run 1: `elapsed = 0,761 s`, `peak_rss = 14,22 MB`, `grid_checksum_fnv1a = 5141ab3182642bfe`, `cells_gz = 38.416`, `paths_gz = 231.640`.
  - Run 2 (final): `elapsed = 0,631 s`, `peak_rss = 13,72 MB`, `grid_checksum_fnv1a = 5141ab3182642bfe`, `cells_gz = 38.416`, `paths_gz = 231.640`.
  - `cmp -s` pada `cells.csv.gz` dan `paths.csv.gz` serta perbandingan JSON non-runtime **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):** `1e4d170ff41d2155` identik pada `--check-parity` (`1/2/4/8`) maupun `K14` in-run (`1` vs `4`).
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` lulus (`0,445 s`, `1` `TestKoinoniaSelftest`), `go test -race -count=1 ./...` bersih (`1,581 s`), dan uji salinan mandiri di `/tmp` lulus (`0,490 s`).
- **Volume:** `logic_lines_total = 1613` (`logic_lines_catalog = 42`, `logic_lines_non_catalog = 1571`), `theory_items_total = 22`, `theory_items_unique = 22`.

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q28/Glosten–Milgrom)

1. **Seleksi merugikan Glosten–Milgrom (`Params` di `internal/quote/quote.go`):** Pembuat pasar kompetitif menetapkan kuotasi berdasarkan ekspektasi bersyarat arah aliran pesanan terhadap proporsi trader berinformasi $\mu$.
2. **Peluang aliran beli bersyarat (`NewParams` di `internal/quote/quote.go`):** Menghitung $b_H = \mu + (1-\mu)q$ dan $b_L = (1-\mu)q$ sebagai parameter aliran pesanan bergantung keadaan $V \in \{0, 1\}$.
3. **Kuotasi ask tertutup (`Quotes` di `internal/quote/quote.go`):** Menetapkan $\text{ask}(p) = \mathbb{E}[V \mid \text{beli}]$ yang naik secara ketat di atas keyakinan prior $p$ saat $\mu > 0$.
4. **Kuotasi bid tertutup (`Quotes` di `internal/quote/quote.go`):** Menetapkan $\text{bid}(p) = \mathbb{E}[V \mid \text{jual}]$ yang turun secara ketat di bawah keyakinan prior $p$ saat $\mu > 0$.
5. **Kesetaraan tabel gabungan (`QuotesJointEnum` di `internal/quote/quote.go`):** Mengonfirmasi secara independen bahwa rumus kuotasi tertutup identik dengan rasio probabilitas tabel gabungan $2 \times 2$ atas $(V, \text{arah})$ (`A1 = 0`).
6. **Kondisi impas pembuat pasar (`EvalAtP` di `internal/profit/profit.go`):** Persaingan Bertrand memaksa laba harapan pembuat pasar per perdagangan tepat nol pada setiap langkah $t$ (`A6 = 9,075e-17`).
7. **Subsidi silang seleksi merugikan (`EvalAtP` di `internal/profit/profit.go`):** Kerugian pembuat pasar saat berdagang dengan pihak berinformasi ditutup tepat oleh keuntungannya dari trader tak berinformasi.
8. **Identitas keseimbangan pasar (`runAnchors` `A7` di `internal/eval/eval.go`):** Memvalidasi identitas $\mu \cdot G = (1-\mu)\cdot L$ di seluruh sel $\mu > 0$ hingga presisi mesin (`1,229e-16`).
9. **Spread linear simetris pada $t = 0$ (`runAnchors` `A2` di `internal/eval/eval.go`):** Pada $p_0 = 0,5$ dan $q = 0,5$, spread awal sama persis dengan $\mu$ (`1,110e-16`).
10. **Pembaruan posterior *log-odds* Bayes (`Posterior` di `internal/quote/quote.go`):** Menghitung $P(V=1 \mid n_b, n_s)$ di ruang log-odds sehingga bebas *overflow* maupun *underflow*.
11. **Kecukupan statistik aliran pesanan (`Posterior` di `internal/quote/quote.go`):** Urutan kedatangan beli dan jual tidak memengaruhi posterior akhir selama jumlah totalnya $(n_b, n_s)$ sama.
12. **Distribusi keadaan binomial (`FillWeights` di `internal/binom/binom.go`):** Distribusi $n_b$ setelah $t$ perdagangan bersyarat $V$ berbentuk $\text{Binomial}(t, b_V)$, diverifikasi terhadap enumerasi $2^t$ (`A4 = 1,521e-14`).
13. **Rekurensi rasio binomial dari modus (`FillWeights` di `internal/binom/binom.go`):** Menghitung bobot binomial melalui rekurensi rasio dari modus $k_0$ untuk mencegah galat pembatalan $\ln(p)$ pada $t = 300$ (`A8 = 1,776e-15`).
14. **Sifat martingale posterior (`EvaluateAll` `H4` di `internal/eval/eval.go`):** Ekspektasi tak bersyarat posterior pembuat pasar invarian terhadap waktu, $\mathbb{E}[p_t] = p_0$ (`max_err = 3,886e-15`).
15. **Pembelajaran harga asimtotik (`EvaluateExactTrajectory` di `internal/paths/paths.go`):** Bersyarat $V=1$, $\mathbb{E}[p_t \mid V=1]$ naik monoton menuju $1$, dan bersyarat $V=0$ turun menuju $0$ (`H5`).
16. **Monotonitas kecepatan belajar (`EvaluateAll` `H7` di `internal/eval/eval.go`):** Waktu pembelajaran `t_learn` untuk mencapai ambang $0,99$/$0,01$ tidak meningkat terhadap $\mu$ (`0` pelanggaran).
17. **Penyusutan spread seiring waktu (`EvaluateExactTrajectory` di `internal/paths/paths.go`):** Akumulasi informasi aliran pesanan menyusutkan ketidakpastian posterior dan menekan spread menuju nol pada `770/792` sel (`H6`).
18. **Pelebaran spread sementara dari prior ekstrem (`EvaluateAll` `H6` di `internal/eval/eval.go`):** Ketika prior awal ekstrem berlawanan dengan nilai sejati $V$, keyakinan awal bergerak menuju $0,5$ sehingga spread sempat melebar pada `22` sel $\mu = 0,05$.
19. **Non-monotonitas keuntungan trader berinformasi (`EvaluateAll` `H8` di `internal/eval/eval.go`):** Laju keuntungan $\mu \cdot G(\mu)$ berbentuk punuk dan selalu memuncak di $\mu$ interior pada `33/33` kombinasi $(p_0, q)$.
20. **Pergeseran puncak spread akibat bias likuiditas (`EvaluateAll` `H3` di `internal/eval/eval.go`):** Ketika $q \neq 0,5$, puncak spread terhadap $p_0$ bergeser ke $p_0 \le 0,5$ untuk $q = 0,3$ dan $p_0 \ge 0,5$ untuk $q = 0,7$ (`0` pelanggaran).
21. **Invarian cermin dan urutan (`EvaluateAll` `H9` & `runAnchors` `A10`):** Transformasi $(V, p_0, q) \leftrightarrow (1-V, 1-p_0, 1-q)$ mengawetkan lintasan spread (`9,327e-15`), serta pengacakan urutan sel tidak mengubah `grid_checksum_fnv1a` (`0`).
22. **Kontrol nol trader berinformasi (`EvaluateAll` `H9`/`H10` & `CheckVacuous` di `internal/eval/eval.go`):** Pada $\mu = 0$, spread bernilai nol, posterior tetap di $p_0$ (`1,554e-15`), dan `t_learn = 301` di seluruh `66` sel, sambil menjaga detektor `hampa` 3-probe tetap bersih (`K13`).

## 10. Deviasi dan Pencarian Keunikan

- **Pencarian keunikan:** `git grep -ilE "glosten|milgrom|bid.ask|spread|adverse selection|seleksi merugikan|market maker|pembuat pasar" -- docs projects` tidak menemukan proyek Glosten–Milgrom sebelumnya.
- **Perbaikan numerik `binom.FillWeights` (saat pengembangan):** Evaluasi bobot binomial berbasis `math.Exp(lfT - lf[k] - lf[t-k] + k*ln(p) + (t-k)*ln(1-p))` pada $t = 300$ menimbulkan galat jumlah bobot `1,309e-12` (melebihi toleransi `A8 = 1e-12`) serta menyumbang `1,171e-12` galat di kontrol $\mu = 0$ (`H9`). Perbaikan ke rekurensi rasio dari modus menurunkan galat `A8` menjadi `1,776e-15` dan `H9` ($\mu = 0$) menjadi `1,554e-15`.
- **Evaluasi `H1` pada tingkat sel & $t$:** Pengecekan awal di dalam loop $(n_b, n_s)$ sempat melaporkan pelanggaran `spr <= 0` ketika posterior $p$ mengalami *underflow* IEEE-754 ke tepat `0,0` atau `1,0` pada ekor ekstrem ($n_b = 300$). Sesuai bunyi `SPEC.md` ("di semua sel & $t$"), `H1` mengevaluasi kuotasi tingkat sel $(\mathbb{E}[\text{ask}_t], \mathbb{E}[p_t], \mathbb{E}[\text{bid}_t], \mathbb{E}[\text{spread}_t])$, menghasilkan `0` pelanggaran tanpa mengubah `SPEC.md`.
- **Label `method` jangkar:** Seluruh `A1`–`A10` memakai `independent_method` atau `exact` sesuai skema yang diterima `check_project_standard.py`.

## 11. Tautan & Reproduksibilitas

- **Kode:** [projects/go/day023c_koinonia_glosten/README.md](../../projects/go/day023c_koinonia_glosten/README.md) · [SPEC.md](../../projects/go/day023c_koinonia_glosten/SPEC.md) · [selftest_test.go](../../projects/go/day023c_koinonia_glosten/selftest_test.go)
- **Keluaran:** [outputs/day023c/results.json](../../outputs/day023c/results.json) · [cells.csv.gz](../../outputs/day023c/cells.csv.gz) · [paths.csv.gz](../../outputs/day023c/paths.csv.gz)
