# `day011a` — Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20)

Implementasi **C++20 murni (standard library saja)** untuk simulasi federasi **7 ekosistem perangkat lunak sintetis**, **256 entitas**, dan **78 peran kanonis** dalam merespons kompromi paket dan penyebaran kerentanan melalui rantai dependensi (`144` langkah waktu, `20.480` skenario faktorial, dan `65.280` interaksi berarah all-pairs per skenario).

> Seluruh data, aktor, paket, kerentanan, protokol, dan benchmark bersifat **100% sintetis**; proyek ini tidak membuat klaim keamanan untuk proyek atau organisasi nyata.

## Spesifikasi Utama

- **Entitas & Peran**: `256` entitas unik (`ENT_000`–`ENT_255`), `78` peran kanonis (`RL00`–`RL77` dalam 13 kelompok × 6 peran, setiap peran dipakai minimal 3 entitas).
- **Tujuh Ekosistem**: `E0_SOURCE_FORGE` (37), `E1_REGISTRY_INDEX` (37), `E2_BUILD_FOUNDRY` (37), `E3_DEPENDENCY_GRAPH` (37), `E4_IMAGE_HARBOR` (36), `E5_DISCLOSURE_SENTINEL` (36), `E6_PRODUCTION_FRONTLINE` (36).
- **Interaksi All-Pairs Berarah**: Tepat `256 × 255 = 65.280` pasangan berarah per skenario (`missing_pairs = 0`, `self_pairs = 0`), diproses di dalam loop 144 langkah waktu dan diaudit dengan bitmap kompak 8 KB.
- **Grid Faktorial & CRN**: `8 × 5 × 4 × 4 × 4 × 8 = 20.480` skenario; `32` sentinel × `128` replikasi × `8` kebijakan (`P0`–`P7`) = `32.768` evaluasi CRN.
- **Keluaran Kanonis (`outputs/day011a/`)**: `20.480` CSV skenario, `1.537` SVG valid (`<= 15 KB`), `33` trace sentinel & all-pairs referensi, CSV tahap `S01`–`S64` & benchmark per ekosistem, `atlas_index.html`, dan `results.json`.

## Perintah Build, Uji, dan Eksekusi

```bash
# Build dengan warning ketat (-Wall -Wextra -Wpedantic -Werror)
make all

# Unit test & selftest
make test
make selftest

# Hitung baris C++20 efektif
make lines

# Run skala kecil (256 skenario)
make small

# Uji determinisme worker 1 / 2 / 4
WORKERS=1 ./build/federation workers 1
WORKERS=2 ./build/federation workers 2
WORKERS=4 ./build/federation workers 4

# Full run kanonis ke outputs/day011a
WORKERS=4 SCALE=full ./build/federation run --out ../../../outputs/day011a

# Benchmark 3x full run (median & MAD)
WORKERS=4 SCALE=full ./build/federation bench
```
