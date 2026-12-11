# SPEC — Piaohao (`day022j`, Q32)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Piaohao (`day022j`, Go `1.22+` stdlib murni, `0` baris `require` eksternal)
- **Konsep:** Q32 — Run bank Diamond–Dybvig: ekuilibrium pembayaran dengan layanan berurutan, pohon keputusan bercabang, ekuilibrium campuran simetris, dan ambang sunspot.
- **Pertanyaan tunggal:** *Pada bank Diamond–Dybvig dengan layanan berurutan, kapan ekuilibrium "tidak ada run" ada, kapan ekuilibrium "semua menarik" ada, kapan keduanya ada (ekuilibrium ganda), dan pada probabilitas sunspot berapa deposan ex-ante lebih baik menyimpan sendiri daripada menitipkan ke bank; dan apakah klasifikasi bercabang yang dihitung lewat hitungan jumlah penarik selalu sama dengan enumerasi penuh seluruh profil strategi?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan. Semua parameter adalah asumsi sintetis.
- **Seed tetap:** `seed = 2026121132` (`SplitMix64` $\to$ `xoshiro256++` untuk uji pengacakan urutan sel pada paritas dan plasebo CRN).

## 2. Model Diamond–Dybvig, Pembayaran, Ekuilibrium, & Sunspot

- **Kapasitas:** $N$ deposan menitipkan $1$; $c_1 \ge 1$, $R > 1$, $L \in (0, 1]$, $W = \lfloor N L / c_1 + 10^{-12} \rfloor$.
- **Pembayaran ($w = n_e + k$ penarik):**
  - `run(w)`: $c_1$ bila $w \le W$ (`PAY_RUN_FULL`), else $c_1 W / w$ (`PAY_RUN_PRORATA`).
  - `wait(w)` ($w < N$): $(N - w c_1/L) R / (N - w)$ bila $w \le W$ (`PAY_WAIT_POS` jika $> 0$), else $0$ (`PAY_WAIT_ZERO`); bila $w = N$, tak terdefinisi (`PAY_WAIT_UNDEFINED`).
- **Ekuilibrium Nash murni ($k \in \{0 \dots n_p\}$, $n_p = N - n_e$):**
  - **Lemah:** ($k > 0 \Rightarrow \text{run}(n_e+k) \ge \text{wait}(n_e+k-1)$) dan ($k < n_p \Rightarrow \text{wait}(n_e+k) \ge \text{run}(n_e+k+1)$).
  - **Ketat:** ketaksamaan tegas dengan margin $> 10^{-12}$.
- **Ekuilibrium campuran simetris ($n_p \ge 1$):** $g(q) = \sum_{j=0}^{n_p-1} \binom{n_p-1}{j} q^j (1-q)^{n_p-1-j} [\text{run}(n_e+j+1) - \text{wait}(n_e+j)] = 0$; dipindai pada $401$ titik di $(0, 1)$ + $60$ langkah bisection. Cabang `g ≡ 0` (`MX_INDIFFERENT`).
- **Ambang sunspot:** $n_e \sim \text{Binomial}(N, \pi)$; $k_0$ terkecil (ketat lebih dulu, lalu lemah) dan $k_1$ terbesar (ketat lebih dulu, lalu lemah); $V_0 = \sum P(n_e) u(n_e, k_0)$, $V_1 = \sum P(n_e) u(n_e, k_1)$; $s^* = (V_0 - 1)/(V_0 - V_1)$ pada `S_THRESH` ($V_1 < 1 < V_0$).

## 3. Daftar Cabang Pohon Keputusan (Tabel Cakupan Cabang)

- **Rezim kapasitas:** `RG_NOCAP` ($W = 0$), `RG_PARTIAL` ($1 \le W < N$), `RG_FULL` ($W \ge N$).
- **Kelas ekuilibrium:** `EQ_UNIQ_NORUN`, `EQ_UNIQ_RUN`, `EQ_MULTI` ($\ge 2$ hitungan ketat), `EQ_NONE_STRICT`, `EQ_NONE_STRICT_W0`, `EQ_NONE_STRICT_OTHER`, `EQ_TIE_WEAK_ONLY`.
- **Campuran:** `MX_NONE`, `MX_ONE`, `MX_MANY`, `MX_INDIFFERENT`, `MX_SKIP_NO_PATIENT`.
- **Pembayaran:** `PAY_RUN_FULL`, `PAY_RUN_PRORATA`, `PAY_WAIT_POS`, `PAY_WAIT_ZERO`, `PAY_WAIT_UNDEFINED`.
- **Sunspot:** `S_NA`, `S_NO_GAIN`, `S_ALWAYS`, `S_THRESH`.

## 4. Grid `9.801` Sel, `117.612` Konfigurasi, & `58.806` Kasus Sunspot

- $N \in \{4, 6, 8, 10, 12, 14, 16, 18, 20\}$ (9), $c_1 \in \{1, 1.02, 1.05, 1.1, 1.15, 1.2, 1.3, 1.4, 1.5, 1.75, 2\}$ (11), $R \in \{1.05, 1.1, 1.2, 1.3, 1.5, 1.75, 2, 2.5, 3, 4, 5\}$ (11), $L \in \{0.2, 0.3, \dots, 1.0\}$ (9), $\pi \in \{0.05, 0.1, 0.2, 0.3, 0.4, 0.5\}$ (6).
- Total $9.801$ sel, $117.612$ konfigurasi $(sel, n_e)$, $58.806$ kasus sunspot, dan enumerasi profil penuh $2^{n_p}$ untuk semua konfigurasi $N \le 8$.

## 5. Jangkar `A1`–`A10`, Hipotesis `H1`–`H10`, & `K01`–`K14`

- **Jangkar:** `A1` kapasitas vs integer (`exact`, `independent_method`), `A2` 40 kasus pembayaran (`<=1e-12`, `exact`), `A3` enumerasi $2^{n_p}$ (`100%`, `independent_method`), `A4` syarat run/tanpa-run tertutup (`100%`, `analytic`), `A5` akar campuran $|g(q^*)| \le 10^{-9}$ (`exact`), `A6` $\sum P(n_e)=1$ & $V(s^*)=1$ (`<=1e-12`, `exact`), `A7` likuid penuh (`<=1e-12`, `exact`), `A8` batas sumber daya $\le N R$ (`<=1e-9`, `exact`), `A9` PRNG/`MulNoFMA` (`0`, `exact`), `A10` CRN bit-demi-bit (`0`, `exact`).
- **Hipotesis (deterministik/proporsi tanpa `se`/`t_stat`/`cohen_d`):** `H1` hitungan=enumerasi $N\le 8$ (`0` selisih), `H2` run ketat $\ge 95\%$, `H3` `R` bantu tanpa-run $\ge 99\%$ dari $10.692$, `H4` `c_1` rugikan tanpa-run $\ge 97\%$ dari $10.692$, `H5` `L` bantu tanpa-run $\ge 97\%$ dari $13.068$, `H6` likuid penuh $\{0\}$ (`0` pelanggaran), `H7` $W=0$ memberi `EQ_NONE_STRICT` & `MX_INDIFFERENT` (`0` pelanggaran), `H8` `S_THRESH` identitas $=0$ & monoton dalam $\pi \ge 90\%$, `H9` `EQ_NONE_STRICT` dengan $W=0$ $\ge 99\%$, `H10` invarian penamaan & simetri (`0` pelanggaran).
- **Syarat gagal:** (a) `A3`/`H1` gagal, (b) `A4` gagal, (c) `A6`/`H8` gagal, atau (d) cabang tak tercatat/salah hitung.
- **Kriteria `K01`–`K14`:** dievaluasi lewat satu fungsi `EvaluateCriterion`.
