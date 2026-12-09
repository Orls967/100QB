# Day 021d — Kosmos (Q04: Quasi-Monte Carlo Sobol Teracak vs Monte Carlo dan Dimensi Efektif)

Proyek quant Go 1.22+ skala penuh (hanya stdlib Go, `data_source: "synthetic"`, `seed = 2026121021`).

## Pertanyaan Tunggal
*Kapan Quasi-Monte Carlo (Sobol teracak / RQMC) mengalahkan Monte Carlo (MC), kapan tidak, dan apakah keunggulannya mengikuti dimensi efektif integran, bukan dimensi nominal?*

## Ringkasan Hasil (`outputs/day021d/results.json`)
- **Status kriteria (`criteria_summary`):** `13/14 tercapai`, `1/14 sebagian` (`C13 H3_EffectiveDim`), `0/14 belum tercapai`, `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `a90401259bc9a7a35753e1e46af4b22de14b7d8bc881096b746968856169128a`
- **`grid_checksum_fnv1a`:** `0xd03ef1a0d479a06d` (identik untuk worker 1, 2, 4, dan 8 pada mode mini; deterministik pada dua full run)
- **`H1_BridgeAsian` (`d=64`, `GEO` bridge):** `gain = 311.97` (`CI = [88.94, 1094.36]`, ambang `>= 5.0`) → `tercapai`.
- **`H2_ConstructionOrder` (`d=128`, `GEO`):** `gain_bridge / gain_standard = 43.58` (`551.83 / 12.66`, ambang `>= 2.0`) → `tercapai`.
- **`H3_EffectiveDim` (`PRD`):** `gain(d=64, gamma=0) = 1.49 <= 3.0`, `gain(d=64, gamma=2) = 12175.09 >= 30.0`, namun `spearman(log gain, -d_eff) = 0.4149 < 0.80` → `sebagian` (dimensi efektif *truncation* tidak menangkap interaksi ANOVA berorder tinggi / *superposition* di dimensi kecil dan bobot seragam).
- **Kontrol negatif:** `ODD` `max |z| = 2.15 <= 3.493787`; plasebo barisan iid `max |log gain| = 0.6891 <= 1.26`.

## Perintah
```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/kosmos --out ../../../outputs/day021d --workers 8 --mode full
```
