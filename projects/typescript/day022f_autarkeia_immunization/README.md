# Autarkeia (`day022f_autarkeia_immunization`)

Studi imunisasi Redington, teorema dominansi konveks, kegagalan pergeseran non-paralel, dan detektor *key-rate duration* (`KRD`) pada **720** sel (`434.880` skenario deterministik, `720.000` tarikan Monte Carlo) dalam **TypeScript** (`0` dependensi runtime, Node `>= 20`, `"strict": true`).

## Perintah

```bash
nice -n 10 npm ci
nice -n 10 npm test
nice -n 10 npm run small
nice -n 10 node dist/src/main.js --check-parity
nice -n 10 npm run run
```

## Ringkasan Hasil (`outputs/day022f/results.json`)

- **Determinisme:** `grid_checksum_fnv1a = c497b7625c1968cb` (identik 2× full run), paritas worker `1/2/4/8` = `91318f842c88856e`.
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`**, **`1/14` `belum tercapai`** (`K10` karena `H6`: `acc100 = 0,9609 >= 0,95` lulus namun `acc50 = 0,9597 < acc200 = 0,9656`; `K12` `tercapai` sesuai syarat gagal (c) `SPEC.md`: `H6 < 0,95` bernilai salah), `0` `sebagian`, `0` `hampa`.
