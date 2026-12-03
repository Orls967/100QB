# Rekap 100QB — 102 sesi, 14 hari

> Dokumen tunggal yang merangkum seluruh perjalanan **100QB** (*100 Days of Quant* + *Kebun Simulasi*) dari 2026-11-19 sampai 2026-12-04. Semua hasil, arsip, dan gambar tetap berada di git; berkas besar di folder lokal boleh dihapus tanpa kehilangan riwayat (lihat bagian *Jejak penyimpanan*). Seluruh data bersifat sintetis atau dari model buatan sendiri; tidak ada klaim dunia nyata.

## 1. Angka akhir

| Besaran | Nilai |
|---|---|
| Sesi tercatat | **102** (target awal 100; nomor 100 dicapai pada sesi `14f`) |
| `quant` | **50** |
| `sim` | **52** |
| Hari kalender | 14 (2026-11-19 s.d. 2026-12-03 WITA) |
| Bahasa | rust 21, python 18, go 16, ruby 14, cpp 11, c 11, c+cpp+rust+go+ruby+py+ts 5, python+rust+go 3, typescript 2, c+cpp+python 1 |
| Proyek dengan `results.json` | 86 |
| Total kriteria dengan status tercatat | 952 — tercapai 885, sebagian 15, belum tercapai 48, hampa 3, belum diketahui 1 |

**Catatan hitungan jujur:** komposisi akhir **50 quant : 52 sim** (bukan 50:50). Saat lima sesi quant terakhir (`14d`–`14h`) direncanakan, hitungan README yang dipakai (93 sesi: 45 quant, 48 sim) belum memasukkan sesi sim `13d`, `14a`, dan `14b` (lalu `14c` menyusul), sehingga sisa sesi quant dihitung terlalu banyak dua sesi sim. Sesi `13e` (draf `draft/day013e-gongxiang`) sengaja tidak dihitung.

## 2. Garis besar perjalanan

- **Hari 1–5:** fondasi quant (return, opsi Asia dalam tujuh bahasa, kovarians, HMM, kredit Vasicek, Heston, PMMH, AAD, Hawkes + LOB, Hull-White, longevity, put Amerika, Dupire, eksekusi optimal, risiko sistemik, ekor, CVA, ruin, AFNS, penyimpanan listrik, market making, rough Bergomi, pairs trading, deep hedging, AMM, SABR, Black-Scholes, Kelly, Merton, kopula, CDO, MLMC, backtest-overfitting, GARCH, model faktor).
- **Hari 6–9:** sim murni dan poliglot (SAW, perkolasi, Heston ADI, kekacauan, Ising, Wa-Tor, Vicsek, lattice walks, Poisson, rantai pasok, epidemi ABM, antrean bandara, sandpile, Heisenberg ED, MD LJ, popgen, LBM).
- **Hari 10–11:** seri atlas dan federasi sintetis (CA, banjir kota, irigasi, panas sekolah, LEO, bising, lifeline, rantai dingin, ekosistem kepulauan, biosekuriti; keamanan perangkat lunak, konsorsium sains, konjungsi orbit, sirkular industri `Mottainai`, koordinasi `Nemawashi`, arsip `Kintsugi`).
- **Hari 12–13:** federasi skala besar (`Koryu` talenta, `Dujiangyan` air, `Satoyama` wisata, `Nagare` likuiditas, `Pingheng` energi; `Gongxiang` komputasi tersisa sebagai draf).
- **Hari 14:** tiga federasi bergaya 11e (`Shakkei` lisensi konten, `Xietong` spektrum, `Gongsheng` hunian) dan lima proyek quant satu-tes (CPPI, varians terealisasi, LSV, BOCPD, SPRT).
- **Polanya:** anchor eksak, kriteria a priori dikunci sebelum run, kontrol negatif, hipotesis yang boleh gagal, replikasi dengan varians nyata, hasil deterministik antar jumlah worker, dan satu tes (`selftest`) per proyek pada sesi-sesi terbaru.

## 3. Daftar sesi dan status kriteria

Legenda: ✓ tercapai · ◐ sebagian · ✗ belum tercapai · hampa · ? belum diketahui · — tidak ada `results.json` (notebook awal). Tautan ke dokumen penjelasan bersifat relatif.

| Hari | No. | Jenis | Bahasa | Topik | Kriteria | Dokumen |
|:--:|:--:|:--:|:--:|---|---|---|
| 1a | 001 | quant | python | Return harian & kumulatif | — | [doc](project-explanations/day001a_quant_return-harian-kumulatif.md) |
| 1b | 002 | sim | python | Estimasi π dengan Monte Carlo | — | [doc](project-explanations/day001b_sim_estimasi-dengan-monte-carlo.md) |
| 1c | 003 | quant | python | Opsi Asia: Monte Carlo, variance reduction & Greeks | — | [doc](project-explanations/day001c_quant_opsi-asia-monte-carlo-variance.md) |
| 1d | 004 | quant | rust | Opsi Asia (Rust): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001d_quant_asian-options.md) |
| 1e | 005 | quant | go | Opsi Asia (Go): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001e_quant_asian-options.md) |
| 1f | 006 | quant | typescript | Opsi Asia (TypeScript): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001f_quant_asian-options.md) |
| 1g | 007 | quant | cpp | Opsi Asia (C++): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001g_quant_asian-options.md) |
| 1h | 008 | quant | c | Opsi Asia (C): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001h_quant_asian-options.md) |
| 1i | 009 | quant | ruby | Opsi Asia (Ruby): Monte Carlo, variance reduction & Greeks | 0✓ | [doc](project-explanations/day001i_quant_asian-options.md) |
| 2b | 010 | quant | python | Estimasi kovarians & portofolio varians minimum: Wishart, Marchenko-Pastur, Ledoit-Wolf | — | [doc](project-explanations/day002b_quant_estimasi-kovarians-portofolio-varians.md) |
| 2c | 011 | quant | python | HMM dua rezim: forward-backward, Baum-Welch & Viterbi | — | [doc](project-explanations/day002c_quant_hmm-dua-rezim-forward-backward-baum.md) |
| 2d | 012 | quant | python | Risiko kredit Vasicek: distribusi kerugian eksak, LHP & importance sampling | — | [doc](project-explanations/day002d_quant_risiko-kredit-vasicek-distribusi.md) |
| 2e | 013 | quant | python | Model Heston: pricing Fourier, kalibrasi & Monte Carlo QE | — | [doc](project-explanations/day002e_quant_model-heston-pricing-fourier-kalibrasi.md) |
| 2f | 014 | quant | rust | Inferensi Bayesian state-space: Kalman, particle filter & PMMH | 0✓ | [doc](project-explanations/day002f_quant_state-space-pmmh.md) |
| 2g | 015 | quant | cpp | AAD untuk Greeks Monte Carlo: tape mode-balik, pathwise & keranjang 10 aset | 0✓ | [doc](project-explanations/day002g_quant_aad-greeks.md) |
| 2h | 016 | quant | cpp | Hawkes + limit order book: simulasi eksak, MLE, mesin pencocokan & fakta stilistik | 0✓ | [doc](project-explanations/day002h_quant_hawkes-orderbook.md) |
| 2i | 017 | quant | cpp | Hull-White: pohon trinomial, Jamshidian, kalibrasi & Bermudan | 0✓ | [doc](project-explanations/day002i_quant_hull-white.md) |
| 2j | 018 | quant | ruby | Longevity risk: Lee–Carter, anuitas stokastik & modal solvabilitas | 0✓ | [doc](project-explanations/day002j_quant_longevity-risk.md) |
| 2k | 019 | quant | ruby | Opsi Put Amerika (Ruby): CRR Binomial, LSM Monte Carlo & PSOR PDE | 0✓ | [doc](project-explanations/day002k_quant_american-put.md) |
| 3a | 020 | quant | python | Volatilitas lokal Dupire dari permukaan SSVI | 0✓ | [doc](project-explanations/day003a_quant_volatilitas-lokal-dupire-ssvi.md) |
| 3b | 021 | quant | rust | Eksekusi optimal: Almgren–Chriss, dampak transien, likuiditas stokastik | 0✓ | [doc](project-explanations/day003b_quant_optimal-execution.md) |
| 3c | 022 | quant | go | Risiko sistemik jaringan: kliring Eisenberg–Noe, kaskade Watts & biaya kebangkrutan | 0✓ | [doc](project-explanations/day003c_quant_systemic-risk.md) |
| 3d | 023 | quant | typescript | Risiko ekor: GARCH–EVT, VaR/ES dan backtesting | 0✓ | [doc](project-explanations/day003d_quant_tail-risk.md) |
| 3e | 024 | quant | go | CVA swap suku bunga: Hull–White, intensitas CIR dan wrong-way risk | 0✓ | [doc](project-explanations/day003e_quant_cva-wrong-way.md) |
| 3f | 025 | quant | go | Teori ruin Cramér–Lundberg dan simulasi kejadian langka | 0✓ | [doc](project-explanations/day003f_quant_ruin-theory.md) |
| 4a | 026 | quant | go | Struktur suku bunga: Nelson–Siegel, AFNS dan filter Kalman | 0✓ | [doc](project-explanations/day004a_quant_term-structure.md) |
| 4b | 027 | quant | go | AFNS — bias sampel terbatas, rentang kalender (long-span), dan frekuensi observasi (infi… | 0✓ | [doc](project-explanations/day004b_quant_afns-inference.md) |
| 4c | 028 | quant | go | AFNS — koreksi bias mean-reversion dan inferensi sampel terbatas dengan jackknife serta… | 0✓ | [doc](project-explanations/day004c_quant_afns-bias-correction.md) |
| 4d | 029 | quant | go | AFNS — interval bootstrap yang peka bias dan batas parameter | 0✓ | [doc](project-explanations/day004d_quant_afns-interval-calibration.md) |
| 4e | 030 | quant | go | Harga listrik negatif dan arbitrase baterai (DP stokastik) | 0✓ | [doc](project-explanations/day004e_quant_power-storage.md) |
| 4f | 031 | quant | rust | Port lengkap AFNS term structure, kalibrasi interval, harga listrik negatif, dan valuasi… | 0✓ | [doc](project-explanations/day004f_rust-afns-energy-storage.md) |
| 4g | 032 | quant | rust | Market making optimal: Guéant–Lehalle–Tapia, HJB dan salah spesifikasi | 9✓ | [doc](project-explanations/day004g_quant_market-making.md) |
| 4h | 033 | quant | rust | Volatilitas kasar: rough Bergomi, skema hybrid, skew ATM dan identifiabilitas Hurst | 8✓ 1✗ | [doc](project-explanations/day004h_quant_rough-bergomi.md) |
| 4i | 034 | quant | rust | Cointegration dan trading OU optimal: Dickey-Fuller, Engle-Granger, Johansen dan ambang… | 7✓ 1✗ | [doc](project-explanations/day004i_quant_pairs-trading.md) |
| 4j | 035 | quant | rust | Deep hedging dari nol: jaringan saraf, risiko entropik, biaya transaksi dan pasar tak le… | 5✓ 2◐ 3✗ | [doc](project-explanations/day004j_quant_deep-hedging.md) |
| 4k | 036 | quant | rust | AMM: impermanent loss, LVR, biaya dan likuiditas terkonsentrasi | 9✓ | [doc](project-explanations/day004k_quant_amm-lvr.md) |
| 5a | 037 | quant | rust | SABR: CEV eksak, ekspansi Hagan, kepadatan negatif, kalibrasi dan delta Bartlett | 7✓ 1✗ | [doc](project-explanations/day005a_quant_sabr.md) |
| 5b | 038 | quant | rust | Harga opsi Eropa Black-Scholes & put-call parity | — | [doc](project-explanations/day005b_quant_black-scholes.md) |
| 5c | 039 | quant | rust | Kriteria Kelly dan risiko drawdown: peluang sentuh eksak, Kelly fraksional dan galat est… | 8✓ | [doc](project-explanations/day005c_quant_kelly-drawdown.md) |
| 5d | 040 | quant | rust | Jump-diffusion Merton: seri eksak, PIDE Crank-Nicolson, kalibrasi smile dan risiko ekor | 7✓ | [doc](project-explanations/day005d_quant_merton-jump-diffusion.md) |
| 5e | 041 | quant | ruby | Kopula, ketergantungan ekor dan alokasi modal Euler | 11✓ | [doc](project-explanations/day005e_quant_copula-tail-dependence.md) |
| 5f | 042 | quant | ruby | Valuasi tranche CDO: LHP Vasicek, rekursi ASB, base correlation & exponential twisting | 9✓ | [doc](project-explanations/day005f_quant_cdo-tranche.md) |
| 5g | 043 | quant | ruby | Multilevel Monte Carlo (Giles) untuk CIR dan Heston: laju kuat, hukum kompleksitas & ant… | 7✓ 1✗ | [doc](project-explanations/day005g_quant_mlmc-heston.md) |
| 5h | 044 | quant | ruby | Backtest dan overfitting: Sharpe, bias seleksi, pengujian ganda dan PBO | 10✓ 1◐ | [doc](project-explanations/day005h_quant_backtest-overfitting.md) |
| 5i | 045 | quant | ruby | Keluarga GARCH, QMLE Sandwich, MLE Student-t, VaR/ES, DCC, HAR-RV & salah spesifikasi | 20✓ 1◐ 1✗ | [doc](project-explanations/day005i_quant_garch-family.md) |
| 5j | 046 | quant | ruby | Model Faktor, PCA BBP, GRS, Fama-MacBeth Shanken, Risk Parity, Black-Litterman, Markowit… | 39✓ 3✗ | [doc](project-explanations/day005j_quant_factor-portfolio-lab.md) |
| 6a | 047 | sim | python+rust+go | Self-Avoiding Walk (SAW) Poliglot: Enumerasi Eksak, Eksponen Kritis & Pivot Monte Carlo | 9✓ 1✗ | — |
| 6b | 048 | sim | python+rust+go | Self-Avoiding Walk (SAW) Poliglot: Enumerasi Eksak, Pivot Monte Carlo & Eksponen Kritis | 9✓ 1✗ | [doc](project-explanations/day006b_sim_saw-polyglot.md) |
| 6c | 049 | sim | python+rust+go | Perkolasi Bond Kisi Persegi Poliglot: Newman-Ziff, Dualitas-Diri Eksak & Eksponen Kritis | 7✓ 1✗ | [doc](project-explanations/day006c_sim_percolation-polyglot.md) |
| 6d | 050 | sim | cpp | Solver PDE Heston 2D ADI Craig–Sneyd (C++): Tangga Optimasi Terukur & Roofline | 9✓ | [doc](project-explanations/day006d_sim_heston-adi-cpp.md) |
| 6e | 051 | sim | python | HMC/NUTS dari Nol untuk Volatilitas Stokastik Bayesian & Kalibrasi SBC | 8✓ 2◐ | [doc](project-explanations/day006e_sim_bayesian-sv-nuts.md) |
| 7a | 052 | sim | cpp | Kekacauan Deterministik (C++): Eksponen Lyapunov Peta Logistik & Lorenz, Konstanta Feige… | 6✓ 2✗ | [doc](project-explanations/day007a_sim_chaos-lyapunov-cpp.md) |
| 8a | 053 | sim | python | Model Ising 2D Lintas Tiga Bahasa (C, C++, Python): Metropolis, Wolff, Swendsen–Wang, FS… | 14✓ | [doc](project-explanations/day008a_sim_ising-trilingual.md) |
| 8a | 054 | sim | c+cpp+python | Model Ising 2D Lintas Tiga Bahasa (C, C++, Python): Metropolis, Wolff, Swendsen–Wang, FS… | 14✓ | [doc](project-explanations/day008a_sim_ising-trilingual.md) |
| 8b | 055 | sim | cpp | Simulasi Wa-Tor di C++20 (Ikan vs Hiu), Fit Lotka–Volterra RK4 & Efek Ukuran Hingga | 7✓ | [doc](project-explanations/day008b_sim_wator-cpp.md) |
| 8c | 056 | sim | cpp | Model Vicsek (Aktif-Materi) di C++20 dengan Cell List O(N) vs Brute Force O(N^2) | 7✓ 1✗ | [doc](project-explanations/day008c_sim_vicsek-cpp.md) |
| 8d | 057 | sim | python | Jalan Acak Kisi Pólya Lintas 8 Bahasa (12 Tahap Identik: C, C++, Rust, Go, Ruby, Python,… | 10✓ | [doc](project-explanations/day008d_sim_lattice-walks-octalingual.md) |
| 8d | 058 | sim | c+cpp+rust+go+ruby+py+ts | Jalan Acak Kisi Pólya Lintas 8 Bahasa (12 Tahap Identik: C, C++, Rust, Go, Ruby, Python,… | 10✓ | [doc](project-explanations/day008d_sim_lattice-walks-octalingual.md) |
| 8e | 059 | sim | python | Poisson Solvers Octalingual | 11✓ 1◐ | [doc](project-explanations/day008e_sim_poisson-solvers-octalingual.md) |
| 8e | 060 | sim | c+cpp+rust+go+ruby+py+ts | Solver Poisson 2D (Jacobi, GS, SOR, CG, PCG-SSOR, Multigrid) Lintas 8 Bahasa (19 Tahap) | 11✓ 1◐ | [doc](project-explanations/day008e_sim_poisson-solvers-octalingual.md) |
| 8f | 061 | sim | python | Supply Chain Octalingual | 14✓ 1◐ 2✗ | [doc](project-explanations/day008f_sim_supply-chain-octalingual.md) |
| 8f | 062 | sim | c+cpp+rust+go+ruby+py+ts | Jaringan Rantai Pasok 3 Pabrik/4 Gudang/10 Toko Kebijakan (s,S) Lintas 8 Bahasa (40 Tahap) | 14✓ 1◐ 2✗ | [doc](project-explanations/day008f_sim_supply-chain-octalingual.md) |
| 8g | 063 | sim | python | Epidemic Abm Octalingual | 14✓ 1◐ 3✗ | [doc](project-explanations/day008g_sim_epidemic-abm-octalingual.md) |
| 8g | 064 | sim | c+cpp+rust+go+ruby+py+ts | Simulasi Epidemi Berbasis Agen SEIR Berlapis Lintas 8 Bahasa (39 Tahap) | 14✓ 1◐ 3✗ | [doc](project-explanations/day008g_sim_epidemic-abm-octalingual.md) |
| 8h | 065 | sim | python | Airport Queue Octalingual | 17✓ 1◐ 4✗ | [doc](project-explanations/day008h_sim_airport-queue-octalingual.md) |
| 8h | 066 | sim | c+cpp+rust+go+ruby+py+ts | Jaringan Antrean Terminal Bandara Berbasis Agen dengan Validasi DTMC Eksak (48 Tahap, 8… | 17✓ 1◐ 4✗ | [doc](project-explanations/day008h_sim_airport-queue-octalingual.md) |
| 8i | 067 | sim | c | Tumpukan Pasir Abelian (Sandpile C11 <1000 Baris): Grup Sandpile, Elemen Identitas Frakt… | 12✓ | [doc](project-explanations/day008i_sim_sandpile-c.md) |
| 8j | 068 | sim | rust | Diagonalisasi Eksak Rantai Spin-1/2 Heisenberg/XXZ (Rust <=499 Baris): Lanczos Sektor S^… | 12✓ 1? | [doc](project-explanations/day008j_sim_heisenberg-ed-rust.md) |
| 9a | 069 | sim | c | Dinamika Molekuler Fluida Lennard-Jones (C11, 60 Tahap): Integrator Simplektik, Daftar T… | 22✓ 1✗ | [doc](project-explanations/day009a_sim_md-lj-c.md) |
| 9b | 070 | sim | ruby | Genetika Populasi (Ruby Stdlib, 60 Tahap): Wright-Fisher, Moran, Rantai Markov Rational,… | 20✓ 3✗ | [doc](project-explanations/day009b_sim_popgen-ruby.md) |
| 9c | 071 | sim | cpp | Metode Lattice Boltzmann (D2Q9/D3Q19) di C++20 Murni: Operator Kolisi, Batas Lengkung, B… | 18✓ 4✗ | [doc](project-explanations/day009c_sim_lattice-boltzmann-cpp.md) |
| 10a | 072 | sim | ruby | Atlas Automata Seluler (Ruby Stdlib, 85 Tahap): ECA 256 Aturan, Totalistik 2/3 Warna, Li… | 20✓ 2◐ | [doc](project-explanations/day010a_sim_ca-atlas-ruby.md) |
| 10b | 073 | sim | ruby | Atlas Genangan Perkotaan Kota Arunika (Ruby Stdlib, 64 Tahap): Hujan Sintetis, Imbangan… | 17✓ 1✗ | [doc](project-explanations/day010b_sim_urban-flood-atlas-ruby.md) |
| 10c | 074 | sim | ruby | Atlas Irigasi & Stres Air Tanaman Lembah Sagara (Ruby Stdlib, 64 Tahap): Neraca Zona Aka… | 16✓ | [doc](project-explanations/day010c_sim_irrigation-atlas-ruby.md) |
| 10d | 075 | sim | rust | Ketahanan Termal Kampus Sekolah Kampus Arunika (Rust Murni, 64 Tahap): Neraca Energi 12… | 15✓ 1✗ | [doc](project-explanations/day010d_sim_school-heat-atlas-rust.md) |
| 10e | 076 | sim | go | Atlas Konektivitas Kepulauan Sagara (Go Murni, 64 Tahap): Konstelasi LEO Melingkar, Visi… | 15✓ | [doc](project-explanations/day010e_sim_leo-coverage-atlas-go.md) |
| 10f | 077 | sim | go | day010f_urban_noise_atlas_go | 17✓ | [doc](project-explanations/day010f_sim_urban-noise-atlas-go.md) |
| 10g | 078 | sim | rust | day010g_lifeline_resilience_atlas_rust | 16✓ | [doc](project-explanations/day010g_lifeline-resilience-atlas-rust.md) |
| 10h | 079 | sim | rust | day010h_coastal_fish_cold_chain_atlas_rust | 16✓ | [doc](project-explanations/day010h_coastal-fish-cold-chain-atlas-rust.md) |
| 10i | 080 | sim | cpp | Atlas Ekosistem Kepulauan Nawasagara (C++20) | 17✓ | [doc](project-explanations/day010i_four-ecosystem-agent-atlas.md) |
| 10i | 081 | sim | go | Atlas Ekosistem Kepulauan Nawasagara (Go) | 17✓ | [doc](project-explanations/day010i_four-ecosystem-agent-atlas.md) |
| 10j | 082 | sim | python | Atlas Biosekuriti Invasi Kepulauan Nawasagara (Python) | 17✓ | [doc](project-explanations/day010j_four-ecosystem-invasion-biosecurity-atlas.md) |
| 10j | 083 | sim | rust | Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust) | 17✓ | [doc](project-explanations/day010j_four-ecosystem-invasion-biosecurity-atlas.md) |
| 11a | 084 | sim | cpp | Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20) | 7✓ | [doc](project-explanations/day011a_software-security-federation-cpp.md) |
| 11b | 085 | sim | go | Atlas Konsorsium Sains Terbuka Nawasagara (Go) | 12✓ | [doc](project-explanations/day011b_open-science-consortium-go.md) |
| 11c | 086 | sim | go | Atlas Manajemen Lalu Lintas Orbit Sintetis (Go) | 12✓ | [doc](project-explanations/day011c_orbital-conjunction-atlas-go.md) |
| 11d | 087 | sim | python | Mottainai: Manajemen Simbiosis Industri Sirkular (Python) | 12✓ | [doc](project-explanations/day011d_sim_mottainai-circular-industry-python.md) |
| 11e | 088 | sim | c | Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11) | 14✓ 1◐ | [doc](project-explanations/day011e_nemawashi-c.md) |
| 11f | 089 | sim | go | Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go) | 19✓ | [doc](project-explanations/day011f_kintsugi-go.md) |
| 12a | 090 | sim | rust | Koryu: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis (Rust) | 24✓ | [doc](project-explanations/day012a_koryu-rust.md) |
| 13a | 091 | sim | c | Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis (C11) | 29✓ 1✗ | [doc](project-explanations/day013a_dujiangyan-c.md) |
| 13b | 092 | sim | c | Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11) | 38✓ | [doc](project-explanations/day013b_satoyama-c.md) |
| 13c | 093 | sim | c | Nagare: Federasi Likuiditas, Agunan, dan Kliring Antar-Lembaga Sintetis (C11) | 48 (ringkasan status tak tercatat) | [doc](project-explanations/day013c_nagare-c.md) |
| 13d | 094 | sim | c | Pingheng: Federasi Pertukaran Energi dan Kapasitas Jaringan Listrik Sintetis (C11) | 54✓ 3✗ 3hampa | [doc](project-explanations/day013d_pingheng-c.md) |
| 14a | 095 | sim | c | Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11) | 28✓ 1◐ 1✗ | [doc](project-explanations/day014a_shakkei-c.md) |
| 14b | 096 | sim | c | Xietong: Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis (C11) | 14✓ 1◐ | [doc](project-explanations/day014b_xietong-c.md) |
| 14c | 097 | sim | c | Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11) | 15✓ | [doc](project-explanations/day014c_gongsheng-c.md) |
| 14d | 098 | quant | rust | Asuransi portofolio dinamis CPPI, TIPP, dan OBPI dengan risiko gap eksak di bawah jump-d… | 13✓ 1✗ | [doc](project-explanations/day014d_quant_cppi-portfolio-insurance.md) |
| 14e | 099 | quant | go | Estimasi varians terintegrasi di bawah derau mikrostruktur | 13✓ 1✗ | [doc](project-explanations/day014e_quant_realized-variance-noise.md) |
| 14f | 100 | quant | python | Volatilitas lokal-stokastik (LSV) dengan metode partikel dan risiko model eksotik | 12✓ 2✗ | [doc](project-explanations/day014f_quant_lsv-particle-calibration.md) |
| 14g | 101 | quant | ruby | Deteksi titik perubahan Bayesian online (BOCPD) vs CUSUM dengan anchor enumerasi eksak | 12✓ 2✗ | [doc](project-explanations/day014g_quant_bocpd-change-point.md) |
| 14h | 102 | quant | rust | Uji sekuensial SPRT Wald, galat tipe-I akibat mengintip berulang, dan alpha-spending | 9✓ 1✗ | [doc](project-explanations/day014h_quant_sprt-peeking.md) |

## 4. Kriteria yang gagal dilaporkan apa adanya

Sesi dengan setidaknya satu kriteria `belum tercapai`: `4h`, `4i`, `4j`, `5a`, `5g`, `5i`, `5j`, `6a`, `6b`, `6c`, `7a`, `8c`, `8f`, `8g`, `8h`, `9a`, `9b`, `9c`, `10b`, `10d`, `13a`, `13d`, `14a`, `14d`, `14e`, `14f`, `14g`, `14h`. Contoh kegagalan yang dicatat jujur: ambang multiplisitas 3,007 vs 3,0 (14d), hipotesis arah yang salah (14e–14h), uji monotonisitas barrier yang gagal (14f), dan kalibrasi BOCPD ke ARL₀ yang tidak cocok (14g). Detail setiap sesi ada pada dokumen masing-masing (bagian *Status Pencapaian Berbasis Bukti*).

## 5. Pelajaran audit yang mengeras menjadi aturan

1. Cakupan pasangan dihitung dari bitmap, bukan konstanta (11e → 12a).
2. Neraca/ledger dengan komponen independen; residu nol harus bermakna.
3. Statistik butuh variasi stokastik nyata; SE-lantai; `hampa` untuk t > 1e3 atau d > 50.
4. Hipotesis dan ambang dikunci (hash SPEC) sebelum run; yang gagal dilaporkan.
5. Kontrol negatif harus plasebo nol menurut konstruksi.
6. Ambang uji Monte Carlo memakai koreksi multiplisitas (14d).
7. Baris kode dilaporkan sebagai baris logika vs total; tidak menggelembungkan dengan tabel bangkitan.
8. Satu tes saja per proyek; status memakai kosakata baku; `criteria_summary` dihitung dari data.
9. Jejak git ramping: satu `scenarios_all.csv.gz`, SVG dalam satu arsip deterministik, sampel 30–60 berkas.
10. Commit atas nama pemilik repo, tanpa trailer asisten; tidak ada push oleh agen.

## 6. Jejak penyimpanan

Pembersihan folder lokal dilakukan sekali setelah sesi ke-102 selesai (2026-12-04). **Git tidak diubah**: seluruh berkas terlacak tetap ada di riwayat dan di `origin`.

| | Sebelum | Sesudah |
|---|---:|---:|
| Folder kerja (`du`) | ± 2,7 GB | ± 1,1 GB |
| Berkas terlacak di git | 9.837 berkas, 191 MB | sama (tidak ada penghapusan di git) |
| Paket objek git (`size-pack`) | ± 95 MB | sama |

Yang dihapus dari folder lokal:

1. **Dapat dibuat ulang (≈ 1,1 GB, tidak terlacak):** `node_modules/`, `target/`, `build/`, `*.o`, `out/` hasil `make run`, `scenarios_all.csv` mentah, seluruh `svgs/` dan `traces/` yang tidak terlacak (isinya ada di `svgs_all.tar.gz` dan `scenarios_all.csv.gz`/`trace_*.csv.gz` terlacak).
2. **Terlacak tetapi besar (103 MB, 23 berkas):** arsip `scenarios_all.csv.gz` hari 11–14, beberapa trace `.csv.gz`, dan beberapa SVG > 1 MB disembunyikan dari folder kerja dengan `git sparse-checkout` (mode `--no-cone`); `git status` tetap bersih dan berkas tetap ada di git. Daftar polanya: `git sparse-checkout list`.

Yang sengaja **tidak** dihapus: `.venv/` (±470 MB, dipakai skrip repo), `outputs/*/results.json`, dokumen, kode, dan galeri/sampel terlacak.


## 7. Memulihkan berkas besar di folder lokal

Berkas besar yang dihapus dari folder kerja (tetapi tetap ada di git) dapat dipulihkan kapan saja:

```bash
git sparse-checkout disable          # pulihkan seluruh berkas terlacak
.venv/bin/python scripts/merge_scenarios.py extract <sesi>   # buka scenarios_all.csv dari arsip
.venv/bin/python scripts/bundle_svgs.py extract <sesi>        # buka seluruh SVG dari arsip
```

Berkas hasil kompilasi (`build/`, `target/`, `node_modules/`) dibuat ulang dengan `make`, `cargo build --release`, atau `go build` pada proyek terkait.
