# Kairos (`day019d_kairos_rs`)

Federasi Gawat Darurat dan Dispatch Ambulans Sintetis (Konsep `S33`, Skala `11e15`, Rust 2021 tanpa crate eksternal).

## Lingkup Sintetis

Seluruh entitas, pasien, panggilan, unit ambulans, distribusi, dan kebijakan adalah model sintetis abstrak (`patient-unit`, `call-unit`, `ambulance-hour-unit`, dan `tick` abstrak); bukan data klinis, bukan protokol medis, dan bukan perencanaan layanan darurat dunia nyata.
