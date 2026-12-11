# Forum (`day022k`, Q30) — Pembuat Pasar LMSR, Kerugian Terburuk `b ln n`, dan Identitas KL

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk memverifikasi fungsi biaya **Logarithmic Market Scoring Rule (LMSR)** pada prediction market: batas kerugian terburuk tertutup $b \ln(1/p_{0,i})$ (khususnya $b \ln n$ untuk prior seragam), identitas kerugian per hasil $\text{loss}_i = b \ln(p_i/p_{0,i})$, kerugian harapan terhadap distribusi kebenaran $p$ sebesar $b \cdot [\text{KL}(p\|p_0) - \text{KL}(p\|\tilde{p})]$, pertidaksamaan Gibbs, independensi lintasan perdagangan, dan invarian skala likuiditas $b$.

## Pertanyaan Tunggal

*Pada pembuat pasar LMSR dengan fungsi biaya $C(q) = b \ln \sum e^{q_i/b}$, apakah kerugian bandar selalu tidak melebihi $b \ln(1/p_{0,i})$ untuk hasil $i$ mana pun, seberapa ketat batas itu, apakah kerugian harapan terhadap kebenaran $p$ sama persis dengan $b \cdot \text{KL}(p\|p_0)$ ketika trader membawa harga ke $p$, dan apakah kerugian benar-benar tidak bergantung pada lintasan perdagangan dan hanya pada keadaan akhir?*

**Jawaban singkat (dari `outputs/day022k/results.json`):**
- **Batas kerugian & ketatnya:** `0` pelanggaran pada `2.304.000` lintasan (`H1`/`A5`), dengan rasio ketatnya ekstrem minimal `0,9999999956` (`>= 1 - 1e-6`, `H5`) dan galat identitas per hasil maksimal `2,274e-13` (`H2`).
- **Identitas KL & Gibbs:** Ketika trader membawa harga tepat ke kebenaran ($\tilde{p} = p$), kesamaan $\mathbb{E}_p[\text{loss}] = b \cdot \text{KL}(p\|p_0)$ terpenuhi hingga `5,329e-14`; saat trader berderau ($\tilde{p}_T \ne p$), pertidaksamaan Gibbs berlaku dengan `0` pelanggaran (`min_gibbs_gap = 1,251e-13 >= -1e-9`, `H7`).
- **Independensi lintasan & skala `b`:** Galat independensi lintasan (pecah `T` langkah maupun `T = 1` vs `T = 20`) maksimal `2,274e-13` (`H3`), galat invarian skala `loss/b` antar-sel CRN maksimal `7,105e-15` (`H4`), dan plasebo beli-jual (`H10`) maksimal `1,705e-13`.
- **Dua hipotesis jujur `belum tercapai`:** `H6` (`184/192 = 0,9583 < 0,98` karena kopling CRN melintasi `8` nilai `b` membuat `1` dari `24` aliran `(n=6, alpha=0,3)` yang melampaui $z_{\text{crit}} = 2,8070$ memengaruhi `8` sel sekaligus) dan `H8` (`8/192` seri eksak pada $n = 2$ karena prior `spike` `(0,5; 0,5)` identik dengan `uniform`). Seluruh syarat gagal klaim utama `(a)–(d)` bernilai `false`.

## Ringkasan Hasil (`outputs/day022k/results.json`)

- **Seed:** `2026121130` | **Spec SHA-256:** `625a78172bef8a4558eb11a5182e432fa0a499722055fd4882ead82e603f62a1`
- **Grid Checksum (FNV-1a):** `449105f8fe567dd2` (identik 2× full run; paritas worker `1/2/4/8` mini grid in-run `286d063becc38d6b`, CLI `--check-parity` `bb1db92dc65156b9`)
- **Arsip:** `grid.csv.gz` (`109.310` byte, `2.304` baris data, `<= 8 MiB`, terlacak) dan `results.json` (`14.997` byte)
- **Runtime:** `5,061 s` (`2` worker, `arm64`, `go1.27.4`, RSS puncak `12,59 MB`)
- **Volume Kode:** `logic_lines_total = 1.920` (`catalog = 53`, `non_catalog = 1.867`), `theory_items_total = theory_items_unique = 22`, `tests_count = 1` (`TestForumSelftest`)
- **Kriteria (`K01`–`K14`):** `12` `tercapai`, `2` `belum tercapai` (`K09`, `K10`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/forum --mode small
go run ./cmd/forum --check-parity
go run ./cmd/forum --workers 2 --out ../../../outputs/day022k
```
