# Eranos (`day018h_eranos_credibility`)

Proyek kuantitatif **Q36** dalam Ruby (stdlib murni, `>= 3.3`): kredibilitas Bühlmann–Straub, estimasi parameter struktural (`μ₀`, `s²`, `a`, `κ`), dan efek heterogenitas pada optimalitas `Z`.

## Lingkup Sintetis

Seluruh data, parameter, dan hasil bersifat sintetis; bukan data pasar atau asuransi nyata dan bukan nasihat aktuaria.

## Perintah

```bash
rake test                     # jalankan tepat 1 tes (test_selftest)
ruby -Ilib bin/selftest       # jalankan verifikasi anchor A1-A7, PRNG, plasebo, parity
ruby -Ilib bin/run --small    # mode kecil ke tmp/out_small
ruby -Ilib bin/run            # full run ke ../../../outputs/day018h
```
