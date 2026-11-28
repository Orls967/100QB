# Hari 10a (`day010a`) — Atlas Automata Seluler (`ca_atlas`, Ruby Murni 85 Tahap)

Implementasi murni Ruby stdlib (`json`, `digest`, `set`, `zlib`, `fileutils`, `optparse`; tanpa gem eksternal, bersih di bawah `ruby -w`, target **3.500–5.500 baris** modular di `bin/ca_atlas` dan `lib/ca_atlas/*.rb`) untuk eksplorasi menyeluruh dan verifikasi aljabar automata seluler.

## Keluarga & Cabang Utama
- **E1 — 256 Aturan Dasar (ECA, $r=1, k=2$)**: Diagram ruang-waktu benih tunggal & acak (`512` SVG), metrik per aturan ($k=1..8$ entropi blok, Zlib, Derrida, transien/siklus cincin, GoE, klasifikasi Wolfram a priori vs kanonik).
- **E2 — Totalistik 2-Warna Jangkauan 2 (`0..63`)**: Jumlah 5 tetangga pada cincin periodik, atlas `64` kode + `64` SVG.
- **E3 — Totalistik 3-Warna Radius 1 (`0..2186`)**: Semua `2.187` aturan dievaluasi, histogram indikator kompleksitas, dan `400` SVG subset deterministik (`top 100` + `300` acak berstrata).
- **E4 — Aturan Acak Jangkauan 2 (`32` Entri, Langton $\lambda$)**: `3.300` aturan berstrata pada $\lambda = k/32 \in [0, 1]$, kurva kompleksitas vs $\lambda$, dan uji Spearman.
- **E5 — 2D Luar-Totalistik Life-Like (`B/S`)**: Conway (`B3/S23`: blinker, block, glider, R-pentomino, Acorn tanpa lilitan) + `126` aturan terpilih + `85` aturan acak dengan penjumlahan tetangga *bit-sliced* (boolean half/full adder), plus peta fase `|B| x |S|`.
- **E6 — Semut Langton Umum**: Semut klasik `RL` (deteksi otomatis jalan raya periodik) dan semua `254` kata `L/R` panjang $1..7$, reversibilitas eksak, klasifikasi otomatis, serta eksplorasi 2-semut.
- **E7 — CA Reversibel Orde-Dua (Fredkin & Margolus)**: `256` aturan Fredkin 1D ($x_{t+1} = f_r(x_t) \oplus x_{t-1}$) + `6` aturan blok $2\times 2$ Margolus dengan verifikasi maju-mundur eksak.
- **E8 — Struktur Eksak (Graf de Bruijn & Simetri Burnside)**: Matriks transfer $M_0, M_1$ pada $B(2,2)$, penghitungan pra-bayangan eksak vs brute force ($N=4..14$), kriteria Hedlund/Welch, entropi topologis DFA minimal (iterasi pangkat tergeser, `tol=1e-10`), serta kelas simetri $V_4$ Burnside vs enumerasi orbit (`88` kelas).

## Penggunaan

```sh
rake selftest                  # satu-satunya suite tes
rake lines                     # verifikasi 3.500-5.500 baris Ruby
rake run                       # eksekusi penuh 85 tahap (WORKERS=4)
rake run SCALE=small           # uji cepat ke out_small/ tanpa menimpa hasil resmi
rake group\[A\]                # jalankan kelompok tahap tertentu A..H
ruby -w -Ilib bin/ca_atlas workers 4
```
