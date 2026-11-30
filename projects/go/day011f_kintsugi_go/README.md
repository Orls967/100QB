# day011f — Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go)

> **Cakupan Sintetis**: Seluruh lembaga (`ENT_000`–`ENT_849`), koleksi, parameter kerusakan/fixity, biaya migrasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**, bukan data operasional atau analisis warisan budaya dunia nyata.

## Spesifikasi Utama

- **Entitas & Peran**: `850` entitas unik (`34` per ekosistem) dan `275` peran kanonis (`25` keluarga × `11` peran), seluruh peran dipakai `3`–`4` entitas.
- **25 Ekosistem Pelestarian**: `PaperManuscript`, `PhotoNegative`, `FilmReel`, `MagneticTape`, `VinylShellac`, `OpticalDisc`, `BornDigitalDocs`, `WebArchive`, `SourceCodeHeritage`, `ScientificDatasets`, `MapsAtlases`, `ArchitectureDrawings`, `TextileArtifacts`, `CeramicsArchaeology`, `OralHistories`, `LanguageCorpora`, `NewspaperMicrofilm`, `ProvenanceRegistry`, `LegalRecords`, `NaturalHistorySpecimens`, `HerbariumSeedbank`, `SoftwareGamePreservation`, `SatelliteImagery`, `MusicScoresRecordings`, dan `CommunityHeritageItems`.
- **Interaksi All-Pairs & Horison**: `721.650` pasangan berarah per skenario (`850 × 849`), dengan `observed_pairs`, `missing_pairs`, dan `self_pairs` dihitung nyata dari bitmap per-skenario pada `525` langkah waktu.
- **Grid Faktorial & Tahapan**: `10 × 9 × 5 × 4 × 5 × 9 = 81.000` skenario (`sc_00000`–`sc_80999`) dan `138` tahap (`S01`–`S138`).
- **Output RAMPING**: `scenarios_all.csv.gz` (`81.000` baris, `0` kolom konstan), `60` sampel `samples/sc_00000..00059.csv`, `svgs_all.tar.gz` (`5.564` SVG valid XML ≤ `15 KB`), `traces/trace_all_011f.csv.gz`, `results.json` (`< 200 KB`), dan `87.965` entri manifest logis.

## Perintah Makefile

```bash
make format      # Jalankan gofmt -w pada cmd dan internal
make vet         # Jalankan go vet ./... dan cek gofmt -l
make selftest    # Uji PRNG, 275 peran, 850 entitas, 75 fixture, kontrol negatif (termasuk lubang pasangan) & paritas
make workers     # Uji paritas FNV-1a across WORKERS=1, 2, 4, 8
make small       # Mode kecil (180 skenario)
make bench       # Benchmark 3x (median & MAD)
make run         # Full run 81.000 skenario + gzip scenarios_all.csv.gz & trace_all_011f.csv.gz
make verify      # Bundel SVG, verifikasi bit-per-bit arsip, dan sinkronkan results.json
make lines       # Hitung baris logika Go (2.353 baris)
make clean       # Hapus bin/ dan build/
```
