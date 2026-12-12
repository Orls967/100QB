# Nunchi (`day024e` — Konsep Q08: Inversi Volatilitas Lokal Dupire & Ill-Posedness)

Proyek quant skala penuh berbasis TypeScript (`Node v24.21.0`, `0` dependensi runtime, hanya modul bawaan Node dan `devDependencies` terpin eksak `typescript@5.8.2`, `@types/node@22.13.10`) untuk mengaudit inversi volatilitas lokal Gatheral–Dupire $v_{\mathrm{loc}}(k, T) = \partial_T w / g(k, T)$ pada permukaan SSVI berstruktur waktu:

- **Lapis A (Klasifikasi Eksak `12.150.000.000.000.000` sel = `50.000×` `day024d` = `2.500.000.000×` `day024c`):** `81.000` permukaan × `1.500` jatuh tempo (`121.500.000` baris) × `100.000.000` strike. **Catatan kejujuran skala:** seluruh `1,215 × 10^16` sel **diklasifikasikan secara eksak** melalui pencarian akar ruang-`u` (`nunchiRowClassify`), penghitungan titik grid dengan aritmetika integer (`countIndicesInInterval`), dan verifikasi langsung `±3` sel di sekitar akar/ekstremum (bukan dievaluasi satu per satu). Akumulasi total menggunakan `BigInt` karena melampaui `Number.MAX_SAFE_INTEGER`.
- **Subset Brute Force (`243.000.000.000` sel = ukuran seluruh `day024d`):** `2.430` baris (`row_id ≡ 0 mod 50.000`) × `100.000.000` strike dievaluasi **sel demi sel** (`nunchiRowBruteforce`) untuk menguji ketepatan klasifikator (`H1`) dan identitas Gatheral–Durrleman (`A1` pada `243` baris = `24,3` miliar sel).
- **Lapis B (PDE Dupire Maju):** Crank–Nicolson + `4` setengah langkah Rannacher pada `12` permukaan bebas arbitrase `S12` (dipilih dari `|S_free| = 3.348`) × `2` resolusi (`kasar`: `Δk=0,004, ΔT=1/500`; `halus`: `Δk=0,002, ΔT=1/1.000`).
- **Lapis C (Ill-Posedness & Kurva Penguatan Noise):** `12` permukaan × `8` titik `(k, T)` × `5` resolusi `h` × `3` level noise `ε` × `64` seed = `92.160` replikasi, mencatat secara eksplisit `fd_invalid` (penyebut `<= 0`), `bias_h`, `amp(h, ε)`, `rmse`, dan `h*(ε)`.

## Ringkasan Hasil Final (`outputs/day024e/results.json`)

| Metrik | Nilai |
|---|---|
| `spec_sha256` | `d3f9c0fa6f9fd1e6b27e9b7f49447e52dad76fac96309317dd350cbba91168fd` |
| `grid_checksum_fnv1a` | `d594ce62b5cf1c64` (Run 1 = Run 2 bit-identik; `5/5` arsip `cmp` identik) |
| Paritas worker `1/2/4/8` & `--jitless` vs JIT (grid mini) | `70bad68a378f64b2` (identik di semua konfigurasi) |
| `cells_classified` / `cells_evaluated_bruteforce` | `12.150.000.000.000.000` (`1,215e16`) / `243.000.000.000` (`2,43e11`) |
| Distribusi kelas `1,215e16` sel | `ok = 12.017.296.724.574.992` (`98,9078%`), `butterfly = 132.703.275.425.008` (`1,0922%`), `calendar = 0` (`0%`) |
| `H1` klasifikator vs brute force (`243` miliar sel) | `0` baris berselisih dari `2.430` baris (`n_boundary_fixed = 0`) |
| Jangkar `A1`–`A10` | **`10/10` `tercapai`** (`A1 = 1,421e-14`, `A2 = 2,000e-12`, `A3 = 5,557e-15`, `A4 = 7,916e-16`, `A5 = 5,312e-5`, `A6 = 4,560e-13`, `A7 = 2,942e-14`, `A8 = 0,8187`, `A9 = 0`, `A10 = 3,025e-14`) |
| Hipotesis `H1`–`H10` | `6/10` `tercapai` (`H1`–`H5`, `H9`), **`4/10` `belum tercapai`** (`H6 = 9/12`, `H7 = 116/288`, `H8 = 115/288`, `H10 = 12/96`) |
| Kriteria `K01`–`K14` | **`10/14` `tercapai`, `4/14` `belum tercapai`** (`K08`, `K09`, `K11`, `K12`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []` |
| Runtime & RSS (`4` worker, `arm64`, `Node v24.21.0`) | `770,69 s` total (`classify = 155,60 s` / `5,12 µs/baris`; `bruteforce = 534,21 s` / `8,79 ns/sel`; `B = 1,58 s`; `C = 0,05 s`; `anchors = 5,75 s`), puncak RSS `260,36 MB`, `loop_allocs = 0` (proksi GC) |
| Volume & Struktur | `27` berkas terlacak (`<= 60`), `1` tes (`tests/selftest.test.ts`), `logic_lines_total = 5.033` (`catalog = 71`, `non_catalog = 4.962`), `theory_items_total = theory_items_unique = 24` |

## Mengapa 4 Kriteria (`K08`, `K09`, `K11`, `K12`) Berstatus `belum tercapai`

- **`H6` (`K08`):** Seluruh `12/12` permukaan PDE Dupire memulihkan harga Black jauh di bawah toleransi (`A5 = 5,312e-5 <= 1e-3`), tetapi `3/12` permukaan (`sid ∈ {15484, 50014, 76849}`) mengalami penurunan orde Crank–Nicolson ke `0,71`–`1,46` akibat singularitas hukum pangkat jangka pendek $v_{\mathrm{loc}}(k, T) \propto T^{-\gamma}$ saat $T \to 0$ (`9/12` memenuhi `[1,5; 2,5]`, ambang `>= 10/12`).
- **`H7`, `H8`, `H10` (`K09`, `K11`) dan `K12`:** Pada grid noise tetap (`ε ∈ {10^{-6}, 10^{-5}, 10^{-4}}`, `h ∈ [0,0025; 0,04]`), simpangan baku noise penyebut $\sqrt{6}\varepsilon/h^2$ mencapai `39,2` pada `(ε=10^{-4}, h=0,0025)`—melampaui penyebut Dupire sejati $\partial_{kk} c - \partial_k c$ (`~10^{-6}` di OTM `k=0,4` hingga `~2` di ATM). Rasio $v_{\mathrm{FD}}$ keluar dari rezim linear asimtotik masuk ke rezim ledakan rasio Cauchy (`15.100/92.160` replikasi `fd_invalid`), menjatuhkan monotonitas `H7` dari `81/96` pada `ε = 10^{-6}` menjadi `1/96` pada `ε = 10^{-4}`, serta menekan `h*` ke batas atas `0,04`. Syarat gagal (b) dan (d) terpicu apa adanya (`main_claim_failed = true`).

## Perintah

```bash
npm ci
npm run build
npm test
npm run small
npm run workers
npm run verify
npm run run
```

CLI juga mendukung `--mode small|full`, `--workers N`, `--out DIR`, `--check-parity`, `--compare-with PATH`, `--dump-rows PATH`, dan `--dump-cells ROW_ID I0 N`. Rincian rumus dan spesifikasi terkunci berada di `SPEC.md`; pembahasan ilmiah lengkap berada di `docs/project-explanations/day024e_quant_nunchi-dupire.md`.
