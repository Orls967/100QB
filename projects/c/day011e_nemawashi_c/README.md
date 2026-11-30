# day011e — Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11)

> **Cakupan Sintetis**: Seluruh entitas (`ENT_000`–`ENT_679`), parameter kapasitas, mutu penyelarasan, biaya koordinasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**, bukan data operasional dunia nyata.

## Spesifikasi Utama

- **Entitas & Peran**: `680` entitas unik (`34` per ekosistem) dan `220` peran kanonis (`22` keluarga × `10` peran), seluruh peran dipakai `3`–`4` entitas.
- **20 Ekosistem Koordinasi**: `GridDispatch`, `PortBerth`, `RailCorridor`, `WaterBasin`, `UrbanTransit`, `ColdFreight`, `HospitalSurge`, `TelecomBackbone`, `AgriCoop`, `FactoryShift`, `AviationGate`, `FireRescue`, `FinClearing`, `MunicipalWaste`, `CampusMicrogrid`, `DistrictHeating`, `CloudCompute`, `DisasterLogistics`, `ConstructionSite`, dan `FestivalCrowd`.
- **Interaksi All-Pairs & Horison**: `461.720` pasangan berarah per skenario (`680 × 679`, `missing_pairs=0`, `self_pairs=0`) pada `420` langkah waktu.
- **Grid Faktorial & Tahapan**: `10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario (`sc_00000`–`sc_64799`) dan `110` tahap (`S01`–`S110`).
- **Output RAMPING**: `scenarios_all.csv.gz` (`64.800` baris, `3,6 MB`), `60` sampel `samples/sc_00000.csv`..`sc_00059.csv`, `svgs_all.tar.gz` (`4.370` SVG valid XML ≤ `15 KB`, `273 KB`), `traces/trace_all_011e.csv.gz` (`4,3 MB`), `results.json` (`5,8 KB`), dan `70.313` entri manifest logis.

## Perintah Makefile

```bash
make format      # Format kode sumber jika clang-format tersedia
make selftest    # Uji PRNG, 220 peran, 680 entitas, 60 fixture, kontrol negatif, bitmap 461.720 & paritas
make workers     # Uji paritas FNV-1a across WORKERS=1, 2, 4, 8
make small       # Mode kecil (180 skenario)
make bench       # Benchmark 3x (median & MAD)
make run         # Full run 64.800 skenario + gzip scenarios_all.csv.gz & trace_all_011e.csv.gz
make lines       # Hitung baris sumber C efektif (11.195 baris)
make clean       # Hapus build/
```
