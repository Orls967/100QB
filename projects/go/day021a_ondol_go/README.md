# Ondol (`day021a_ondol_go`)

Simulasi federasi sintetis **pemanas distrik dan retrofit gedung** (`S37`, skala `11e15`) dalam Go 1.22+ (*standard library* murni, nol dependensi eksternal).

## Dimensi

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`), `30` ekosistem × `34` entitas
- **Peran**: `330` (`22` keluarga × `15` peran)
- **Skenario**: `97.200` (`10` gangguan × `9` beban panas × `5` cuaca dingin × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah**: `1.039.380` per skenario (`1020 × 1019`)
- **Langkah waktu**: `630` tick (`3` siklus musim dingin–panas sintetis)

## Perintah

```bash
make            # build build/ondol
make selftest   # go test ./... (1 TestSelftest)
make small      # uji grid kecil (180 skenario) ke out/
make run        # full run 97.200 skenario ke ../../../outputs/day021a
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip CSV/SVG dan tulis results.json
```

## Status Kriteria & Catatan Audit

- **Kriteria**: `14/15` `tercapai`, `1/15` `sebagian` (`C15_PortabilityAndLogicLines`: `port=selftest_only`, `allocs=0`, `non_cat=3058 >= 2775` tanpa `*_test.go`).
- **Arsip & Anti-Hampa**: `C04`, `C07`, dan `C14` dievaluasi langsung dari verifikasi trace sentinel, neraca fixture, dan `merge_scenarios.py`/`bundle_svgs.py verify`; `vacuous_flags = []`.
