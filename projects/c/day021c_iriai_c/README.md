# Iriai (`day021c_iriai_c`)

Simulasi federasi sintetis **hutan komunal dan kayu bakar** (`S40`, skala `11e15`) dalam C11 murni (hanya libc dan POSIX `pthread`).

## Dimensi

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`), `30` ekosistem × `34` entitas
- **Peran**: `330` (`22` keluarga × `15` peran)
- **Skenario**: `97.200` (`10` gangguan × `9` permintaan bahan bakar × `5` regenerasi hutan × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah**: `1.039.380` per skenario (`1020 × 1019`)
- **Langkah waktu**: `630` tick (`3` siklus musim tebang–regenerasi sintetis)

## Perintah

```bash
make            # kompilasi build/iriai (-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off)
make selftest   # ./build/selftest (1 int main(void), loop_allocs == 0)
make small      # uji grid kecil (180 skenario) ke out/
make run        # full run 97.200 skenario ke ../../../outputs/day021c
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip CSV/SVG dan tulis results.json
```

## Status Kriteria & Catatan Audit

- **Kriteria**: `14/15` `tercapai`, `1/15` `belum tercapai` (`C15_PortabilityAndLogicLines`: `non_cat=2716 < 2775` setelah `tests/` dikecualikan sesuai `SIM-10`, dan `port=selftest_only`; tanpa kode pengisi).
- **Arsip & Fixture**: `C04`, `C07`, dan `C14` dievaluasi langsung dari verifikasi trace sentinel, neraca fixture, dan `merge_scenarios.py`/`bundle_svgs.py verify`.
