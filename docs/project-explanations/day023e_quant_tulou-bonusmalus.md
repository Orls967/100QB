# Penjelasan Proyek `day023e` — Tulou (Q37: Sistem Bonus–Malus, Relativitas Optimal, & Efisiensi Loimaranta)

## 1. Ringkasan Eksekutif

**Tulou** (rumah bundar komunal Hakka tempat banyak keluarga berbagi satu struktur bertingkat) memodelkan sistem **bonus–malus** asuransi dengan kelas premi $c \in \{0, \dots, S\}$ yang dibagi bersama oleh pemegang polis berfrekuensi klaim $\lambda \sim \text{Gamma}(a, \text{rata-rata } m)$. Setiap tahun tanpa klaim ($N = 0$) menurunkan kelas sebesar $1$ hingga batas $0$, sedangkan $N = n \ge 1$ klaim menaikkan kelas sebesar $kn$ hingga batas atas $S$.

Seluruh **`570` sel** (`480` sel $\lambda$, `72` sel portofolio, `18` sel plasebo `k = 0`) dievaluasi secara deterministik melalui eliminasi Gauss pivot parsial dan kuadratur Simpson `2.001` simpul dalam koordinat bebas singularitas $u = \sqrt{\lambda}$. Hasil penuh mencatat **`12/14` kriteria tercapai** dan **`2/14` `belum tercapai`** secara jujur (`K09` & `K12` karena `H6 = 13/18 = 72,22% < 75%`), `10/10` jangkar tercapai, `spec_sha256 = 2a26a820eea1a9c8e01bdb37aec0cacfebd3f3d609b73dc2670dae9f650f3cc9`, `grid_checksum_fnv1a = 6bf85e4de1636976`, waktu eksekusi **`0,180` detik** (`workers = 2`), puncak memori **`9,38` MB**, dan identik di `1/2/4/8` worker (`worker_parity_checksum = 50ee5aee995b4c2d`).

## 2. Latar Belakang & Pertanyaan Tunggal

- **Pertanyaan tunggal:** *pada sistem bonus-malus dengan kelas `0..S` (bebas klaim turun satu kelas, tiap klaim naik `k` kelas, batas atas `S`) dan klaim Poisson $\lambda$ dengan $\lambda$ heterogen Gamma, apakah distribusi stasioner rantai kelas, relativitas optimal $\mathbb{E}[\lambda \mid \text{kelas}]$ (monoton naik dalam kelas), dan efisiensi Loimaranta $\eta(\lambda)$ berperilaku seperti teori, dan bagaimana kekuatan penalti $k$ dan jumlah kelas $S$ menentukan porsi varians $\lambda$ yang dijelaskan sistem ($R^2$) serta lamanya sistem mencapai keadaan stasioner?*
- **Konteks arsip:** Pencarian keunikan (`git grep -ilE "bonus.malus|bonus malus|no.claim|kredibilitas|credibility|loimaranta|premi|asuransi|markov chain" -- docs projects`) menemukan `day018h` (*Eranos*, Q36 kredibilitas Bühlmann), sedangkan `day023e` membahas rantai Markov kelas bonus–malus dan efisiensi Loimaranta tanpa menyalin skema tersebut.

## 3. Spesifikasi Model & Rumus Terkunci (`SPEC.md`)

- **Matriks transisi `bms.BuildTransitionMatrix`:** $N \sim \text{Poisson}(\lambda)$ dengan ekor $n > 40$ dilipat ke $n = 40$; $P_{c, \max(c-1, 0)} \mathrel{+}= p_0$, $P_{c, \min(c+kn, S)} \mathrel{+}= p_n$.
- **Distribusi stasioner `stationary.SolveGauss`:** menyelesaikan $(P^T - I)\pi = 0$ dengan mengganti baris terakhir oleh $\sum_c \pi_c = 1$ memakai eliminasi Gauss pivot parsial.
- **Kuadratur heterogenitas `quad.BuildGammaSimpsonRule`:** kuantil $\lambda_{\text{maks}}$ pada $1 - 10^{-12}$ via bisection fungsi gamma takterlengkap teratur (`gammafn.RegIncGammaP`), lalu Simpson komposit `2.001` simpul pada $u = \sqrt{\lambda}$ ($d\lambda = 2u\,du$) agar $a = 0,5$ mulus di $\lambda = 0$.
- **Relativitas optimal & $R^2$ (`portfolio.Evaluate`):** $p_c = \int \pi_c(\lambda)g(\lambda)\,d\lambda$, $r_c = \frac{1}{p_c}\int \lambda \pi_c(\lambda)g(\lambda)\,d\lambda$, keseimbangan $\sum_c p_c r_c = m$, dan $R^2 = \frac{\sum_c p_c (r_c - m)^2}{m^2/a}$.
- **Efisiensi Loimaranta & pencampuran (`portfolio.EvalLoimarantaEta`, `mixing.MixingTime`):** $\eta(\lambda) = \frac{d\ln \mathbb{E}_\pi[1 + 0,15 c]}{d\ln \lambda}$ dengan $h = 10^{-4}$; $t_{\text{mix}} = \min\{t \ge 1 : \text{TV}(\delta_0 P^t, \pi) < 0,01\}$ (maks `500`).

## 4. Desain Grid & Arsitektur Kode

- **Grid (`570` sel):** $S \in \{5, 9, 14\} \times k \in \{1..4\} \times 40$ titik $\lambda \in [0,02; 0,60]$ (`480` sel $\lambda$); $a \in \{0,5; 1; 3\} \times m \in \{0,08; 0,15\} \times S \times k$ (`72` sel portofolio); dan $k = 0$ (`18` sel plasebo).
- **Paket Go (`go 1.27.4`, 0 dependensi eksternal):** `internal/rng`, `internal/gammafn`, `internal/bms`, `internal/stationary`, `internal/mixing`, `internal/quad`, `internal/portfolio`, `internal/grid`, `internal/eval`, `internal/ioout`, dan `cmd/tulou`.

## 5. Verifikasi Jangkar, Hipotesis, & Peta Hasil Unik Q37

### Jangkar `A1`–`A10` (`10/10` `tercapai`)

- `A1 = 1,329e-13 <= 1e-10` (Gauss vs iterasi daya), `A2 = 0 <= 1e-12` ($S=1$ tertutup), `A3 = 3,644e-12 <= 1e-7` (Poisson–Gamma vs Binomial Negatif), `A4 = 7,922e-12 <= 1e-8` (keseimbangan finansial), `A5 = 2,354e-12 <= 1e-8` (optimalitas kuadrat & `200` perturbasi), `A6 = 4,441e-16 <= 1e-12` (stokastisitas baris $P$), `A7 = 4,325e-8 <= 1e-6` ($\eta$ vs Richardson), `A8 = 1,926e-16 <= 1e-12` (kontraksi TV), `A9 = 1,5342 <= 2,4977` (PRNG & momen), `A10 = 0` (`PLB_ORDER`).

### Hipotesis `H1`–`H10` (`9/10` `tercapai`, `1/10` `belum tercapai`)

- **`H1`–`H5`, `H7`–`H10` (`tercapai`, `0` pelanggaran):** $\pi$ valid (`H1`), `mean_class` naik dalam $\lambda$ (`H2`) & $k$ (`H3`), `r_c` monoton naik dalam $c$ (`H4`), $R^2$ naik dalam $S$ (`H5`), $t_{\text{mix}}(\lambda_{19}) > t_{\text{mix}}(\lambda_0)$ (`H7`), puncak interior $\eta$ & $\eta(0,02) < 0,05$ (`H8`), `k=0` memberi $p_0 = 1$ dan $R^2 = 0$ (`H9`), dan puncak $\eta$ turun dalam $k$ (`H10`).
- **`H6` (`belum tercapai`, `13/18 = 72,22% < 75%`):** Penalti optimal $\arg\max_k R^2$ bergantung kuat pada frekuensi klaim rata-rata $m$, dispersi $1/a$, dan tinggi tangga $S$: pada `a=0,5, m=0,15` (`S=5, 9`), $R^2$ memuncak di **`k = 1`** (`0,5530`, `0,6483`) karena penalti lebih besar menumpuk polis di batas atas $S$; sebaliknya pada `m=0,08` dengan tangga tinggi (`a=1, S=14` dan `a=3, S=9, 14`), $R^2$ terus naik hingga **`k = 4`** (`0,4891`, `0,1742`, `0,2443`).

### Peta Kurva $\lambda$ (`mean_class`, $\eta$, $t_{\text{mix}}$) & $R^2$ Portofolio Pilihan

| $S$ | $k$ | `mean_class` ($\lambda=0,02$) | `mean_class` ($\lambda=0,60$) | `eta` ($\lambda=0,02$) | Puncak `eta` | $\lambda_{\text{puncak}}$ | $t_{\text{mix}}(0,02)$ | $t_{\text{mix}}(0,30)$ |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `5` | `1` | `0,0210` | `2,6051` | `0,0033` | `0,4162` | `0,5554` | `1` | `11` |
| `5` | `2` | `0,0645` | `3,5334` | `0,0103` | `0,2802` | `0,3769` | `2` | `12` |
| `9` | `1` | `0,0210` | `4,2959` | `0,0033` | `0,8796` | `0,5851` | `1` | `24` |
| `9` | `2` | `0,0646` | `6,3426` | `0,0103` | `0,6059` | `0,3621` | `2` | `31` |
| `14` | `1` | `0,0210` | `5,6939` | `0,0033` | `1,3038` | `0,6000` | `1` | `25` |
| `14` | `2` | `0,0646` | `9,5286` | `0,0103` | `0,9671` | `0,3769` | `2` | `55` |

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Eliminasi Gauss dan iterasi daya sepakat hingga `1,329e-13` (`A1`), campuran Poisson–Gamma cocok dengan Binomial Negatif hingga `3,644e-12` (`A3`), keseimbangan finansial berlaku hingga `7,922e-12` (`A4`), dan relativitas optimal $r_c = \mathbb{E}[\lambda \mid c]$ selalu monoton naik di seluruh `72` portofolio (`H4`).
- **ASUMSI:** Frekuensi klaim tahunan $\text{Poisson}(\lambda)$ konstan antar waktu tanpa keparahan klaim atau efek moral hazard, $\lambda \sim \text{Gamma}(a, m)$ (`data_source = "synthetic"`, `seed = 2026121237`).
- **HASIL:** Menambah kelas $S$ selalu menaikkan $R^2$ (`H5`), puncak efisiensi Loimaranta $\eta$ menurun saat $k$ naik (`H10`), dan penalti $k$ yang memaksimumkan $R^2$ bergeser dari $k=1$ (frekuensi tinggi, batas atas sempit) ke $k=4$ (frekuensi rendah, tangga lebar), sehingga dugaan `H6` (`argmax_k in {2,3} >= 75%`) jujur `belum tercapai` (`72,22%`).
- **BATAS MODEL:** Mengabaikan pembatalan polis (*hunger for bonus* / *bonus hunger*), perubahan risiko sepanjang waktu, dan sistem multi-klaim berjenjang non-linear.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023e/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=570`, `lambda_gz=12630`, `portfolio_gz=13837`, `0` NaN | `570` sel, `gz<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=1,329e-13`, `A2=0`, `A6=4,441e-16` | `A1<=1e-10`, `A2<=1e-12`, `A6<=1e-12` |
| `K03` | `tercapai` | `A3=3,644e-12`, `A4=7,922e-12` | `A3<=1e-7`, `A4<=1e-8` |
| `K04` | `tercapai` | `A5=2,354e-12` | `A5<=1e-8` |
| `K05` | `tercapai` | `A7=4,325e-8`, `A8=1,926e-16` | `A7<=1e-6`, `A8<=1e-12` |
| `K06` | `tercapai` | `A9_max_z=1,5342`, `A10=0` | `A9<=2,4977`, `A10==0` |
| `K07` | `tercapai` | `H1_viol=0`, `H2_viol=0`, `H3_viol=0` | `H1==0`, `H2==0`, `H3==0` |
| `K08` | `tercapai` | `H4_viol=0`, `H5_viol=0` | `H4==0`, `H5==0` |
| `K09` | `belum tercapai` | `H6_prop=0,7222` (`13/18`), `H10_viol=0` | `H6>=0,75`, `H10==0` |
| `K10` | `tercapai` | `H7_viol=0`, `H8_viol=0` | `H7==0`, `H8==0` |
| `K11` | `tercapai` | `H9_viol=0` | `H9==0` |
| `K12` | `belum tercapai` | `cells=570`, `main_claim_failed=true` (`c_r2_monotonic_in_k=true`) | `570` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`50ee5aee995b4c2d`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):** `0,141 s` (`9,58 MB`) & `0,180 s` (`9,38 MB`), `grid_checksum_fnv1a = 6bf85e4de1636976`, `cmp -s` pada `.csv.gz` dan JSON non-runtime **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):** `50ee5aee995b4c2d` identik di `--check-parity` maupun `K14` in-run.
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` (`0,405 s`), `go test -race -count=1 ./...` (`1,585 s`), `/tmp/tulou_test` (`0,327 s`).
- **Volume:** `logic_lines_total = 1755` (`223` catalog + `1532` non-catalog), `theory_items_total = theory_items_unique = 22`.

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q37/Bonus–Malus)

1. **Pelipatan ekor distribusi Poisson (`FillPoissonPMF` di `internal/bms/bms.go`):** Menghitung peluang klaim tahunan $\text{Poisson}(\lambda)$ dengan melipat ekor $n > 40$ ke $n = 40$ secara stabil.
2. **Aturan transisi kelas bonus–malus (`BuildTransitionMatrix` di `internal/bms/bms.go`):** Memetakan $N=0$ ke $\max(c-1, 0)$ dan $N=n\ge 1$ ke $\min(c+kn, S)$ dalam matriks $P(\lambda; S, k)$.
3. **Stokastisitas baris matriks transisi (`CheckRowStochastic` di `internal/bms/bms.go`):** Menjaga jumlah setiap baris $P$ sama dengan $1$ hingga `4,441e-16` (`A6`).
4. **Persamaan kesetimbangan stasioner dengan normalisasi (`SolveGauss` di `internal/stationary/stationary.go`):** Menyelesaikan $(P^T - I)\pi = 0$ dan $\sum_c \pi_c = 1$ melalui eliminasi Gauss pivot parsial (`H1`).
5. **Validasi independen iterasi daya (`SolvePowerIteration` di `internal/stationary/stationary.go`):** Mengonfirmasi solusi eliminasi Gauss hingga `1,329e-13` (`A1`).
6. **Solusi tertutup dua kelas $S=1$ (`ClosedFormS1` di `internal/stationary/stationary.go`):** Memverifikasi identitas $\pi_1 = 1 - e^{-\lambda}$ tepat hingga `0` (`A2`).
7. **Monotonitas kelas rata-rata terhadap risiko dan penalti (`EvaluateAll` `H2` & `H3` di `internal/eval/eval.go`):** Menunjukkan bahwa $\mathbb{E}_\pi[C]$ naik monoton terhadap $\lambda$ dan $k$.
8. **Fungsi gamma takterlengkap teratur (`RegIncGammaP` di `internal/gammafn/gammafn.go`):** Mengevaluasi CDF $\text{Gamma}(a, m)$ via deret pangkat dan pecahan berlanjut Lentz.
9. **Pemotongan ekor kuantil Gamma (`GammaQuantile` di `internal/gammafn/gammafn.go`):** Menentukan batas atas integrasi $\lambda_{\text{maks}}$ pada probabilitas $1 - 10^{-12}$ lewat bisection.
10. **Transformasi kuadratur bebas singularitas $u = \sqrt{\lambda}$ (`BuildGammaSimpsonRule` di `internal/quad/quad.go`):** Menghilangkan singularitas $\lambda^{-1/2}$ pada $a = 0,5$ untuk Simpson `2.001` simpul.
11. **Identitas campuran Poisson–Gamma / Binomial Negatif (`NegBinPMF` di `internal/gammafn/gammafn.go`):** Memvalidasi kuadratur terhadap PMF tertutup Binomial Negatif hingga `3,644e-12` (`A3`).
12. **Distribusi kelas portofolio marginal (`Evaluate` di `internal/portfolio/portfolio.go`):** Mengintegrasikan $\pi_c(\lambda)$ terhadap densitas prior Gamma untuk memperoleh $p_c$.
13. **Relativitas Bayes optimal $\mathbb{E}[\lambda \mid c]$ (`Evaluate` di `internal/portfolio/portfolio.go`):** Menurunkan premi optimal kuadrat minimum per kelas $c$ yang terbukti monoton naik (`H4`).
14. **Keseimbangan finansial portofolio (`Evaluate` di `internal/portfolio/portfolio.go`):** Menjamin total premi ekspektasi $\sum_c p_c r_c = m$ hingga `7,922e-12` (`A4`).
15. **Varians terjelaskan $R^2$ dan optimalitas kuadrat (`Evaluate` & `A5`):** Membuktikan $\text{Var}(\lambda)(1-R^2) = \mathbb{E}[\lambda^2] - \sum_c p_c r_c^2$ tak tertandingi oleh `200` perturbasi acak (`A5`).
16. **Efek jumlah kelas $S$ terhadap daya pisah $R^2$ (`EvaluateAll` `H5` di `internal/eval/eval.go`):** Memperbesar tangga kelas $S=5 \to 9 \to 14$ selalu meningkatkan $R^2$.
17. **Pertukaran non-monoton kekuatan penalti $k$ (`EvaluateAll` `H6` di `internal/eval/eval.go`):** Menunjukkan penalti optimal $k^*$ bergeser dari `1` (risiko tinggi, $S$ kecil) ke `4` (risiko rendah, $S$ besar).
18. **Elastisitas relativitas komersial / efisiensi Loimaranta (`EvalLoimarantaEta` di `internal/portfolio/portfolio.go`):** Mengukur sensitivitas logaritmik premi rata-rata $\eta(\lambda)$ terverifikasi ekstrapolasi Richardson (`A7 = 4,325e-8`).
19. **Puncak efisiensi interior dan efek penalti (`EvaluateAll` `H8` & `H10`):** $\eta(\lambda)$ memuncak di $\lambda$ interior dan nilai puncaknya turun saat $k$ meningkat.
20. **Kontraksi jarak variasi total (`TotalVariation` di `internal/mixing/mixing.go`):** Memvalidasi sifat kontraktif rantai Markov $\text{TV}(\delta_0 P^t, \pi)$ non-meningkat (`A8`).
21. **Waktu pencampuran rantai bonus–malus (`MixingTime` di `internal/mixing/mixing.go`):** Menunjukkan konvergensi cepat di $\lambda=0,02$ (`1–2` tahun) dan perlambatan di $\lambda=0,30$ (`H7`).
22. **Kontrol plasebo tanpa malus $k=0$ (`EvaluateAll` `H9` & `A10`):** Memastikan $k=0$ menumpuk seluruh massa di kelas `0` dengan $R^2 = 0$, serta invarian urutan sel (`A10`).

## 10. Deviasi dan Pencarian Keunikan

- **Pencarian keunikan:** `git grep -ilE "bonus.malus|bonus malus|no.claim|kredibilitas|credibility|loimaranta|premi|asuransi|markov chain" -- docs projects` menemukan `day018h` (kredibilitas Bühlmann); tidak ada proyek bonus–malus atau efisiensi Loimaranta sebelumnya.
- **Koordinat kuadratur $u = \sqrt{\lambda}$:** Untuk $a = 0,5$, densitas Gamma $\propto \lambda^{-0,5}$ tak terdefinisi di $\lambda = 0$. Substitusi $u = \sqrt{\lambda}$ ($d\lambda = 2u\,du$) pada `2.001` simpul Simpson di `[0, sqrt(lambda_max)]` menjaga `A3 = 3,644e-12 <= 1e-7`.
- **Hasil jujur `H6` (`13/18 = 72,22% < 75%`):** `H6`, `K09`, dan `K12` dilaporkan `belum tercapai` apa adanya tanpa mengubah ambang `SPEC.md`.

## 11. Tautan & Reproduksibilitas

- **Kode:** [projects/go/day023e_tulou_bonusmalus/README.md](../../projects/go/day023e_tulou_bonusmalus/README.md) · [SPEC.md](../../projects/go/day023e_tulou_bonusmalus/SPEC.md) · [selftest_test.go](../../projects/go/day023e_tulou_bonusmalus/selftest_test.go)
- **Keluaran:** [outputs/day023e/results.json](../../outputs/day023e/results.json) · [lambda.csv.gz](../../outputs/day023e/lambda.csv.gz) · [portfolio.csv.gz](../../outputs/day023e/portfolio.csv.gz)
