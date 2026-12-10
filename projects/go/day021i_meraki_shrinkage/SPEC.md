# SPEC — Day 021i: Meraki (Q18: Shrinkage Kovarian Linear Ledoit–Wolf 2004, Intensitas Optimal Oracle, dan Risiko Portofolio Dimensi Tinggi)

**Status:** TERKUNCI sebelum eksekusi final (`go run ./cmd/meraki --workers 4 --out ../../../outputs/day021i`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** Go 1.22+ (`go1.27.4 darwin/arm64`, stdlib murni, `0` `require` eksternal)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121071` (seed pilot: `2026121006`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Seberapa dekat intensitas shrinkage analitik Ledoit–Wolf ($\hat{\delta}_{\text{LW}}$) terhadap intensitas optimal oracle ($\delta^*$) dalam norma Frobenius saat rasio dimensi-sampel $c = p/T$ bergerak dari rendah ($0.1$) hingga tinggi/singular ($2.0$), dan seberapa besar peningkatan akurasi estimasi (PRIAL) serta penurunan varians out-of-sample portofolio minimum-varians (GMV) dibanding kovarian sampel $S$?*

**Batas model:**
1. Seluruh data sampel Gaussian $x_t = L z_t \sim \mathcal{N}(0, \Sigma)$ dibangkitkan dari tiga struktur kovarian populasi **sintetis** (`FACTOR`, `TOEPLITZ`, `ISO_PLB`), bukan data pasar nyata.
2. Konvensi mean-nol (Ledoit–Wolf 2004 Bagian 3): $S = \frac{1}{T} X^\top X$, hasil kali dalam $\langle A, B \rangle_p = \frac{1}{p}\mathrm{tr}(AB^\top)$, target $F = m I_p$.
3. PRNG lokal `SplitMix64` → `xoshiro256++` terisolasi per `(taskID, rep)` tanpa berbagi state antar-goroutine (`go test -race` bersih), dengan `MulNoFMA` (`//go:noinline`) pelindung FMA `arm64`.

---

## 2. Bagian Unik dan Syarat Gagal Eksplisit (`QNT-06`)

- **Bagian unik:** *Peta selisih intensitas analitik Ledoit–Wolf terhadap oracle ($|\hat{\delta}_{\text{LW}} - \delta^*_{\text{pop}}|$) dan efisiensi PRIAL di bidang $(p, c = p/T)$, beserta perbandingan varians OOS portofolio GMV dan ketahanan SPD di rezim singular ($c \ge 1$).*
- **Syarat gagal eksplisit:** Proyek dinyatakan gagal pada klaim utamanya apabila:
  1. pada rezim acuan dimensi tinggi (`FACTOR`, $p = 50, c = 0.5$), selisih $|\bar{\hat{\delta}}_{\text{LW}} - \delta^*_{\text{pop}}|$ melebihi `3 * SE + 0.03` atau PRIAL jatuh di bawah `80%`, **atau**
  2. $\hat{\Sigma}_{\text{LW}}$ gagal menurunkan risiko Frobenius dibanding kovarian sampel $S$ pada rezim $c \ge 0.25$.

---

## 3. Grid Eksperimen, Kalibrasi Pilot, dan Bonferroni

- **Grid:** `3` struktur (`FACTOR`, `TOEPLITZ`, `ISO_PLB`) × `3` dimensi $p \in \{10, 25, 50\}$ × `5` rasio konsentrasi $c = p/T \in \{0.1, 0.25, 0.5, 1.0, 2.0\}$ = `45` sel ($T = \mathrm{round}(p/c)$).
- **Replikasi & worker:** $R = 32$ replikasi independen per sel, `4` worker goroutine; `BetaMCReps = 1500` untuk jangkar MC independen `K02`.
- **Kalibrasi pilot (`pilot_seed = 2026121006`):** Runtime penuh `0.327s`. Pilot mengonfirmasi `PRIAL(FACTOR,50,0.5) = 87.79%`, `PRIAL(TOEPLITZ,50,0.5) = 97.38%`, `bias50 = 0.0005`, `H4_gmv_oos_t = 11.73`, `ISO_PLB delta_LW = 0.9791`. Ambang tidak diubah.
- **Multiplisitas Bonferroni:** $m = 5$ hipotesis utama (`K05`–`K09`), $\alpha_{\text{fam}} = 0.05$, $\alpha_{\text{adj}} = 0.01$, $z_{\text{crit}} = 2.5758293$. Lantai SE (`QNT-14`): `se_floor = 1e-12`.

---

## 4. Daftar 14 Kriteria Terkunci (`K01`–`K14`)

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| K01 | Jangkar A1: Akurasi Cholesky & Jacobi | `anchor` (`analytic`) | `chol <= 1e-12`, `jac <= 1e-11` |
| K02 | Jangkar A2: Rumus $\beta_{\text{exact}}^2$ vs MC independen | `anchor` (`independent_method`) | `abs_error <= 3 * SE` |
| K03 | Jangkar A3: Oracle eksak `ISO_PLB` ($\alpha^2=0, \delta^*=1$) | `anchor` (`exact`) | `abs_error <= 1e-12` |
| K04 | Jangkar A4: Batas bawah optimalitas GMV sejati | `anchor` (`analytic`) | `viol <= 1e-12` |
| K05 | H1: Penurunan Frobenius & `PRIAL >= 80%` ($p=50, c=0.5$) | hipotesis (`t-test`) | `t >= 2.575829` & `PRIAL >= 80%` |
| K06 | H2: Akurasi & konsistensi $\hat{\delta}_{\text{LW}}$ ($p=10\to 50$) | hipotesis (`t-test`) | `bias50 <= 3*SE+0.03` & `t >= 2.575829` |
| K07 | H3: Intensitas shrinkage naik terhadap $c$ ($0.1\to 2.0$) | hipotesis (`t-test`) | `t >= 2.575829` |
| K08 | H4: Keunggulan GMV OOS & ketahanan SPD ($c \ge 1$) | hipotesis (`t-test`) | `t >= 2.575829` & `sing_spd` |
| K09 | H5: Kontrol negatif plasebo `ISO_PLB` | plasebo (`QNT-05`) | `delta_lw >= 0.85` & `t >= 2.575829` |
| K10 | Kestabilan $\lambda_{\min} > 0$, $\kappa(\hat{\Sigma}_{\text{LW}}) \le \kappa(S)$ | kestabilan | `1 == 1` |
| K11 | Peta PRIAL & 3 struktur populasi | kelengkapan | `45 == 45` |
| K12 | Detektor `hampa` (`QNT-14`) teruji | unit (`QNT-14`) | `1 == 1` |
| K13 | Paritas multi-worker `1/2/4/8` & `MulNoFMA` | determinisme (`QNT-10`) | `1 == 1` |
| K14 | Kelengkapan skema `results.json` & standar | integritas (`QNT-11..17`) | `1 == 1` |
