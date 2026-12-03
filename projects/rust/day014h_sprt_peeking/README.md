# Day 014h — Uji Sekuensial SPRT Wald, Biaya Mengintip, dan Alpha-Spending (Rust Murni)

Proyek **Rust murni** (edisi 2021, `std` saja tanpa crate eksternal, tanpa `unsafe`) yang menghitung Operating Characteristic (OC) dan Average Sample Number (ASN) eksak via **Dynamic Programming (DP)** untuk **SPRT Wald**, membandingkannya terhadap **Gambler's Ruin** dan aproksimasi **Wald**, mengevaluasi inflasi galat tipe-I akibat mengintip berulang (**Armitage–McPherson–Rowe 1969**), mengkalibrasi batas **Pocock** & **O'Brien–Fleming**, serta menganalisis kegagalan asumsi iid ($\phi$) dan multi-strategi berkorelasi ($\rho$).

## Cara Menjalankan

```bash
cd projects/rust/day014h_sprt_peeking
cargo test --release                                 # 1 tes: selftest
cargo run --release --bin run -- --small             # mode kecil
cargo run --release --bin run -- --workers 4         # full run ke ../../outputs/day014h
```
