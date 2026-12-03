# PENGEMBANGAN 200QB

Dokumen ini adalah **standar kerja** untuk sesi 103–200: memperluas 100QB menjadi 200QB. Isinya konsep, bukan prompt. Prompt per sesi tetap ditulis satu per satu dan mengikuti dokumen ini serta [standar terukur 200QB](standar/README.md).

## 1. Hitungan

- Posisi akhir 100QB: 102 sesi (50 quant, 52 sim). Lihat [REKAP_100QB.md](REKAP_100QB.md).
- Target 200QB: 200 sesi, komposisi 100 quant dan 100 sim.
- Sisa: 98 sesi = **50 quant (Q01–Q50) dan 48 sim (S01–S48)**. Dua sim lebih di 100QB sudah dihitung ke target ini.
- Nama repositori tetap `100QB`. GitHub mengalihkan nama lama bila diganti, tetapi tidak ada kode yang perlu diubah karena nama itu hanya muncul sebagai teks di berkas lama. Ganti nama hanya bila ingin; tidak wajib.

## 2. Aturan umum

1. Satu sesi = satu proyek dengan satu tes (`selftest` untuk sim, satu fungsi tes untuk quant).
2. Nama proyek **satu kata**, baik quant maupun sim. Nama sim diambil dari daftar lokal yang tidak di-commit; nama quant memakai pegangan satu kata di tabel 3.
3. Cek keunikan sebelum menulis prompt: `rg -il <pegangan> docs projects ROADMAP`. Konsep yang sudah ada digeser, bukan dipaksakan.
4. Status hanya: tercapai, sebagian, belum tercapai, hampa, belum diketahui. Kegagalan dilaporkan apa adanya.
5. Agen tidak push. Commit atas nama Orls967 tanpa trailer lain. Penomoran README per sesi, ROADMAP tidak dicentang.
6. Titik periksa: rekap di sesi 125, 150, 175, dan 200, dengan bentuk seperti `REKAP_100QB.md`.

## 3. Standar quant (50 konsep)

Quant itu rumus pasti, jadi ruang eksplorasinya luas. Dokumen ini hanya memberi **konsep**; detail, parameter, dan toleransi ditentukan di prompt tiap sesi.

Pola tetap per proyek: jangkar eksak atau independen dengan toleransi terkunci; replikasi dengan varians nyata dan lantai SE; ambang terkoreksi multiplisitas; kontrol negatif plasebo; hash SPEC; 14 kriteria (10 untuk sesi setengah ukuran); maksimal 5 commit; dokumen 11 bagian; berkas terlacak ≤60.

Bahasa bergilir Rust, Go, Python, Ruby sebagai usulan awal; boleh diganti per sesi. Kolom jangkar dan bagian unik adalah **usulan** yang harus diverifikasi ulang sebelum prompt ditulis.

| No | Pegangan | Bahasa | Konsep | Jangkar eksak (usulan) | Bagian unik dan syarat gagal (usulan) |
|---|---|---|---|---|---|
| Q01 | barrier | Rust | Opsi barrier dengan monitoring diskret | Reiner–Rubinstein (kontinu) + enumerasi pohon binomial | Orde konvergensi error naik dari ½ ke 1 setelah koreksi pergeseran barrier; gagal bila eksponen empiris di luar [0,85; 1,15] |
| Q02 | lookback | Go | Opsi lookback floating/fixed | Goldman–Sosin–Gatto | Bias maksimum diskret dan koreksi jembatan Brownian; gagal bila bias tidak menyusut ~√Δt |
| Q03 | rannacher | Python | Osilasi Crank–Nicolson pada payoff diskontinu | Digital Black–Scholes tertutup | Peta osilasi Greeks dan efek startup Rannacher; gagal bila Gamma tetap berosilasi |
| Q04 | sobol | Ruby | Quasi-Monte Carlo vs Monte Carlo dan dimensi efektif | Asian geometrik tertutup | Kapan QMC kalah dari MC menurut dimensi; gagal bila keunggulan QMC tidak mengikuti dimensi efektif |
| Q05 | cos | Rust | Metode COS vs Carr–Madan | Black–Scholes dan Variance Gamma | Peta error terhadap rentang pemotongan [a,b]; gagal bila error tidak turun eksponensial dalam N |
| Q06 | kou | Go | Lompatan eksponensial ganda Kou | Rumus Kou lewat inversi Laplace independen | Selisih harga terhadap Merton pada momen yang sama; gagal bila selisih tak terukur |
| Q07 | lsmc | Python | Bias Longstaff–Schwartz dan batas atas dual | Bermudan put via PDE independen | Celah batas bawah–atas terhadap ukuran basis; gagal bila celah tidak menyempit |
| Q08 | dupire | Ruby | Inversi volatilitas lokal dan ill-posedness | Vol lokal diketahui (harga dari PDE) | Kurva penguatan noise terhadap resolusi; gagal bila tidak monoton |
| Q09 | svi | Rust | Kalibrasi SVI bebas arbitrase statis | Pemulihan parameter SVI mentah eksak | Wilayah pelanggaran butterfly; gagal bila detektor meleset dari enumerasi |
| Q10 | varswap | Go | Replikasi variance swap dengan strike diskret | Varians wajar Heston tertutup | Error terhadap jarak strike dan pemotongan sayap; gagal bila bias tak mengikuti prediksi |
| Q11 | quanto | Python | Penyesuaian quanto dan compo | Forward quanto tertutup | Tanda korelasi dan kontribusi drift kuanto; gagal bila tanda terbalik tidak terdeteksi |
| Q12 | leland | Ruby | Hedging dengan biaya transaksi (Leland) | Volatilitas modifikasi Leland | Distribusi biaya hedging; gagal bila klaim Leland meleset di luar SE |
| Q13 | russian | Rust | Opsi Rusia dan penghentian optimal | Shepp–Shiryaev tertutup | Batas bebas numerik vs tertutup; gagal bila selisih melebihi toleransi grid |
| Q14 | breeden | Go | Kerapatan risk-neutral dari harga opsi | Lognormal tertutup | Laju kerapatan negatif akibat noise; gagal bila tak naik dengan noise |
| Q15 | blacklitterman | Python | Black–Litterman | Posterior bentuk tertutup | Peta sensitivitas τ terhadap bobot; gagal bila sensitivitas tidak mengikuti rumus |
| Q16 | riskparity | Ruby | Risk parity (ERC) | Dua aset tertutup | Keunikan dan konveksitas solusi ERC; gagal bila ditemukan solusi kedua |
| Q17 | hrp | Rust | Hierarchical risk parity | Kovarian diketahui, minimum-variance eksak | Ketidakstabilan bobot terhadap ukuran sampel; gagal bila HRP tidak lebih stabil |
| Q18 | shrinkage | Go | Shrinkage kovarian Ledoit–Wolf | Intensitas shrinkage optimal oracle | Selisih estimator analitik vs oracle; gagal bila selisih melebihi SE |
| Q19 | marchenko | Python | Denoising Marchenko–Pastur | Tepi spektrum (1±√c)² | Daya deteksi eigenvalue sinyal di tepi; gagal bila daya tidak naik dengan sinyal |
| Q20 | cvar | Ruby | CVaR via LP Rockafellar–Uryasev | CVaR Gaussian tertutup | Bias CVaR sampel kecil; gagal bila bias tidak menyusut |
| Q21 | notrade | Rust | Pita no-trade dengan biaya proporsional | Lebar asimtotik (eksponen 1/3) | Eksponen lebar pita empiris; gagal bila jauh dari 1/3 |
| Q22 | cover | Go | Portofolio universal Cover | Batas regret Cover | Regret empiris vs batas; gagal bila batas dilanggar |
| Q23 | spt | Python | Teori portofolio stokastik, bobot diversitas | Pertumbuhan berlebih tertutup | Selisih pertumbuhan relatif terhadap pasar; gagal bila tanda keliru |
| Q24 | fdr | Ruby | FDR Benjamini–Hochberg untuk faktor | FDR eksak pada independensi | Kegagalan kendali di bawah dependensi; gagal bila FDR tetap terkendali padahal dilanggar |
| Q25 | politis | Rust | Stationary bootstrap dan panjang blok | Varians rata-rata AR(1) eksak | Aturan panjang blok optimal; gagal bila aturan tidak meminimalkan MSE |
| Q26 | tsmom | Go | Momentum deret waktu dengan vol-scaling | Sharpe AR(1) eksak | Biaya vol-scaling saat lonjakan; gagal bila Sharpe teoritis meleset |
| Q27 | kyle | Python | Ekuilibrium Kyle (1985) | λ tertutup | Konvergensi multi-periode; gagal bila λ tidak mendekati batas |
| Q28 | glosten | Ruby | Spread Glosten–Milgrom | Posterior Bayes tertutup | Dinamika spread terhadap proporsi informasi; gagal bila tidak monoton |
| Q29 | queuelob | Rust | Antrean LOB (Cont–Stoikov–Talreja) | Probabilitas isi birth–death eksak | Peluang isi vs antrean posisi; gagal bila tidak sesuai eksak |
| Q30 | lmsr | Go | Prediction market LMSR | Kerugian terburuk b·ln n | Likuiditas b vs kerugian; gagal bila batas dilanggar |
| Q31 | bidding | Python | Lelang harga pertama | Ekuilibrium Bayes–Nash tertutup | Pembelajaran strategi tidak konvergen; gagal bila selalu konvergen |
| Q32 | diamond | Ruby | Bank run Diamond–Dybvig | Ekuilibrium eksak | Probabilitas sunspot; gagal bila tak sesuai enumerasi |
| Q33 | hazard | Rust | Bootstrap CDS menjadi hazard rate | Hazard datar eksak | Stabilitas bootstrap saat spread berlekuk; gagal bila hazard negatif tak terdeteksi |
| Q34 | migration | Go | Migrasi kredit dan embeddability | Log matriks eksak | Laju kegagalan embeddability; gagal bila tak sesuai enumerasi |
| Q35 | kmv | Python | Distance-to-default Merton | Rumus Merton | Titik tetap volatilitas aset; gagal bila iterasi tidak konvergen |
| Q36 | credibility | Ruby | Kredibilitas Bühlmann–Straub | Faktor Z tertutup | Efek heterogenitas; gagal bila Z tidak optimal |
| Q37 | bonusmalus | Rust | Bonus-malus Markov | Distribusi stasioner eksak | Premi stasioner vs rate; gagal bila tak sesuai eksak |
| Q38 | definetti | Go | Penghalang dividen optimal de Finetti | Klaim eksponensial tertutup | Penghalang optimal numerik; gagal bila bukan maksimum |
| Q39 | immunization | Python | Imunisasi Redington | Durasi/konveksitas eksak | Kegagalan pada pergeseran non-paralel; gagal bila tak terdeteksi |
| Q40 | psa | Ruby | Prepayment PSA dan OAS | Anuitas eksak | Konveksitas negatif; gagal bila OAS tidak turun saat rate turun |
| Q41 | stoploss | Rust | Reasuransi stop-loss | Premi eksak | Pembagian optimal; gagal bila bukan minimum varians |
| Q42 | ccp | Go | Margin awal CCP | VaR eksak Gaussian | Ketergantungan buruk pada ekor; gagal bila margin tidak cukup |
| Q43 | baumwelch | Python | HMM regime dan Baum–Welch | Forward eksak vs enumerasi | Label switching dan identifiabilitas; gagal bila tak terdeteksi |
| Q44 | har | Ruby | HAR-RV | OLS eksak pada data HAR simulasi | Peluruhan koefisien; gagal bila tak sesuai |
| Q45 | leungli | Rust | Perdagangan OU optimal | Waktu pertama lewat tertutup | Ambang optimal; gagal bila tidak maksimum |
| Q46 | hurst | Go | Estimator eksponen Hurst | Kovarian fBm eksak | Bias sampel hingga; gagal bila bias tak mengikuti prediksi |
| Q47 | voltarget | Python | Vol targeting | Eksak di bawah GBM | Risiko gap; gagal bila leverage tak sesuai |
| Q48 | extremal | Ruby | Indeks ekstremal | Eksak untuk MA(1)/ARCH | Klaster ekor; gagal bila estimator tidak konsisten |
| Q49 | entropic | Rust | Risiko entropik dan harga indiferen | Bachelier tertutup | Ekuivalen kepastian vs utilitas; gagal bila tak sesuai |
| Q50 | gittins | Go | Indeks Gittins untuk seleksi strategi | DP eksak | Regret Thompson vs Gittins; gagal bila urutan terbalik |

## 4. Standar sim (48 konsep terkunci)

Tiap sim mengambil **satu simulasi tertentu** dari tabel ini dan tidak berganti di tengah jalan. Yang terkunci: domain, mekanisme inti, dan contoh ekosistem. Yang boleh berubah: parameter, ukuran (skala 11e atau 13a), jumlah ekosistem sampai target skala, bahasa (bawaan C), dan kebijakan tambahan.

Kerangka tetap: federasi entitas, peran kanonik, ekosistem, interaksi terarah semua-pasangan, grid faktorial, 9 kebijakan, CRN, ledger independen, pasangan teramati/hilang/diri dari bitmap, dan kontrol negatif berupa lubang. Skala acuan:

- 11e: 680 entitas, 220 peran, 20 ekosistem, 64.800 skenario, 461.720 pasangan, 420 langkah, 110 tahap, 15 kriteria, SVG ≥4.370, manifest ≥70.313, baris logika ≥1.850, ≤10 commit.
- 13a: 1.360 entitas, 440 peran, 40 ekosistem, 135.000 skenario, 1.848.240 pasangan, 825 langkah, 219 tahap, 30 kriteria, SVG ≥8.700, manifest ≥137.500, baris logika ≥4.350, ≤22 commit.

Nama proyek diambil dari daftar lokal, satu kata, belum pernah dipakai. Perubahan konsep di tengah jalan dicatat di bagian 6 beserta alasannya.

| No | Domain | Mekanisme inti (terkunci) | Contoh ekosistem awal |
|---|---|---|---|
| S01 | Penjadwalan dermaga dan jalur pelayaran | slot sandar terbatas, antrean kapal bergerombol, keterlambatan merambat antarpelabuhan | ContainerPorts, BulkTerminals, FerryLines, FishingHarbors |
| S02 | Jaringan penyerbukan dan rute lebah | bunga mekar berurutan, kapasitas sarang, perpindahan sarang antarkebun | OrchardBlocks, WildMeadows, ApiaryRoutes, GreenhouseCrops |
| S03 | Berbagi sumber daya pemadam kebakaran lahan | sekat api, pemindahan regu antarwilayah, cuaca ekstrem | PeatLands, ForestEdges, GrassPlains, VillageFringes |
| S04 | Kredit karbon hutan dan permanensi | stok karbon, risiko kebakaran atau penebangan, kolam penyangga | NaturalForests, Plantations, Mangroves, AgroForestry |
| S05 | Bank benih dan pertukaran varietas | aksesi, viabilitas menurun, regenerasi berkala, pertukaran antarbank | CerealBanks, TuberBanks, FruitBanks, WildRelatives |
| S06 | Alokasi donor darah dan organ | undian berbobot kecocokan, waktu iskemia, jarak | BloodBanks, KidneyPools, LiverPools, CornealBanks |
| S07 | Pos dan kurir jarak terakhir | hub-spoke, jadwal relai, titik serah | UrbanHubs, RuralRoutes, IslandLinks, ParcelLockers |
| S08 | Pinjam-antar perpustakaan | katalog bersama, antrean pinjam, kerusakan buku | PublicLibraries, SchoolShelves, ArchiveRooms, MobileLibraries |
| S09 | Brigade relawan darurat | jadwal sukarela, kelelahan, panggilan bersamaan | FireBrigades, FloodTeams, RescueBoats, FirstAidPosts |
| S10 | Penerjemah dan juru bahasa | kapasitas bahasa, kualitas terjemahan, pelatihan | CourtInterpreters, HealthInterpreters, SchoolLiaison, DocumentOffices |
| S11 | Energi pasang surut dan gelombang | jadwal pasang, korosi, integrasi jaringan | TidalGates, WaveBuoys, CableLanding, GridBuffers |
| S12 | Air lelehan gletser | musim leleh, penyimpanan hulu, alokasi hilir | AlpineBasins, ReservoirChains, ValleyFarms, TownIntakes |
| S13 | Rawa dan mangrove penyangga pesisir | penyaringan sedimen, badai, konversi lahan | MangroveBelts, TidalFlats, Fishponds, SeaWalls |
| S14 | Siklus hara tanah antarpertanian | pupuk kandang, rotasi, kehilangan lindi | MixedFarms, Orchards, Pastures, CompostYards |
| S15 | Penutupan tambang dan limbah tailing | reklamasi bertahap, rembesan, jaminan dana | OpenPits, TailingDams, WashPlants, ReclaimedLands |
| S16 | Pusat data: pendinginan dan jadwal komputasi | beban kerja, suhu, tarif listrik, migrasi beban | HyperscaleHalls, EdgeRooms, ColdAisles, BackupPower |
| S17 | Kabel laut dan titik pertukaran internet | kapasitas kabel, patah kabel, perutean ulang | LandingStations, ExchangePoints, RepeaterChains, RepairShips |
| S18 | Jadwal kereta dan rotasi rangkaian | kapasitas jalur, rangkaian cadangan, keterlambatan menular | CommuterLines, FreightLines, DepotYards, StationHubs |
| S19 | Berbagi sepeda dan skuter, penyeimbangan | distribusi tak seimbang, truk pemindah, baterai | CampusDocks, StationDocks, RiversideDocks, HillDocks |
| S20 | Makanan sekolah dan bank pangan | stok mudah rusak, jadwal distribusi, donasi | SchoolKitchens, FoodBanks, MarketSurplus, Pantries |
| S21 | Stok obat esensial dan kekosongan apotek | pemasok tunggal, kedaluwarsa, pesanan darurat | RuralPharmacies, ClinicStores, HospitalWards, DistributorHubs |
| S22 | Koridor satwa dan perlintasan jalan | jalur migrasi, fragmentasi habitat, jembatan satwa | ForestCorridors, RiverBanks, RoadCrossings, FarmEdges |
| S23 | Restorasi warisan budaya dan guild pengrajin | kelangkaan bahan, pewarisan keahlian, urutan restorasi | StoneWorks, TimberWorks, TextileRooms, ArchiveLabs |
| S24 | Pool asuransi mutual petani | gagal panen berkorelasi, iuran, cadangan | RiceFarms, OrchardFarms, DairyFarms, VegetableFarms |
| S25 | Sedimen sungai dan pengerukan | pengendapan, banjir, jadwal keruk | UpperReaches, MidDelta, Harbors, IrrigationCanals |
| S26 | Desalinasi dan daur ulang air | energi, brine, permintaan musiman | SeaPlants, ReuseLoops, IslandTanks, IndustrialUse |
| S27 | Jaringan stasiun cuaca dan asimilasi data | sensor rusak, interpolasi, prakiraan | MountainStations, CoastBuoys, UrbanSensors, FarmSensors |
| S28 | Telemedisin pedesaan dan rujukan | konektivitas, antrean rujukan, ambulans | VillageClinics, HealthPosts, ReferralHospitals, MobileUnits |
| S29 | Pasar terbuka dan pedagang kaki lima | lapak terbatas, izin, perputaran pelanggan | DayMarkets, NightMarkets, FoodStalls, FleaGrounds |
| S30 | Penerimaan pengungsi dan sponsor komunitas | kapasitas hunian, bahasa, pekerjaan | ReceptionCenters, HostFamilies, SchoolPlaces, JobPools |
| S31 | Jaringan pengisian kendaraan listrik | antrean, beban puncak, penempatan | HighwayHubs, CityDepots, HomeChargers, FleetYards |
| S32 | Daya dukung wisata dan kerumunan musiman | kuota harian, kerumunan, dampak lingkungan | ParkTrails, TempleGrounds, ViewPoints, CoastalBeaches |
| S33 | Gawat darurat dan dispatch ambulans | triase, lonjakan, waktu tempuh | EmergencyRooms, AmbulanceBases, TraumaCenters, CallCenters |
| S34 | Magang dan pencocokan pasar kerja | kapasitas magang, keahlian, pergantian | WorkshopApprentices, FarmApprentices, ClinicApprentices, OfficeApprentices |
| S35 | Koperasi komoditas dan lumbung | stok penyangga, harga musiman, distribusi | GrainStores, OilStores, TuberStores, ExportDepots |
| S36 | Sanitasi permukiman informal | jalur limbah, kapasitas septik, banjir | SharedToilets, SepticFleets, DrainChannels, WaterKiosks |
| S37 | Pemanas distrik dan retrofit gedung | beban musim dingin, isolasi, siklus retrofit | DistrictLoops, OldBlocks, NewBlocks, HeatPumps |
| S38 | Padang gembala bersama | daya dukung rumput, rotasi, pelanggaran | SummerPastures, WinterPens, WaterPoints, BorderTracks |
| S39 | Pertanian teras dan longsor | saluran teras, hujan ekstrem, perawatan dinding | RiceTerraces, TeaTerraces, DrainageSteps, HillVillages |
| S40 | Hutan komunal dan kayu bakar | kuota panen, regenerasi, patroli | VillageForests, FirewoodPlots, BambooGroves, WaterheadForests |
| S41 | Arisan dan aliran remitansi | iuran bergilir, gagal bayar, kurs | VillageCircles, MigrantCircles, MarketCircles, SchoolCircles |
| S42 | Pendaftaran tanah dan sengketa batas | tumpang tindih sertifikat, mediasi, biaya | RuralParcels, UrbanParcels, ForestParcels, CoastalParcels |
| S43 | Retrofit gedung tahan gempa dan gempa susulan | urutan retrofit, kerusakan akumulatif, relokasi | OldTemples, SchoolBuildings, Markets, Housing |
| S44 | Pembiayaan dagang jarak jauh | wesel, jaringan agen, risiko rute | CaravanRoutes, PortAgents, RiverTraders, SilkWorkshops |
| S45 | Bank waktu dan pertukaran tenaga | kredit jam, kualitas kerja, kepercayaan | FarmWorkRings, CareRings, RepairRings, ClassRings |
| S46 | Mata uang lokal dan sirkulasi | kecepatan beredar, konversi, kepercayaan | MarketTokens, FarmTokens, SchoolTokens, RepairTokens |
| S47 | Keselamatan kebakaran kota padat | gang sempit, akses pemadam, kepadatan | OldAlleys, TimberRows, MarketLanes, CourtyardHomes |
| S48 | Patroli kawasan laut lindung | patroli terbatas, penangkapan ilegal, regenerasi | DiveReefs, FishingGrounds, CoralNurseries, BoatPatrols |

## 5. Urutan

Urutan bebas. Satu hari boleh campur quant dan sim. Hanya saja jumlah akhir harus 50 quant dan 48 sim; pantau dengan rekap di sesi 125, 150, 175, dan 200.

## 6. Catatan perubahan konsep

| Tanggal | Kode | Perubahan | Alasan |
|---|---|---|---|
| | | | |
