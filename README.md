# 100QB

![Python](https://img.shields.io/badge/python-3.11%2B-blue)
![License: MIT](https://img.shields.io/badge/license-MIT-green)
![Baseline](https://img.shields.io/badge/target-200%20sesi-orange)

**100QB** adalah project eksplorasi kuantitatif dan simulasi: gabungan **100 Days of Quant** dan **Kebun Simulasi**.
Setiap sesi menghasilkan **satu Jupyter notebook atau proyek komputasi multi-bahasa yang selesai**, tentang topik keuangan kuantitatif atau simulasi ilmiah.

## 🎯 Tentang nama 100QB dan target

Fase pertama (sesi 001–100) **sudah selesai** dan dirangkum di **[docs/REKAP_100QB.md](docs/REKAP_100QB.md)**. Fase kedua memperluas target menjadi **200QB** (sesi 101–200); standarnya ada di **[docs/PENGEMBANGAN_200QB.md](docs/PENGEMBANGAN_200QB.md)**. Nama repositori tetap 100QB.

Nama **100QB** hanyalah *baseline* sementara untuk memotivasi progres; targetnya **fleksibel dan dinamis menyesuaikan perkembangan projek** (sudah dibesarkan menjadi 200QB; dapat ditambah jenis baru selain `quant` dan `sim`). Angka progres pada tabel menghitung **sesi** (tiap notebook atau proyek yang diselesaikan) berurutan dari `001` tanpa label bonus, bukan nomor topik daftar `ROADMAP.md`. Hanya sesi `1a` dan `1b` yang berasal langsung dari daftar ROADMAP, sedangkan sisanya merupakan sesi bebas yang dicatat apa adanya; `docs/ROADMAP.md` tetap menjadi daftar rencana terpisah dan dicentang secara manual.

## 💡 Konsep

Setiap notebook harian masuk ke salah satu dari dua jenis:

| Jenis | Isi | Contoh topik |
|-------|-----|--------------|
| `quant` | Konsep keuangan/kuantitatif, memakai data nyata (yfinance) atau data simulasi | return, volatilitas, Sharpe, Monte Carlo harga saham, VaR, GBM, Black-Scholes, korelasi, backtest sederhana |
| `sim` | Simulasi atau perhitungan iseng ("Kebun Simulasi") | estimasi π Monte Carlo, Game of Life, fraktal Mandelbrot, random walk, antrean, gerak peluru, peluruhan radioaktif |

Daftar lengkap 100 topik (dari dasar ke lanjut) ada di **[docs/ROADMAP.md](docs/ROADMAP.md)**.

Standar sesi 103–200: [docs/PENGEMBANGAN_200QB.md](docs/PENGEMBANGAN_200QB.md).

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
**Progres: 178/200 sesi (89%)** · quant: 85 · sim: 93

Sesi 001–100 sudah selesai dan dirangkum di [docs/REKAP_100QB.md](docs/REKAP_100QB.md); tabel di bawah mulai dari sesi 101.

| Hari | No. Sesi | Jenis | Bahasa | Topik | Tanggal | Notebook / Kode |
|:----:|:--------:|:-----:|:------:|-------|---------|-----------------|
| 14g | 101 | `quant` | `ruby` | Deteksi titik perubahan Bayesian online (BOCPD) vs CUSUM dengan anchor enumerasi eksak | 2026-12-03 | [day014g_bocpd_change_point](projects/ruby/day014g_bocpd_change_point) |
| 14h | 102 | `quant` | `rust` | Uji sekuensial SPRT Wald, galat tipe-I akibat mengintip berulang, dan alpha-spending | 2026-12-03 | [day014h_sprt_peeking](projects/rust/day014h_sprt_peeking) |
| 15a | 103 | `sim` | `c` | Hanse: Federasi Penjadwalan Dermaga dan Jalur Pelayaran Antar-Pelabuhan Sintetis (C11) | 2026-12-04 | [day015a_hanse_c](projects/c/day015a_hanse_c) |
| 15b | 104 | `sim` | `c` | Bocage: Federasi Jaringan Penyerbukan dan Rute Perpindahan Sarang Lebah Sintetis (C11) | 2026-12-04 | [day015b_bocage_c](projects/c/day015b_bocage_c) |
| 15c | 105 | `sim` | `c` | Limes: Federasi Berbagi Sumber Daya Pemadam Kebakaran Lahan Antar-Wilayah Sintetis (C11) | 2026-12-04 | [day015c_limes_c](projects/c/day015c_limes_c) |
| 15d | 106 | `sim` | `c` | Terroir: Federasi Kredit Karbon Hutan, Permanensi, Risiko Pembalikan, dan Kolam Penyangga Sintetis (C11) | 2026-12-04 | [day015d_terroir_c](projects/c/day015d_terroir_c) |
| 15e | 107 | `sim` | `c` | Epidosis: Federasi Bank Benih dan Pertukaran Varietas Sintetis (C11, Konsep S05) | 2026-12-04 | [day015e_epidosis_c](projects/c/day015e_epidosis_c) |
| 15f | 108 | `sim` | `c` | Kleroterion: Simulasi Federasi Alokasi Donor Darah dan Organ Sintetis (C11, Konsep S06) | 2026-12-04 | [day015f_kleroterion_c](projects/c/day015f_kleroterion_c) |
| 16a | 109 | `sim` | `c` | Cursus: Simulasi Federasi Pos dan Kurir Jarak Terakhir Sintetis (C11, Konsep S07) | 2026-12-05 | [day016a_cursus_c](projects/c/day016a_cursus_c) |
| 16b | 110 | `sim` | `cpp` | stoa_interlibrary_loan_federation | 2026-12-05 | [day016b_stoa_cpp](projects/cpp/day016b_stoa_cpp) |
| 16c | 111 | `sim` | `go` | Dugnad: Simulasi Federasi Brigade Relawan Darurat Sintetis | 2026-12-05 | [day016c_dugnad_go](projects/go/day016c_dugnad_go) |
| 16d | 112 | `sim` | `python` | Logos: Federasi Kapasitas Bahasa, Pelatihan, dan Tinjauan Mutu Sintetis | 2026-12-05 | [day016d_logos_py](projects/python/day016d_logos_py) |
| 16e | 113 | `sim` | `go` | Hydria: Federasi Energi Pasang Surut, Gelombang, Korosi, dan Integrasi Jaringan Sintetis | 2026-12-05 | [day016e_hydria_go](projects/go/day016e_hydria_go) |
| 16f | 114 | `sim` | `typescript` | Alpage: Federasi Air Lelehan Gletser, Penyimpanan Hulu, dan Alokasi Hilir Sintetis | 2026-12-05 | [day016f_alpage_ts](projects/typescript/day016f_alpage_ts) |
| 17a | 115 | `sim` | `rust` | Polder: Federasi Rawa dan Mangrove Penyangga Pesisir Sintetis | 2026-12-06 | [day017a_polder_rs](projects/rust/day017a_polder_rs) |
| 17b | 116 | `sim` | `rust` | Mezzadria: Federasi Siklus Hara Tanah Antarpertanian Sintetis | 2026-12-06 | [day017b_mezzadria_rs](projects/rust/day017b_mezzadria_rs) |
| 17c | 117 | `sim` | `go` | Tatara: Federasi Penutupan Tambang dan Pengelolaan Limbah Tailing Sintetis | 2026-12-06 | [day017c_tatara_go](projects/go/day017c_tatara_go) |
| 17d | 118 | `sim` | `go` | Antikythera: Federasi Pusat Data, Pendinginan, dan Jadwal Komputasi Sintetis | 2026-12-06 | [day017d_antikythera_go](projects/go/day017d_antikythera_go) |
| 17e | 119 | `sim` | `cpp` | Taxis: Federasi Jadwal Kereta dan Rotasi Rangkaian Sintetis | 2026-12-06 | [day017e_taxis_cpp](projects/cpp/day017e_taxis_cpp) |
| 18a | 120 | `sim` | `go` | Meguri: Federasi Berbagi Sepeda dan Skuter serta Penyeimbangan Armada Sintetis | 2026-12-07 | [day018a_meguri_go](projects/go/day018a_meguri_go) |
| 18b | 121 | `sim` | `go` | Kimjang: Federasi Makanan Sekolah dan Bank Pangan Sintetis | 2026-12-07 | [day018b_kimjang_go](projects/go/day018b_kimjang_go) |
| 18c | 122 | `sim` | `rust` | Meitheal: Federasi Stok Obat Esensial dan Kekosongan Apotek Sintetis | 2026-12-07 | [day018c_meitheal_rs](projects/rust/day018c_meitheal_rs) |
| 18d | 123 | `sim` | `cpp` | Transhumance: Federasi Koridor Satwa dan Perlintasan Jalan Sintetis | 2026-12-07 | [day018d_transhumance_cpp](projects/cpp/day018d_transhumance_cpp) |
| 18e | 124 | `sim` | `cpp` | Zunft: Federasi Restorasi Warisan Budaya dan Guild Pengrajin Sintetis | 2026-12-07 | [day018e_zunft_cpp](projects/cpp/day018e_zunft_cpp) |
| 18f | 125 | `sim` | `cpp` | Gye: Federasi Pool Asuransi Mutual Petani Sintetis | 2026-12-07 | [day018f_gye_cpp](projects/cpp/day018f_gye_cpp) |
| 18g | 126 | `sim` | `rust` | Waterschap: Federasi Sedimen Sungai dan Pengerukan Sintetis | 2026-12-07 | [day018g_waterschap_rs](projects/rust/day018g_waterschap_rs) |
| 18h | 127 | `quant` | `ruby` | Eranos: kredibilitas Bühlmann–Straub, estimasi parameter struktural dan efek heterogenitas | 2026-12-07 | [day018h_eranos_credibility](projects/ruby/day018h_eranos_credibility) |
| 18i | 128 | `sim` | `cpp` | Clepsydra: Federasi Desalinasi dan Daur Ulang Air Sintetis | 2026-12-07 | [day018i_clepsydra_cpp](projects/cpp/day018i_clepsydra_cpp) |
| 18j | 129 | `sim` | `rust` | Pharos: Federasi Jaringan Stasiun Cuaca dan Asimilasi Data Sintetis | 2026-12-07 | [day018j_pharos_rs](projects/rust/day018j_pharos_rs) |
| 18k | 130 | `sim` | `rust` | Madang: Federasi Telemedisin Pedesaan dan Rujukan Sintetis | 2026-12-07 | [day018k_madang_rs](projects/rust/day018k_madang_rs) |
| 18l | 131 | `sim` | `cpp` | Agora: Federasi Pasar Terbuka dan Pedagang Kaki Lima Sintetis | 2026-12-07 | [day018l_agora_cpp](projects/cpp/day018l_agora_cpp) |
| 19a | 132 | `sim` | `rust` | Xenia: Federasi Penerimaan Pengungsi dan Sponsor Komunitas Sintetis | 2026-12-08 | [day019a_xenia_rs](projects/rust/day019a_xenia_rs) |
| 19b | 133 | `sim` | `cpp` | Komorebi: Federasi Jaringan Pengisian Kendaraan Listrik Sintetis | 2026-12-08 | [day019b_komorebi_cpp](projects/cpp/day019b_komorebi_cpp) |
| 19c | 134 | `sim` | `rust` | Hanami: Federasi Daya Dukung Wisata dan Kerumunan Musiman Sintetis | 2026-12-08 | [day019c_hanami_rs](projects/rust/day019c_hanami_rs) |
| 19d | 135 | `sim` | `rust` | Kairos: Federasi Gawat Darurat dan Dispatch Ambulans Sintetis | 2026-12-08 | [day019d_kairos_rs](projects/rust/day019d_kairos_rs) |
| 20a | 136 | `sim` | `go` | Bottega: Federasi Magang dan Pencocokan Pasar Kerja Sintetis | 2026-12-09 | [day020a_bottega_go](projects/go/day020a_bottega_go) |
| 20b | 137 | `sim` | `cpp` | Annona: Federasi Koperasi Komoditas dan Lumbung Sintetis | 2026-12-09 | [day020b_annona_cpp](projects/cpp/day020b_annona_cpp) |
| 20c | 138 | `sim` | `c` | Cloaca: Federasi Sanitasi Permukiman Informal Sintetis | 2026-12-09 | [day020c_cloaca_c](projects/c/day020c_cloaca_c) |
| 21a | 139 | `sim` | `go` | Ondol: Federasi Pemanas Distrik dan Retrofit Gedung Sintetis | 2026-12-10 | [day021a_ondol_go](projects/go/day021a_ondol_go) |
| 21b | 140 | `sim` | `cpp` | Allmend: Federasi Padang Gembala Bersama Sintetis | 2026-12-10 | [day021b_allmend_cpp](projects/cpp/day021b_allmend_cpp) |
| 21c | 141 | `sim` | `c` | Iriai: Federasi Hutan Komunal dan Kayu Bakar Sintetis | 2026-12-10 | [day021c_iriai_c](projects/c/day021c_iriai_c) |
| 21d | 142 | `quant` | `go` | Kosmos: Quasi-Monte Carlo Sobol Teracak vs Monte Carlo dan Dimensi Efektif | 2026-12-10 | [day021d_kosmos_sobol](projects/go/day021d_kosmos_sobol) |
| 21e | 143 | `quant` | `cpp` | Chronos: Opsi Lookback Floating/Fixed, Bias Monitoring Diskret, dan Koreksi Jembatan Brownian | 2026-12-10 | [day021e_chronos_lookback](projects/cpp/day021e_chronos_lookback) |
| 21f | 144 | `quant` | `python` | Metis: Osilasi Crank-Nicolson pada Payoff Diskontinu dan Efek Startup Rannacher | 2026-12-10 | [day021f_metis_rannacher](projects/python/day021f_metis_rannacher) |
| 21g | 145 | `quant` | `ruby` | Nomos: Hedging Diskret dengan Biaya Transaksi Proporsional dan Volatilitas Modifikasi Leland | 2026-12-10 | [day021g_nomos_leland](projects/ruby/day021g_nomos_leland) |
| 21h | 146 | `quant` | `typescript` | Techne: Ekstraksi Kerapatan Risk-Neutral Breeden-Litzenberger, Amplifikasi Noise, dan Regularisasi Bebas Arbitrase | 2026-12-10 | [day021h_techne_breeden](projects/typescript/day021h_techne_breeden) |
| 21i | 147 | `quant` | `go` | Meraki: Shrinkage Kovarian Linear Ledoit-Wolf (2004), Intensitas Optimal Oracle, dan Risiko Portofolio Dimensi Tinggi | 2026-12-10 | [day021i_meraki_shrinkage](projects/go/day021i_meraki_shrinkage) |
| 21j | 148 | `quant` | `cpp` | Eunomia: Opsi Barrier dengan Monitoring Diskret, Rumus Reiner-Rubinstein, dan Koreksi BGK | 2026-12-10 | [day021j_eunomia_barrier](projects/cpp/day021j_eunomia_barrier) |
| 21k | 149 | `quant` | `python` | Phronesis: Bias Longstaff-Schwartz dan Batas Atas Dual Martingale pada Opsi Bermudan | 2026-12-10 | [day021k_phronesis_lsmc](projects/python/day021k_phronesis_lsmc) |
| 21l | 150 | `quant` | `ruby` | Harmonia: Risk Parity / Equal Risk Contribution — Keunikan, Konveksitas Spinu, dan Stabilitas Estimasi | 2026-12-10 | [day021l_harmonia_riskparity](projects/ruby/day021l_harmonia_riskparity) |
| 21m | 151 | `quant` | `typescript` | Oikos: Penyesuaian Quanto dan Compo Lintas Mata Uang — Drift Kuanto, PDE 2D ADI, Girsanov MC, dan Dynamic Hedging | 2026-12-10 | [day021m_oikos_quanto](projects/typescript/day021m_oikos_quanto) |
| 21n | 152 | `quant` | `go` | Cynefin: Model Kou, Empat Mesin Harga Independen, dan Divergensi terhadap Merton pada Momen Dicocokkan | 2026-12-10 | [day021n_cynefin_kou](projects/go/day021n_cynefin_kou) |
| 21o | 153 | `quant` | `cpp` | Symposion: Replikasi Variance Swap dengan Strike Diskret terhadap Varians Wajar Heston | 2026-12-10 | [day021o_symposion_varswap](projects/cpp/day021o_symposion_varswap) |
| 21p | 154 | `sim` | `typescript` | Jiaozi: Federasi Mata Uang Lokal dan Sirkulasi Token Komunitas Sintetis | 2026-12-10 | [day021p_jiaozi_ts](projects/typescript/day021p_jiaozi_ts) |
| 22a | 155 | `quant` | `python` | Isegoria: Ekuilibrium Kyle (1985), Konvergensi Dampak Harga Multi-Lelang, dan Efisiensi Informasi | 2026-12-11 | [day022a_isegoria_kyle](projects/python/day022a_isegoria_kyle) |
| 22b | 156 | `sim` | `go` | Hutong: Federasi Keselamatan Kebakaran Kota Padat Sintetis | 2026-12-11 | [day022b_hutong_go](projects/go/day022b_hutong_go) |
| 22c | 157 | `sim` | `cpp` | Catasto: Federasi Pendaftaran Tanah dan Sengketa Batas Sintetis | 2026-12-11 | [day022c_catasto_cpp](projects/cpp/day022c_catasto_cpp) |
| 22d | 158 | `quant` | `cpp` | Utsuroi: Transisi Fase Spike Kovarian Sampel dan Denoising Marchenko–Pastur untuk Portofolio Varians Minimum | 2026-12-11 | [day022d_utsuroi_marchenko](projects/cpp/day022d_utsuroi_marchenko) |
| 22e | 159 | `quant` | `python` | Lagom: Teori Portofolio Stokastik, Bobot Diversitas, dan Tanda Pertumbuhan Relatif terhadap Pasar | 2026-12-11 | [day022e_lagom_spt](projects/python/day022e_lagom_spt) |
| 22f | 160 | `quant` | `typescript` | Autarkeia: Imunisasi Redington, Dominansi Konveks, dan Kegagalan pada Pergeseran Kurva Non-Paralel | 2026-12-11 | [day022f_autarkeia_immunization](projects/typescript/day022f_autarkeia_immunization) |
| 22g | 161 | `quant` | `go` | Tanomoshi: Migrasi Kredit, Embeddability Generator Markov, dan Kegagalan Estimasi Kohort Berhingga | 2026-12-11 | [day022g_tanomoshi_migration](projects/go/day022g_tanomoshi_migration) |
| 22h | 162 | `quant` | `typescript` | Dehesa: Penghalang Dividen Optimal de Finetti, Bentuk Tertutup Klaim Eksponensial, dan Kegagalan Optimalitas pada Sudut | 2026-12-11 | [day022h_dehesa_definetti](projects/typescript/day022h_dehesa_definetti) |
| 22i | 163 | `quant` | `go` | Hyangyak: Jarak ke Gagal Bayar Merton/KMV, Titik Tetap Volatilitas Aset, dan Perambatan Galat Pengukuran | 2026-12-11 | [day022i_hyangyak_kmv](projects/go/day022i_hyangyak_kmv) |
| 22j | 164 | `quant` | `go` | Piaohao: Run Bank Diamond–Dybvig, Pohon Klasifikasi Ekuilibrium, dan Ambang Sunspot | 2026-12-11 | [day022j_piaohao_diamond](projects/go/day022j_piaohao_diamond) |
| 22k | 165 | `quant` | `go` | Forum: Pembuat Pasar LMSR, Kerugian Terburuk b ln n, dan Identitas Kerugian Harapan terhadap Divergensi KL | 2026-12-11 | [day022k_forum_lmsr](projects/go/day022k_forum_lmsr) |
| 23a | 166 | `quant` | `go` | Pnyx: Lelang Harga Pertama, Ekuilibrium Bayes–Nash Tertutup, dan Kegagalan Konvergensi Dinamika Respons Terbaik | 2026-12-12 | [day023a_pnyx_bidding](projects/go/day023a_pnyx_bidding) |
| 23b | 167 | `quant` | `go` | Mesta: Indeks Gittins Bandit Bernoulli Berdiskon, Keoptimalan Kebijakan Indeks, dan Celah Kebijakan Serakah | 2026-12-12 | [day023b_mesta_gittins](projects/go/day023b_mesta_gittins) |
| 23c | 168 | `quant` | `go` | Koinonia: Spread Glosten–Milgrom, Posterior Bayes Tertutup, dan Pembelajaran Harga dengan Trader Berinformasi | 2026-12-12 | [day023c_koinonia_glosten](projects/go/day023c_koinonia_glosten) |
| 23d | 169 | `quant` | `go` | Dougong: Baum–Welch untuk HMM Diskret, Monotonitas EM, dan Batas Identifiabilitas Pemilihan Model BIC | 2026-12-12 | [day023d_dougong_baumwelch](projects/go/day023d_dougong_baumwelch) |
| 23e | 170 | `quant` | `go` | Tulou: Sistem Bonus-Malus, Distribusi Stasioner Kelas Premi, Relativitas Optimal, dan Efisiensi Loimaranta | 2026-12-12 | [day023e_tulou_bonusmalus](projects/go/day023e_tulou_bonusmalus) |
| 23f | 171 | `quant` | `go` | Wuxing: Risiko Entropik, Representasi Dual KL, Aditivitas Independen, dan Sensitivitas Ekor Berat | 2026-12-12 | [day023f_wuxing_entropic](projects/go/day023f_wuxing_entropic) |
| 24a | 172 | `quant` | `go` | Kaizen: Kaplan–Meier, Nelson–Aalen, Kalibrasi Greenwood, dan Dampak Sensor pada MLE Eksponensial dan Weibull | 2026-12-13 | [day024a_kaizen_hazard](projects/go/day024a_kaizen_hazard) |
| 24b | 173 | `quant` | `go` | Jeong: Pengendalian False Discovery Rate dengan Benjamini–Hochberg, Ketergantungan, dan Daya terhadap Holm dan Bonferroni | 2026-12-13 | [day024b_jeong_fdr](projects/go/day024b_jeong_fdr) |
| 24c | 174 | `quant` | `go` | Hanok: Prepayment PSA 4,86 Juta Sel, OAS Hull–White, Konveksitas Negatif, dan Punuk Biaya Opsi MBS | 2026-12-13 | [day024c_hanok_psa](projects/go/day024c_hanok_psa) |
| 24d | 175 | `quant` | `cpp` | Bojagi: Atlas Butterfly SVI 243 Miliar Sel, Syarat Gatheral–Jacquier SSVI, Kalender, dan Kalibrasi Quasi-Eksplisit Bebas Arbitrase Statis | 2026-12-13 | [day024d_bojagi_svi](projects/cpp/day024d_bojagi_svi) |
| 24e | 176 | `quant` | `typescript` | Nunchi: Klasifikasi Volatilitas Lokal Dupire 12,15 Kuadriliun Sel, Brute Force 243 Miliar Sel, PDE Dupire Maju, dan Kurva Penguatan Noise | 2026-12-13 | [day024e_nunchi_dupire](projects/typescript/day024e_nunchi_dupire) |
| 24f | 177 | `quant` | `typescript` | Onggi: Batas Bebas Opsi Rusia Shepp–Shiryaev pada 607,5 Triliun Triliun Sel, Brute Force 243 Miliar Sel, Lebar Kabur Smooth Fit, dan Kebijakan Ambang Monte Carlo | 2026-12-13 | [day024f_onggi_russian](projects/typescript/day024f_onggi_russian) |
| 24g | 178 | `quant` | `typescript` | Xunhuan: Ambang Likuidasi OU Leung–Li pada 30,375 Septiliun Sel, Brute Force 243 Miliar Sel, Optimalitas Ambang, dan Smooth Fit | 2026-12-13 | [day024g_xunhuan_leungli](projects/typescript/day024g_xunhuan_leungli) |
<!-- PROGRESS:END -->

## 📄 Lisensi

Dirilis di bawah [lisensi MIT](LICENSE).
