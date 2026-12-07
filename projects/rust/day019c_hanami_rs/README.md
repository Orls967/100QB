# Hanami (`day019c_hanami_rs`)

Federasi Daya Dukung Wisata dan Kerumunan Musiman Sintetis (Konsep `S32`, Skala `11e15` dengan volume output `5x` khusus sesi 19c, Rust 2021 tanpa crate eksternal).

## Lingkup Sintetis

Seluruh entitas, pengunjung, kuota, kondisi habitat, distribusi, dan kebijakan adalah model sintetis abstrak (`visitor-unit`, `quota-unit`, `habitat-unit`, dan `tick` abstrak); bukan data wisata, bukan kebijakan pengelolaan kawasan, dan bukan panduan konservasi dunia nyata.
