# 100QB

![Python](https://img.shields.io/badge/python-3.11%2B-blue)
![License: MIT](https://img.shields.io/badge/license-MIT-green)
![Baseline](https://img.shields.io/badge/baseline-100%20sesi-orange)

**100QB** adalah project eksplorasi kuantitatif dan simulasi: gabungan **100 Days of Quant** dan **Kebun Simulasi**.
Setiap sesi menghasilkan **satu Jupyter notebook atau proyek komputasi multi-bahasa yang selesai**, tentang topik keuangan kuantitatif atau simulasi ilmiah.

## 🎯 Tentang nama 100QB dan target

Nama **100QB** hanyalah *baseline* sementara untuk memotivasi progres; targetnya **fleksibel dan dinamis menyesuaikan perkembangan projek** (misalnya dapat dibesarkan menjadi 200QB, atau ditambah jenis baru selain `quant` dan `sim`). Angka progres pada tabel menghitung **sesi** (tiap notebook atau proyek yang diselesaikan) berurutan dari `001` tanpa label bonus, bukan nomor topik daftar `ROADMAP.md`. Hanya sesi `1a` dan `1b` yang berasal langsung dari daftar ROADMAP, sedangkan sisanya merupakan sesi bebas yang dicatat apa adanya; `docs/ROADMAP.md` tetap menjadi daftar rencana terpisah dan dicentang secara manual.

## 💡 Konsep

Setiap notebook harian masuk ke salah satu dari dua jenis:

| Jenis | Isi | Contoh topik |
|-------|-----|--------------|
| `quant` | Konsep keuangan/kuantitatif, memakai data nyata (yfinance) atau data simulasi | return, volatilitas, Sharpe, Monte Carlo harga saham, VaR, GBM, Black-Scholes, korelasi, backtest sederhana |
| `sim` | Simulasi atau perhitungan iseng ("Kebun Simulasi") | estimasi π Monte Carlo, Game of Life, fraktal Mandelbrot, random walk, antrean, gerak peluru, peluruhan radioaktif |

Daftar lengkap 100 topik (dari dasar ke lanjut) ada di **[docs/ROADMAP.md](docs/ROADMAP.md)**.

Standar untuk sesi 103–200 (200QB): **[docs/PENGEMBANGAN_200QB.md](docs/PENGEMBANGAN_200QB.md)**.

## ⚙️ Setup

Butuh **Python 3.11+**.

```bash
git clone https://github.com/Orls967/100QB.git
cd 100QB

# buat & aktifkan virtualenv
python3.11 -m venv .venv
source .venv/bin/activate          # Windows: .venv\Scripts\activate

# install dependensi + package lokal qb100 (mode editable)
pip install -r requirements.txt
pip install -e .

# (opsional) salin contoh variabel environment
cp .env.example .env

# cek semuanya berjalan
pytest
```

> Tidak punya Python 3.11? Bisa pakai [uv](https://docs.astral.sh/uv/):
> `uv venv --python 3.11 .venv && uv pip install -r requirements.txt -e .`

Lalu buka notebook dengan `jupyter lab` atau `jupyter notebook`.

## 🛠️ Cara pakai scripts

### `scripts/new_day.py` — buat notebook hari berikutnya

Nomor hari dan huruf sesi (`b`, `c`, dst.) ditentukan otomatis dari metadata notebook terakhir
dan tanggal hari ini (zona waktu WITA). Bila masih di tanggal yang sama, nomor hari tetap sama
dan sesi naik ke huruf berikutnya. Bila `--type`/`--topic` tidak diisi, topik berikutnya yang
belum dicentang di docs/ROADMAP.md diambil otomatis.

```bash
python scripts/new_day.py --type quant --topic "Return harian & kumulatif"
python scripts/new_day.py --type sim --topic "Estimasi pi Monte Carlo" --dry-run   # cek tanpa membuat file
python scripts/new_day.py                                                           # ikuti docs/ROADMAP.md
```

Opsi lain: `--slug` (nama file singkat), `--day` (paksa nomor), `--session` (paksa huruf sesi), `--topic-no` (paksa nomor topik), `--date YYYY-MM-DD`, `--force`.

### `scripts/update_readme.py` — perbarui tabel progres

Membaca metadata semua notebook di `days/` lalu menulis ulang tabel di bagian **Progres** README ini.

```bash
python scripts/update_readme.py            # tulis ke README.md
python scripts/update_readme.py --dry-run  # tampilkan tabel saja
python scripts/update_readme.py --check    # exit 1 bila README belum up to date
```

### `scripts/run_all.py` — jalankan semua notebook

Mengeksekusi setiap notebook dari atas ke bawah dan melaporkan yang gagal.

```bash
python scripts/run_all.py              # semua notebook di days/
python scripts/run_all.py --day 7      # hanya hari 007
python scripts/run_all.py --template   # ikut uji template
python scripts/run_all.py --inplace    # simpan output ke notebook
```

### `scripts/check_docs.py` — periksa tautan dan struktur dokumen

```bash
python scripts/check_docs.py           # verifikasi tautan relatif, path absolut, dan struktur docs/project-explanations/
```

## 📁 Struktur folder

```text
100QB/
├── README.md              # dokumentasi ini
├── flaws.md               # aturan audit berulang dan daftar temuan proyek
├── docs/                  # ROADMAP, CHANGELOG, dan penjelasan proyek
├── projects/              # proyek per bahasa (C, C++, Go, Ruby, Rust, TypeScript)
├── LICENSE                # MIT
├── requirements.txt       # dependensi Python
├── pyproject.toml         # metadata package qb100 + konfigurasi pytest
├── .env.example           # contoh variabel environment
├── days/                  # notebook harian (dayNNN_<jenis>_<topik>.ipynb)
├── templates/
│   └── day_template.ipynb # template notebook harian
├── src/qb100/             # package helper bersama
│   ├── plotting.py        # style grafik seragam + save_figure
│   ├── data.py            # ambil & cache harga yfinance ke data/cache
│   ├── finance.py         # returns, log returns, volatilitas, Sharpe, drawdown
│   └── simulation.py      # seed (get_rng), random walk, Monte Carlo generik
├── scripts/
│   ├── new_day.py         # buat notebook hari berikutnya
│   ├── update_readme.py   # perbarui tabel progres README
│   ├── run_all.py         # eksekusi semua notebook
│   └── check_docs.py      # periksa tautan & struktur dokumen penjelasan
├── tests/                 # pytest untuk src/ dan scripts/
├── data/                  # data lokal (raw/ & cache/ tidak di-commit)
└── outputs/               # hasil proyek dan grafik
```

> Nama package Python adalah `qb100` karena identifier Python tidak boleh diawali angka.

## 🏷️ Konvensi penamaan notebook

```text
days/dayNNN<sesi>_<quant|sim>_<topik-singkat>.ipynb
```

- `NNN` = nomor hari 3 digit (`001` … `100`).
- `[sesi]` = `a` untuk sesi pertama di hari itu, lalu `b`, `c`, dst. bila ada lebih dari satu notebook pada tanggal WITA yang sama (`day001a_...`, `day001b_...`).
- `<quant|sim>` = jenis notebook.
- `<topik-singkat>` = slug huruf kecil dengan tanda hubung, mis. `monte-carlo-harga-saham`.

Contoh: `days/day001a_quant_return-harian-kumulatif.ipynb`, `days/day001b_sim_estimasi-pi-monte-carlo.ipynb`.

Grafik yang disimpan memakai awalan yang sama, mis. `outputs/figures/day027_gbm-paths.png`.

## 📓 Isi standar tiap notebook

Setiap notebook (dibuat dari `templates/day_template.ipynb`) wajib memiliki:

1. **Judul + metadata** — nomor hari, tanggal, jenis, dan topik (juga disimpan di metadata JSON notebook `metadata.qb100`).
2. **Konsep** — penjelasan singkat dalam bahasa Indonesia.
3. **Setup** — import library dan helper dari package `qb100`.
4. **Implementasi** — kode Python utama.
5. **Visualisasi** — minimal satu grafik.
6. **Kesimpulan (3 poin)** — tiga hal yang dipelajari.
7. **Referensi** — sumber bacaan.

## 📈 Progres

Tabel di bawah dibuat otomatis oleh `python scripts/update_readme.py`. Rencana lengkap: [docs/ROADMAP.md](docs/ROADMAP.md) · Riwayat: [docs/CHANGELOG.md](docs/CHANGELOG.md).

<!-- PROGRESS:START -->
**Progres: 102/100 sesi (102%)** · quant: 50 · sim: 52

| Hari | No. Sesi | Jenis | Bahasa | Topik | Tanggal | Notebook / Kode |
|:----:|:--------:|:-----:|:------:|-------|---------|-----------------|
| 1a | 001 | `quant` | `python` | Return harian & kumulatif | 2026-11-19 | [day001a_quant_return-harian-kumulatif.ipynb](days/day001a_quant_return-harian-kumulatif.ipynb) |
| 1b | 002 | `sim` | `python` | Estimasi π dengan Monte Carlo | 2026-11-19 | [day001b_sim_estimasi-dengan-monte-carlo.ipynb](days/day001b_sim_estimasi-dengan-monte-carlo.ipynb) |
| 1c | 003 | `quant` | `python` | Opsi Asia: Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001c_quant_opsi-asia-monte-carlo-variance.ipynb](days/day001c_quant_opsi-asia-monte-carlo-variance.ipynb) |
| 1d | 004 | `quant` | `rust` | Opsi Asia (Rust): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001d_asian_options](projects/rust/day001d_asian_options) |
| 1e | 005 | `quant` | `go` | Opsi Asia (Go): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001e_asian_options](projects/go/day001e_asian_options) |
| 1f | 006 | `quant` | `typescript` | Opsi Asia (TypeScript): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001f_asian_options](projects/typescript/day001f_asian_options) |
| 1g | 007 | `quant` | `cpp` | Opsi Asia (C++): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001g_asian_options](projects/cpp/day001g_asian_options) |
| 1h | 008 | `quant` | `c` | Opsi Asia (C): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001h_asian_options](projects/c/day001h_asian_options) |
| 1i | 009 | `quant` | `ruby` | Opsi Asia (Ruby): Monte Carlo, variance reduction & Greeks | 2026-11-19 | [day001i_asian_options](projects/ruby/day001i_asian_options) |
| 2b | 010 | `quant` | `python` | Estimasi kovarians & portofolio varians minimum: Wishart, Marchenko-Pastur, Ledoit-Wolf | 2026-11-20 | [day002b_quant_estimasi-kovarians-portofolio-varians.ipynb](days/day002b_quant_estimasi-kovarians-portofolio-varians.ipynb) |
| 2c | 011 | `quant` | `python` | HMM dua rezim: forward-backward, Baum-Welch & Viterbi | 2026-11-20 | [day002c_quant_hmm-dua-rezim-forward-backward-baum.ipynb](days/day002c_quant_hmm-dua-rezim-forward-backward-baum.ipynb) |
| 2d | 012 | `quant` | `python` | Risiko kredit Vasicek: distribusi kerugian eksak, LHP & importance sampling | 2026-11-20 | [day002d_quant_risiko-kredit-vasicek-distribusi.ipynb](days/day002d_quant_risiko-kredit-vasicek-distribusi.ipynb) |
| 2e | 013 | `quant` | `python` | Model Heston: pricing Fourier, kalibrasi & Monte Carlo QE | 2026-11-20 | [day002e_quant_model-heston-pricing-fourier-kalibrasi.ipynb](days/day002e_quant_model-heston-pricing-fourier-kalibrasi.ipynb) |
| 2f | 014 | `quant` | `rust` | Inferensi Bayesian state-space: Kalman, particle filter & PMMH | 2026-11-20 | [day002f_state_space_pmmh](projects/rust/day002f_state_space_pmmh) |
| 2g | 015 | `quant` | `cpp` | AAD untuk Greeks Monte Carlo: tape mode-balik, pathwise & keranjang 10 aset | 2026-11-20 | [day002g_aad_greeks](projects/cpp/day002g_aad_greeks) |
| 2h | 016 | `quant` | `cpp` | Hawkes + limit order book: simulasi eksak, MLE, mesin pencocokan & fakta stilistik | 2026-11-20 | [day002h_hawkes_orderbook](projects/cpp/day002h_hawkes_orderbook) |
| 2i | 017 | `quant` | `cpp` | Hull-White: pohon trinomial, Jamshidian, kalibrasi & Bermudan | 2026-11-20 | [day002i_hull_white](projects/cpp/day002i_hull_white) |
| 2j | 018 | `quant` | `ruby` | Longevity risk: Lee–Carter, anuitas stokastik & modal solvabilitas | 2026-11-20 | [day002j_longevity_risk](projects/ruby/day002j_longevity_risk) |
| 2k | 019 | `quant` | `ruby` | Opsi Put Amerika (Ruby): CRR Binomial, LSM Monte Carlo & PSOR PDE | 2026-11-20 | [day002k_american_put](projects/ruby/day002k_american_put) |
| 3a | 020 | `quant` | `python` | Volatilitas lokal Dupire dari permukaan SSVI | 2026-11-21 | [day003a_quant_volatilitas-lokal-dupire-ssvi.ipynb](days/day003a_quant_volatilitas-lokal-dupire-ssvi.ipynb) |
| 3b | 021 | `quant` | `rust` | Eksekusi optimal: Almgren–Chriss, dampak transien, likuiditas stokastik | 2026-11-21 | [day003b_optimal_execution](projects/rust/day003b_optimal_execution) |
| 3c | 022 | `quant` | `go` | Risiko sistemik jaringan: kliring Eisenberg–Noe, kaskade Watts & biaya kebangkrutan | 2026-11-21 | [day003c_systemic_risk](projects/go/day003c_systemic_risk) |
| 3d | 023 | `quant` | `typescript` | Risiko ekor: GARCH–EVT, VaR/ES dan backtesting | 2026-11-21 | [day003d_tail_risk](projects/typescript/day003d_tail_risk) |
| 3e | 024 | `quant` | `go` | CVA swap suku bunga: Hull–White, intensitas CIR dan wrong-way risk | 2026-11-21 | [day003e_cva_wrong_way](projects/go/day003e_cva_wrong_way) |
| 3f | 025 | `quant` | `go` | Teori ruin Cramér–Lundberg dan simulasi kejadian langka | 2026-11-21 | [day003f_ruin_theory](projects/go/day003f_ruin_theory) |
| 4a | 026 | `quant` | `go` | Struktur suku bunga: Nelson–Siegel, AFNS dan filter Kalman | 2026-11-22 | [day004a_term_structure](projects/go/day004a_term_structure) |
| 4b | 027 | `quant` | `go` | AFNS — bias sampel terbatas, rentang kalender (long-span), dan frekuensi observasi (infill) | 2026-11-22 | [day004b_afns_inference](projects/go/day004b_afns_inference) |
| 4c | 028 | `quant` | `go` | AFNS — koreksi bias mean-reversion dan inferensi sampel terbatas dengan jackknife serta bootstrap parametrik | 2026-11-22 | [day004c_afns_bias_correction](projects/go/day004c_afns_bias_correction) |
| 4d | 029 | `quant` | `go` | AFNS — interval bootstrap yang peka bias dan batas parameter | 2026-11-22 | [day004d_afns_interval_calibration](projects/go/day004d_afns_interval_calibration) |
| 4e | 030 | `quant` | `go` | Harga listrik negatif dan arbitrase baterai (DP stokastik) | 2026-11-22 | [day004e_power_storage](projects/go/day004e_power_storage) |
| 4f | 031 | `quant` | `rust` | Port lengkap AFNS term structure, kalibrasi interval, harga listrik negatif, dan valuasi proyek baterai terpadu | 2026-11-22 | [day004f_energy_transition](projects/rust/day004f_energy_transition) |
| 4g | 032 | `quant` | `rust` | Market making optimal: Guéant–Lehalle–Tapia, HJB dan salah spesifikasi | 2026-11-22 | [day004g_market_making](projects/rust/day004g_market_making) |
| 4h | 033 | `quant` | `rust` | Volatilitas kasar: rough Bergomi, skema hybrid, skew ATM dan identifiabilitas Hurst | 2026-11-22 | [day004h_rough_bergomi](projects/rust/day004h_rough_bergomi) |
| 4i | 034 | `quant` | `rust` | Cointegration dan trading OU optimal: Dickey-Fuller, Engle-Granger, Johansen dan ambang Bertram | 2026-11-22 | [day004i_pairs_trading](projects/rust/day004i_pairs_trading) |
| 4j | 035 | `quant` | `rust` | Deep hedging dari nol: jaringan saraf, risiko entropik, biaya transaksi dan pasar tak lengkap | 2026-11-22 | [day004j_deep_hedging](projects/rust/day004j_deep_hedging) |
| 4k | 036 | `quant` | `rust` | AMM: impermanent loss, LVR, biaya dan likuiditas terkonsentrasi | 2026-11-22 | [day004k_amm_lvr](projects/rust/day004k_amm_lvr) |
| 5a | 037 | `quant` | `rust` | SABR: CEV eksak, ekspansi Hagan, kepadatan negatif, kalibrasi dan delta Bartlett | 2026-11-23 | [day005a_sabr](projects/rust/day005a_sabr) |
| 5b | 038 | `quant` | `rust` | Harga opsi Eropa Black-Scholes & put-call parity | 2026-11-23 | [day005b_black_scholes](projects/rust/day005b_black_scholes) |
| 5c | 039 | `quant` | `rust` | Kriteria Kelly dan risiko drawdown: peluang sentuh eksak, Kelly fraksional dan galat estimasi | 2026-11-23 | [day005c_kelly_drawdown](projects/rust/day005c_kelly_drawdown) |
| 5d | 040 | `quant` | `rust` | Jump-diffusion Merton: seri eksak, PIDE Crank-Nicolson, kalibrasi smile dan risiko ekor | 2026-11-23 | [day005d_merton_jump_diffusion](projects/rust/day005d_merton_jump_diffusion) |
| 5e | 041 | `quant` | `ruby` | Kopula, ketergantungan ekor dan alokasi modal Euler | 2026-11-23 | [day005e_copula_tail_dependence](projects/ruby/day005e_copula_tail_dependence) |
| 5f | 042 | `quant` | `ruby` | Valuasi tranche CDO: LHP Vasicek, rekursi ASB, base correlation & exponential twisting | 2026-11-23 | [day005f_cdo_tranche](projects/ruby/day005f_cdo_tranche) |
| 5g | 043 | `quant` | `ruby` | Multilevel Monte Carlo (Giles) untuk CIR dan Heston: laju kuat, hukum kompleksitas & antithetic | 2026-11-23 | [day005g_mlmc_heston](projects/ruby/day005g_mlmc_heston) |
| 5h | 044 | `quant` | `ruby` | Backtest dan overfitting: Sharpe, bias seleksi, pengujian ganda dan PBO | 2026-11-23 | [day005h_backtest_overfitting](projects/ruby/day005h_backtest_overfitting) |
| 5i | 045 | `quant` | `ruby` | Keluarga GARCH, QMLE Sandwich, MLE Student-t, VaR/ES, DCC, HAR-RV & salah spesifikasi | 2026-11-23 | [day005i_garch_family](projects/ruby/day005i_garch_family) |
| 5j | 046 | `quant` | `ruby` | Model Faktor, PCA BBP, GRS, Fama-MacBeth Shanken, Risk Parity, Black-Litterman, Markowitz QP & Backtest Portofolio | 2026-11-23 | [day005j_factor_portfolio_lab](projects/ruby/day005j_factor_portfolio_lab) |
| 6a | 047 | `sim` | `python+rust+go` | Self-Avoiding Walk (SAW) Poliglot: Enumerasi Eksak, Eksponen Kritis & Pivot Monte Carlo | 2026-11-24 | [day006a_saw_polyglot](projects/rust/day006a_saw_polyglot) |
| 6b | 048 | `sim` | `python+rust+go` | Self-Avoiding Walk (SAW) Poliglot: Enumerasi Eksak, Pivot Monte Carlo & Eksponen Kritis | 2026-11-24 | [day006b_saw_polyglot](projects/rust/day006b_saw_polyglot) |
| 6c | 049 | `sim` | `python+rust+go` | Perkolasi Bond Kisi Persegi Poliglot: Newman-Ziff, Dualitas-Diri Eksak & Eksponen Kritis | 2026-11-24 | [day006c_percolation_polyglot](projects/rust/day006c_percolation_polyglot) |
| 6d | 050 | `sim` | `cpp` | Solver PDE Heston 2D ADI Craig–Sneyd (C++): Tangga Optimasi Terukur & Roofline | 2026-11-24 | [day006d_heston_adi_cpp](projects/cpp/day006d_heston_adi_cpp) |
| 6e | 051 | `sim` | `python` | HMC/NUTS dari Nol untuk Volatilitas Stokastik Bayesian & Kalibrasi SBC | 2026-11-24 | [day006e_sim_bayesian-sv-nuts.ipynb](days/day006e_sim_bayesian-sv-nuts.ipynb) |
| 7a | 052 | `sim` | `cpp` | Kekacauan Deterministik (C++): Eksponen Lyapunov Peta Logistik & Lorenz, Konstanta Feigenbaum, dan Dimensi Kaplan–Yorke | 2026-11-25 | [day007a_chaos_lyapunov_cpp](projects/cpp/day007a_chaos_lyapunov_cpp) |
| 8a | 053 | `sim` | `python` | Model Ising 2D Lintas Tiga Bahasa (C, C++, Python): Metropolis, Wolff, Swendsen–Wang, FSS & Paritas Bit-Identik | 2026-11-26 | [day008a_sim_ising-trilingual.ipynb](days/day008a_sim_ising-trilingual.ipynb) |
| 8a | 054 | `sim` | `c+cpp+python` | Model Ising 2D Lintas Tiga Bahasa (C, C++, Python): Metropolis, Wolff, Swendsen–Wang, FSS & Paritas Bit-Identik | 2026-11-26 | [day008a_ising_trilingual](projects/c/day008a_ising_trilingual) |
| 8b | 055 | `sim` | `cpp` | Simulasi Wa-Tor di C++20 (Ikan vs Hiu), Fit Lotka–Volterra RK4 & Efek Ukuran Hingga | 2026-11-26 | [day008b_wator_cpp](projects/cpp/day008b_wator_cpp) |
| 8c | 056 | `sim` | `cpp` | Model Vicsek (Aktif-Materi) di C++20 dengan Cell List O(N) vs Brute Force O(N^2) | 2026-11-26 | [day008c_vicsek_cpp](projects/cpp/day008c_vicsek_cpp) |
| 8d | 057 | `sim` | `python` | Jalan Acak Kisi Pólya Lintas 8 Bahasa (12 Tahap Identik: C, C++, Rust, Go, Ruby, Python, TS, ipynb) | 2026-11-26 | [day008d_sim_lattice-walks-octalingual.ipynb](days/day008d_sim_lattice-walks-octalingual.ipynb) |
| 8d | 058 | `sim` | `c+cpp+rust+go+ruby+py+ts` | Jalan Acak Kisi Pólya Lintas 8 Bahasa (12 Tahap Identik: C, C++, Rust, Go, Ruby, Python, TS, ipynb) | 2026-11-26 | [day008d_lattice_walks_octalingual](projects/c/day008d_lattice_walks_octalingual) |
| 8e | 059 | `sim` | `python` | Poisson Solvers Octalingual | - | [day008e_sim_poisson-solvers-octalingual.ipynb](days/day008e_sim_poisson-solvers-octalingual.ipynb) |
| 8e | 060 | `sim` | `c+cpp+rust+go+ruby+py+ts` | Solver Poisson 2D (Jacobi, GS, SOR, CG, PCG-SSOR, Multigrid) Lintas 8 Bahasa (19 Tahap) | 2026-11-26 | [day008e_poisson_solvers_octalingual](projects/c/day008e_poisson_solvers_octalingual) |
| 8f | 061 | `sim` | `python` | Supply Chain Octalingual | - | [day008f_sim_supply-chain-octalingual.ipynb](days/day008f_sim_supply-chain-octalingual.ipynb) |
| 8f | 062 | `sim` | `c+cpp+rust+go+ruby+py+ts` | Jaringan Rantai Pasok 3 Pabrik/4 Gudang/10 Toko Kebijakan (s,S) Lintas 8 Bahasa (40 Tahap) | 2026-11-26 | [day008f_supply_chain_octalingual](projects/c/day008f_supply_chain_octalingual) |
| 8g | 063 | `sim` | `python` | Epidemic Abm Octalingual | - | [day008g_sim_epidemic-abm-octalingual.ipynb](days/day008g_sim_epidemic-abm-octalingual.ipynb) |
| 8g | 064 | `sim` | `c+cpp+rust+go+ruby+py+ts` | Simulasi Epidemi Berbasis Agen SEIR Berlapis Lintas 8 Bahasa (39 Tahap) | 2026-11-26 | [day008g_epidemic_abm_octalingual](projects/c/day008g_epidemic_abm_octalingual) |
| 8h | 065 | `sim` | `python` | Airport Queue Octalingual | - | [day008h_sim_airport-queue-octalingual.ipynb](days/day008h_sim_airport-queue-octalingual.ipynb) |
| 8h | 066 | `sim` | `c+cpp+rust+go+ruby+py+ts` | Jaringan Antrean Terminal Bandara Berbasis Agen dengan Validasi DTMC Eksak (48 Tahap, 8 Bahasa) | 2026-11-26 | [day008h_airport_queue_octalingual](projects/c/day008h_airport_queue_octalingual) |
| 8i | 067 | `sim` | `c` | Tumpukan Pasir Abelian (Sandpile C11 <1000 Baris): Grup Sandpile, Elemen Identitas Fraktal & Kritikalitas Terorganisir-Sendiri | 2026-11-26 | [day008i_sandpile_c](projects/c/day008i_sandpile_c) |
| 8j | 068 | `sim` | `rust` | Diagonalisasi Eksak Rantai Spin-1/2 Heisenberg/XXZ (Rust <=499 Baris): Lanczos Sektor S^z, Entropi Keterikatan & Aturan Tanda Marshall | 2026-11-26 | [day008j_heisenberg_ed_rust](projects/rust/day008j_heisenberg_ed_rust) |
| 9a | 069 | `sim` | `c` | Dinamika Molekuler Fluida Lennard-Jones (C11, 60 Tahap): Integrator Simplektik, Daftar Tetangga, Termostat, Termodinamika, Transport & Pelelehan | 2026-11-27 | [day009a_md_lj_c](projects/c/day009a_md_lj_c) |
| 9b | 070 | `sim` | `ruby` | Genetika Populasi (Ruby Stdlib, 60 Tahap): Wright-Fisher, Moran, Rantai Markov Rational, Koalesen Kingman, Pulau, Sapuan Selektif & ARG-Lite | 2026-11-27 | [day009b_popgen_ruby](projects/ruby/day009b_popgen_ruby) |
| 9c | 071 | `sim` | `cpp` | Metode Lattice Boltzmann (D2Q9/D3Q19) di C++20 Murni: Operator Kolisi, Batas Lengkung, Benchmark Fluida, Skema In-Place AA-Pattern & Tangga Optimasi Roofline | 2026-11-27 | [day009c_lbm_cpp](projects/cpp/day009c_lbm_cpp) |
| 10a | 072 | `sim` | `ruby` | Atlas Automata Seluler (Ruby Stdlib, 85 Tahap): ECA 256 Aturan, Totalistik 2/3 Warna, Life-Like Bit-Sliced, Semut Langton, CA Reversibel, Graf de Bruijn & Simetri Burnside | 2026-11-29 | [day010a_ca_atlas_ruby](projects/ruby/day010a_ca_atlas_ruby) |
| 10b | 073 | `sim` | `ruby` | Atlas Genangan Perkotaan Kota Arunika (Ruby Stdlib, 64 Tahap): Hujan Sintetis, Imbangan Volume, 4 Topologi DAG, 5.120 Skenario, Intervensi Hijau & Ketidakpastian | 2026-11-29 | [day010b_urban_flood_atlas_ruby](projects/ruby/day010b_urban_flood_atlas_ruby) |
| 10c | 074 | `sim` | `ruby` | Atlas Irigasi & Stres Air Tanaman Lembah Sagara (Ruby Stdlib, 64 Tahap): Neraca Zona Akar, Fase Pertumbuhan Kritis, 3 Cabang Kanal, 10.240 Skenario & CRN | 2026-11-29 | [day010c_irrigation_atlas_ruby](projects/ruby/day010c_irrigation_atlas_ruby) |
| 10d | 075 | `sim` | `rust` | Ketahanan Termal Kampus Sekolah Kampus Arunika (Rust Murni, 64 Tahap): Neraca Energi 12 Zona, Retrofit Beranggaran Sama, Kebijakan HVAC/Ruang Perlindungan, Gangguan Listrik, 10.240 Skenario & CRN | 2026-11-29 | [day010d_school_heat_atlas_rust](projects/rust/day010d_school_heat_atlas_rust) |
| 10e | 076 | `sim` | `go` | Atlas Konektivitas Kepulauan Sagara (Go Murni, 64 Tahap): Konstelasi LEO Melingkar, Visibilitas & Handover 5 Situs, Kegagalan Satelit/Bidang/GS, 10.240 Skenario & CRN | 2026-11-29 | [day010e_leo_coverage_atlas_go](projects/go/day010e_leo_coverage_atlas_go) |
| 10f | 077 | `sim` | `go` | day010f_urban_noise_atlas_go | - | [day010f_urban_noise_atlas_go](projects/go/day010f_urban_noise_atlas_go) |
| 10g | 078 | `sim` | `rust` | day010g_lifeline_resilience_atlas_rust | - | [day010g_lifeline_resilience_atlas_rust](projects/rust/day010g_lifeline_resilience_atlas_rust) |
| 10h | 079 | `sim` | `rust` | day010h_coastal_fish_cold_chain_atlas_rust | - | [day010h_coastal_fish_cold_chain_atlas_rust](projects/rust/day010h_coastal_fish_cold_chain_atlas_rust) |
| 10i | 080 | `sim` | `cpp` | Atlas Ekosistem Kepulauan Nawasagara (C++20) | 2026-11-29 | [day010i_archipelago_ecosystems_cpp](projects/cpp/day010i_archipelago_ecosystems_cpp) |
| 10i | 081 | `sim` | `go` | Atlas Ekosistem Kepulauan Nawasagara (Go) | 2026-11-29 | [day010i_archipelago_ecosystems_go](projects/go/day010i_archipelago_ecosystems_go) |
| 10j | 082 | `sim` | `python` | Atlas Biosekuriti Invasi Kepulauan Nawasagara (Python) | 2026-11-29 | [day010j_invasion_biosecurity_atlas_python](projects/python/day010j_invasion_biosecurity_atlas_python) |
| 10j | 083 | `sim` | `rust` | Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust) | 2026-11-29 | [day010j_invasion_biosecurity_atlas_rust](projects/rust/day010j_invasion_biosecurity_atlas_rust) |
| 11a | 084 | `sim` | `cpp` | Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20) | 2026-11-30 | [day011a_software_security_federation_cpp](projects/cpp/day011a_software_security_federation_cpp) |
| 11b | 085 | `sim` | `go` | Atlas Konsorsium Sains Terbuka Nawasagara (Go) | 2026-11-30 | [day011b_open_science_consortium_go](projects/go/day011b_open_science_consortium_go) |
| 11c | 086 | `sim` | `go` | Atlas Manajemen Lalu Lintas Orbit Sintetis (Go) | 2026-11-30 | [day011c_orbital_conjunction_atlas_go](projects/go/day011c_orbital_conjunction_atlas_go) |
| 11d | 087 | `sim` | `python` | Mottainai: Manajemen Simbiosis Industri Sirkular (Python) | 2026-11-30 | [day011d_mottainai_circular_industry_python](projects/python/day011d_mottainai_circular_industry_python) |
| 11e | 088 | `sim` | `c` | Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11) | 2026-11-30 | [day011e_nemawashi_c](projects/c/day011e_nemawashi_c) |
| 11f | 089 | `sim` | `go` | Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go) | 2026-11-30 | [day011f_kintsugi_go](projects/go/day011f_kintsugi_go) |
| 12a | 090 | `sim` | `rust` | Koryu: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis (Rust) | 2026-12-01 | [day012a_koryu_rust](projects/rust/day012a_koryu_rust) |
| 13a | 091 | `sim` | `c` | Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis (C11) | 2026-12-02 | [day013a_dujiangyan_c](projects/c/day013a_dujiangyan_c) |
| 13b | 092 | `sim` | `c` | Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11) | 2026-12-02 | [day013b_satoyama_c](projects/c/day013b_satoyama_c) |
| 13c | 093 | `sim` | `c` | Nagare: Federasi Likuiditas, Agunan, dan Kliring Antar-Lembaga Sintetis (C11) | 2026-12-02 | [day013c_nagare_c](projects/c/day013c_nagare_c) |
| 13d | 094 | `sim` | `c` | Pingheng: Federasi Pertukaran Energi dan Kapasitas Jaringan Listrik Sintetis (C11) | 2026-12-02 | [day013d_pingheng_c](projects/c/day013d_pingheng_c) |
| 14a | 095 | `sim` | `c` | Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11) | 2026-12-03 | [day014a_shakkei_c](projects/c/day014a_shakkei_c) |
| 14b | 096 | `sim` | `c` | Xietong: Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis (C11) | 2026-12-03 | [day014b_xietong_c](projects/c/day014b_xietong_c) |
| 14c | 097 | `sim` | `c` | Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11) | 2026-12-03 | [day014c_gongsheng_c](projects/c/day014c_gongsheng_c) |
| 14d | 098 | `quant` | `rust` | Asuransi portofolio dinamis CPPI, TIPP, dan OBPI dengan risiko gap eksak di bawah jump-diffusion | 2026-12-03 | [day014d_cppi_portfolio_insurance](projects/rust/day014d_cppi_portfolio_insurance) |
| 14e | 099 | `quant` | `go` | Estimasi varians terintegrasi di bawah derau mikrostruktur | 2026-12-03 | [day014e_realized_variance_noise](projects/go/day014e_realized_variance_noise) |
| 14f | 100 | `quant` | `python` | Volatilitas lokal-stokastik (LSV) dengan metode partikel dan risiko model eksotik | 2026-12-03 | [day014f_lsv_particle_calibration](projects/python/day014f_lsv_particle_calibration) |
| 14g | 101 | `quant` | `ruby` | Deteksi titik perubahan Bayesian online (BOCPD) vs CUSUM dengan anchor enumerasi eksak | 2026-12-03 | [day014g_bocpd_change_point](projects/ruby/day014g_bocpd_change_point) |
| 14h | 102 | `quant` | `rust` | Uji sekuensial SPRT Wald, galat tipe-I akibat mengintip berulang, dan alpha-spending | 2026-12-03 | [day014h_sprt_peeking](projects/rust/day014h_sprt_peeking) |
<!-- PROGRESS:END -->

## 📄 Lisensi

Dirilis di bawah [lisensi MIT](LICENSE).
