# day011d — Mottainai: Manajemen Simbiosis Industri Sirkular (Python)

> **Cakupan Sintetis**: Seluruh entitas (`ENT_000`–`ENT_543`), harga, parameter mutu/kontaminasi, profil proses, emisi sintetis, benchmark, dan hasil dalam proyek ini bersifat **100% sintetis**. Keluaran merupakan metrik model konseptual dan **bukan** data operasional pabrik maupun penilaian siklus hidup (LCA) dunia nyata.

## Spesifikasi Utama

- **Entitas & Peran**: `544` entitas unik (`34` per ekosistem) dan `176` peran kanonis (`22` keluarga × `8` peran), seluruh peran digunakan `3`–`4` entitas.
- **16 Ekosistem Industri Sirkular**: `SteelLoop`, `AluCycle`, `GlassReturn`, `PolymerSort`, `TextileFiber`, `BatteryLoop`, `EwasteHarvest`, `BuildMinerals`, `TimberCascade`, `BioCycle`, `WaterReuse`, `PackReturn`, `WasteHeatExchange`, `CriticalMinerals`, `RepairMarket`, dan `DemolitionExchange`.
- **Interaksi All-Pairs & Horison**: `295.392` pasangan berarah per skenario (`544 × 543`), terdistribusi pada `336` langkah waktu dengan `expected_pairs=295392`, `observed_pairs=295392`, `missing_pairs=0`, `self_pairs=0`.
- **Grid Faktorial & Tahapan**: `8 × 9 × 5 × 4 × 4 × 9 = 51.840` skenario (`sc_00000`–`sc_51839`) dan `88` tahap (`S01`–`S88`).
- **Keluaran Kanonis**: `51.840` CSV skenario, `4.096` SVG valid XML (`≤ 15 KB`), `48` trace sentinel + trace referensi `295.392` baris, `16` berkas ekosistem, `88` artefak tahap, `mottainai_gallery.html`, dan `results.json` (`56.092` berkas total).

## Perintah Uji, Benchmark, dan Eksekusi

```bash
# 1. Kompilasi & pemeriksaan sintaks Python
../../../.venv/bin/python -m compileall -q src tests

# 2. Unit test (39 test)
../../../.venv/bin/python -m pytest -q

# 3. Selftest & hitung baris sumber efektif
../../../.venv/bin/python src/main.py selftest
../../../.venv/bin/python src/main.py lines

# 4. Paritas worker 1 / 2 / 4 / 8 (mode kecil)
SCALE=small ../../../.venv/bin/python src/main.py workers 1
SCALE=small ../../../.venv/bin/python src/main.py workers 2
SCALE=small ../../../.venv/bin/python src/main.py workers 4
SCALE=small ../../../.venv/bin/python src/main.py workers 8

# 5. Mode kecil (144 skenario) & Benchmark 3x
../../../.venv/bin/python src/main.py small --out /tmp/day011d_small
SCALE=small ../../../.venv/bin/python src/main.py benchmark --out /tmp/day011d_bench

# 6. Full run (51.840 skenario) & Audit keluaran
WORKERS=8 ../../../.venv/bin/python src/main.py run --out out
../../../.venv/bin/python src/main.py audit --out out
```
