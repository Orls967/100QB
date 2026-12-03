# SPEC — Day 014h: Uji Sekuensial SPRT Wald, Biaya Mengintip, dan Alpha-Spending

> **Status**: TERKUNCI SEBELUM EKSEKUSI PENUH (`2026-12-03`). Tidak ada parameter, toleransi, grid, ambang, atau seed yang disetel setelah eksekusi penuh.

## 1. Model Sintetis & Pembeda

- Hasil tiap perdagangan: $X_i \in \{+1\text{ (menang)}, -1\text{ (kalah)}\}$ (data sintetis murni, tanpa data pasar nyata).
  - **Model iid**: $P(X_i = +1) = p$.
  - **Model Markov dua-keadaan (autokorelasi lag-1 $\phi$)**: $P(+1 \mid +1) = p + \phi(1-p)$, $P(+1 \mid -1) = (1-\phi)p$, mempertahankan distribusi stasioner $P(X_i = +1) = p$.
- Hipotesis dasar: $H_0: p = p_0 = 0{,}50$ vs $H_1: p = p_1 = 0{,}60$, dengan $\alpha = \beta = 0{,}05$ ($A = \ln((1-\beta)/\alpha) = \ln 19$, $B = \ln(\beta/(1-\alpha)) = -\ln 19$).
- **Cek duplikasi topik**: Pencarian pada `docs/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi belum ada implementasi SPRT Wald, biaya mengintip berulang, maupun *alpha-spending* Pocock/O'Brien–Fleming. Pembeda `day014h`: OC dan ASN eksak lewat DP (iid dan Markov) serta analisis biaya mengintip dan multi-strategi berkorelasi.

## 2. Anchor Eksak (`A1`–`A5`)

Semua kuantitas anchor dihitung **eksak dengan DP** ($N_{\max} = 4000$ untuk SPRT):
- **A1 (Gambler's Ruin vs DP)**: Kasus simetris $p_1 = 1 - p_0$ pada $\ge 12$ pasang $(p, A, B)$ ($p \in \{0{,}40, 0{,}50, 0{,}55, 0{,}60\} \times 3$ pasang $(A, B)$ dengan $p_0=0{,}45, p_1=0{,}55$): OC dan ASN DP cocok dengan rumus tertutup gambler's ruin $\le 10^{-12}$.
- **A2 (Wald vs Eksak)**: Kasus asimetris ($p_0 = 0{,}50, p_1 = 0{,}62, \alpha=\beta=0{,}05$): aproksimasi Wald ($\alpha_{\text{Wald}}, \text{ASN}_{\text{Wald}}$) dibandingkan dengan DP eksak; galat dan *overshoot* dilaporkan apa adanya.
- **A3 (Identitas Wald)**: $E[S_\tau] = E[\tau](2p-1)$ dan $P_1(\text{tolak}) = E_0[e^{\Lambda_\tau}; \text{tolak}]$ diuji dengan DP $\le 10^{-12}$; massa sisa pada $N_{\max} = 4000$ dilaporkan ($\le 10^{-12}$).
- **A4 (Mengintip, Eksak)**: Galat tipe-I naïf $|S_n|/\sqrt{n} \ge 1{,}96$ untuk $K \in \{1, 2, 3, 5, 10, 20\}$ intipan sama-jarak dihitung eksak dengan DP:
  - Pada $N = 20$ ($K \in \{1, 2, 4, 5, 10, 20\}$): DP cocok dengan enumerasi brute-force $2^{20}$ $\le 10^{-12}$.
  - Pada $N = 1000$ ($K \in \{1, 2, 3, 5, 10, 20\}$): dibandingkan dengan nilai literatur Armitage–McPherson–Rowe (1969) *dari ingatan literatur* $(0{,}05;\; 0{,}08;\; 0{,}11;\; 0{,}14;\; 0{,}19;\; 0{,}25)$ dengan toleransi longgar $\le 0{,}03$ dan selisihnya dilaporkan.
- **A5 (Alpha-Spending)**: Batas Pocock (konstan $c_P$) dan O'Brien–Fleming ($c_{\text{OBF}}\sqrt{K/j}$) untuk $K \in \{2, 3, 5, 10\}$ ($N = 100$) dicari via biseksi di atas DP eksak sehingga total tipe-I eksak $\le \alpha = 0{,}05$; diverifikasi terhadap brute-force $2^{20}$ pada $N = 20, K = 5$ $\le 10^{-12}$.

## 3. Bagian Unik: Kegagalan iid ($\phi$) & Multi-Strategi Berkorelasi ($\rho$)

- **DP Markov Eksak**: Untuk SPRT ($p_0 = 0{,}50, p_1 = 0{,}60, \alpha = \beta = 0{,}05$), hitung $\alpha_{\text{eff}}(\phi)$, daya $1 - \beta_{\text{eff}}(\phi)$, $\text{ASN}_{H_0}(\phi)$, $\text{ASN}_{H_1}(\phi)$, dan penghematan ASN terhadap uji sampel tetap $n_{\text{fix}}$ pada $\phi \in \{-0{,}2, 0{,}0, 0{,}1, 0{,}2, 0{,}4\}$.
- **Multi-Strategi**: Grid $M \in \{1, 5, 20, 100\} \times \rho \in \{0{,}0, 0{,}3, 0{,}6\}$ (12 sel), $R = 20{,}000$ replikasi per sel dengan CRN faktor pasar bersama $Y_{m,t} = \sqrt{\rho} Z_{0,t} + \sqrt{1-\rho} Z_{m,t}$. Bandingkan MC terhadap rumus independen $1 - (1 - \alpha_{\text{eff}})^M$ dengan koreksi multiplisitas Bonferroni untuk $m = 4$ uji pada $\rho = 0$ ($\alpha = 0{,}01 \implies z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/8) = 3{,}0233$).
- **Falsifier**:
  - `F1`: $\alpha_{\text{eff}}(\phi = 0{,}2) \le 1{,}5 \alpha = 0{,}075$.
  - `F2`: Rumus independen pada $M = 20, \rho = 0{,}6$ meleset $< 3{,}0233\,\text{SE}$ dari MC.

## 4. Hipotesis Terkunci (H1–H2) & Kontrol Negatif

- **H1**: $\alpha_{\text{eff}}(\phi = 0{,}2) > 1{,}5 \alpha$ ($> 0{,}075$).
- **H2**: Penghematan ASN SPRT terhadap sampel tetap pada $H_0$ adalah $\ge 30\%$ saat $\phi = 0$ dan $< 30\%$ saat $\phi = 0{,}4$.
- **Kontrol Negatif Plasebo**: Membalik label menang/kalah pada $p_0 = 0{,}50$ dengan batas simetris $A = -B$: OC dan ASN harus invarian eksak ($\le 10^{-12}$).

## 5. RNG, Determinisme & 10 Kriteria A Priori (`C01`–`C10`)

- RNG: SplitMix64 → xoshiro256++, Box–Muller normal, seed FNV-1a 64-bit dari `(base_seed=20261203, cell_index, rep)`.
- Paralelisme: `std::thread::scope` dengan hasil identik pada `workers ∈ {1, 2, 4}`.
- `C01`–`C10` dievaluasi dengan kosakata `{tercapai, sebagian, belum tercapai, hampa, belum diketahui}`.
