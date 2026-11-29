#include "config.hpp"
#include <cstdio>

namespace nawasagara {

namespace {
constexpr uint16_t mask1(int r) { return static_cast<uint16_t>(1U << r); }
constexpr uint16_t mask2(int a, int b) { return mask1(a) | mask1(b); }
constexpr uint16_t mask4(int a, int b, int c, int d) { return mask1(a) | mask1(b) | mask1(c) | mask1(d); }
constexpr uint16_t mask3(int a, int b, int c) { return mask1(a) | mask1(b) | mask1(c); }
} // namespace

const std::array<EcosystemSpec, N_ECOS>& ecosystems() {
    static const std::array<EcosystemSpec, N_ECOS> data{{
        {0, "MANGROVE", "mangrove", "Muara Mangrove", 3200000, 450000, 300000, 22000, 450, 18000, 9000, 7500, "recruit_rate"},
        {1, "SEAGRASS", "seagrass", "Padang Lamun", 2800000, 380000, 220000, 18000, 500, 32000, 10500, 8000, "cover_stability"},
        {2, "CORAL", "coral", "Terumbu Karang", 3000000, 320000, 180000, 14000, 550, 35000, 13000, 7000, "live_coral_cover"},
        {3, "COASTAL_FOREST", "coastal_forest", "Hutan Pesisir", 3600000, 500000, 360000, 24000, 400, 2000, 8500, 7800, "canopy_biomass"},
    }};
    return data;
}

const std::array<RoleSpec, N_ROLES>& roles() {
    static const std::array<RoleSpec, N_ROLES> data{{
        {0, "PRODUCER", "Menghasilkan biomassa autotrof sintetis dari nutrien tersedia", false, false, "extension", 1450, 220, 7200, 0, "autotrophy_gain"},
        {1, "HABITAT_BUILDER", "Membentuk struktur habitat persisten yang menaikkan daya dukung lokal", false, false, "extension", 850, 140, 6800, 0, "habitat_struct"},
        {2, "POLLINATOR", "Memindahkan serbuk sari untuk mendukung laju reproduksi produsen pesisir", true, false, "extension", 620, 310, 5500, mask2(ROLE_PRODUCER, ROLE_HABITAT_BUILDER), "pollination_boost"},
        {3, "SEED_DISPERSER", "Memindahkan benih atau propagul antarlokasi untuk pemulihan kanopi dan muara", true, false, "extension", 580, 290, 5600, mask2(ROLE_PRODUCER, ROLE_HABITAT_BUILDER), "propagule_flux"},
        {4, "GRAZER", "Mengonsumsi produsen dan mengendalikan dominasi alga atau biomassa berlebih", false, false, "extension", 740, 340, 4200, mask1(ROLE_PRODUCER), "grazing_flux"},
        {5, "FILTER_FEEDER", "Menyaring partikel tersuspensi dan detritus halus dari kolom perairan", false, false, "extension", 680, 280, 4500, mask1(ROLE_PLANKTIVORE), "filtration_flux"},
        {6, "PLANKTIVORE", "Memindahkan biomassa plankton dan nutrien mikro ke tingkat trofik menengah", true, false, "extension", 780, 360, 4300, mask1(ROLE_PRODUCER), "plankton_transfer"},
        {7, "DETRITIVORE", "Memakan detritus organik dan mempercepat penguraian mekanis", false, false, "extension", 640, 270, 4800, 0, "detritus_intake"},
        {8, "DECOMPOSER", "Mengembalikan detritus organik menjadi nutrien tersedia bagi produsen", false, false, "extension", 720, 250, 7500, 0, "nutrient_mineralized"},
        {9, "PREY", "Baseline ikan Wa-Tor: bereproduksi cepat dari produsen dan menjadi sumber energi pemangsa", true, true, "day008b_fish", 960, 350, 4600, mask2(ROLE_PRODUCER, ROLE_PLANKTIVORE), "prey_turnover"},
        {10, "OMNIVORE", "Mengonsumsi produsen dan mangsa kecil sesuai aturan interaksi trofik", true, false, "extension", 650, 310, 4000, mask4(ROLE_PRODUCER, ROLE_GRAZER, ROLE_DETRITIVORE, ROLE_PREY), "omnivory_flux"},
        {11, "MESOPREDATOR", "Memangsa kelompok mangsa menengah dan dikendalikan oleh predator puncak", true, false, "extension", 540, 330, 3600, mask4(ROLE_GRAZER, ROLE_PLANKTIVORE, ROLE_PREY, ROLE_FILTER_FEEDER), "meso_predation"},
        {12, "PREDATOR", "Baseline hiu Wa-Tor: memangsa ikan/mangsa untuk kendali populasi dan mati bila energi habis", true, true, "day008b_shark", 480, 410, 3400, mask4(ROLE_PREY, ROLE_GRAZER, ROLE_PLANKTIVORE, ROLE_OMNIVORE), "shark_predation"},
        {13, "APEX_PREDATOR", "Memberi kendali top-down pada mesopredator dan predator di seluruh jaringan trofik", true, false, "extension", 360, 290, 3200, mask3(ROLE_MESOPREDATOR, ROLE_PREDATOR, ROLE_OMNIVORE), "apex_control"},
        {14, "ECOSYSTEM_ENGINEER", "Mengubah sedimen dan stabilitas fisik substrat tanpa membangun struktur karang/kanopi utama", false, false, "extension", 520, 210, 6000, 0, "substrate_stability"},
        {15, "NUTRIENT_TRANSPORTER", "Memindahkan nutrien antarekosistem melalui migrasi lintas koridor", true, false, "extension", 510, 280, 5000, mask2(ROLE_PRODUCER, ROLE_PLANKTIVORE), "nutrient_export"},
    }};
    return data;
}

const std::array<DisturbanceSpec, 8>& disturbances() {
    static const std::array<DisturbanceSpec, 8> data{{
        {0, "D0_None", 0, 0, 0, -1},
        {1, "D1_MildPulse", 30, 8, 1800, -1},
        {2, "D2_StormSurge", 28, 12, 3500, ECO_MANGROVE},
        {3, "D3_HeatBleach", 40, 18, 4200, ECO_CORAL},
        {4, "D4_TurbidRunoff", 25, 16, 3600, ECO_SEAGRASS},
        {5, "D5_CoastalDrought", 35, 20, 3800, ECO_FOREST},
        {6, "D6_DoubleShock", 22, 14, 4000, -1},
        {7, "D7_SevereCyclone", 45, 22, 5500, -1},
    }};
    return data;
}

const std::array<EnvRegimeSpec, 4>& env_regimes() {
    static const std::array<EnvRegimeSpec, 4> data{{
        {0, "V0_Baseline", 0, 0, 10000},
        {1, "V1_Warming", 2000, 500, 9500},
        {2, "V2_Eutrophic", 800, -1500, 14500},
        {3, "V3_Oligotrophic", 1200, 1000, 7200},
    }};
    return data;
}

const std::array<StrategySpec, 5>& strategies() {
    static const std::array<StrategySpec, 5> data{{
        {0, "M0_Control", "ControlNoIntervention", 0, 0, 0, 0, 0, 0, 0},
        {1, "M1_Habitat", "HabitatRestoration", 1200000, 900000, 150000, 150000, 3200, 800, 600},
        {2, "M2_Keystone", "KeystoneRoleProtection", 1200000, 150000, 900000, 150000, 800, 3400, 600},
        {3, "M3_Corridor", "MigrationCorridorBoost", 1200000, 150000, 150000, 900000, 800, 800, 3600},
        {4, "M4_Balanced", "BalancedPortfolio", 1200000, 400000, 400000, 400000, 1900, 1900, 1900},
    }};
    return data;
}

const std::array<ConnectivitySpec, 4>& connectivities() {
    static const std::array<ConnectivitySpec, 4> data{{
        {0, "C0_Isolated", 0},
        {1, "C1_Low", 400},
        {2, "C2_Moderate", 1000},
        {3, "C3_High", 1800},
    }};
    return data;
}

const std::array<HarvestSpec, 3>& harvests() {
    static const std::array<HarvestSpec, 3> data{{
        {0, "H0_Zero", 0},
        {1, "H1_Light", 120},
        {2, "H2_Heavy", 320},
    }};
    return data;
}

const std::array<InitRegimeSpec, 8>& init_regimes() {
    static const std::array<InitRegimeSpec, 8> data{{
        {0, "I0_Balanced", 10000, 10000, 10000},
        {1, "I1_Depleted", 7000, 7500, 7500},
        {2, "I2_TopHeavy", 8500, 9000, 13500},
        {3, "I3_BottomHeavy", 13000, 11000, 7500},
        {4, "I4_GrazingPeak", 9000, 13500, 8500},
        {5, "I5_Pioneer", 11500, 6500, 6000},
        {6, "I6_Stressed", 7500, 8500, 11000},
        {7, "I7_Lush", 12500, 11500, 10500},
    }};
    return data;
}

const std::array<std::array<int, 6>, 32>& sentinels_10i() {
    static const std::array<std::array<int, 6>, 32> data{{
        {0, 0, 0, 2, 1, 0}, {1, 0, 0, 2, 1, 0}, {2, 0, 0, 2, 1, 0}, {3, 1, 0, 2, 1, 0},
        {4, 2, 0, 2, 1, 0}, {5, 3, 0, 2, 1, 0}, {6, 1, 0, 2, 2, 0}, {7, 1, 0, 2, 2, 0},
        {2, 1, 0, 1, 1, 1}, {3, 1, 0, 1, 1, 2}, {4, 2, 0, 3, 1, 3}, {5, 3, 0, 1, 1, 4},
        {7, 1, 0, 3, 2, 1}, {7, 2, 0, 0, 2, 6}, {6, 0, 0, 2, 0, 5}, {6, 3, 0, 3, 2, 2},
        {1, 1, 0, 2, 1, 7}, {2, 2, 0, 2, 2, 3}, {3, 2, 0, 1, 2, 4}, {4, 0, 0, 3, 1, 5},
        {5, 1, 0, 2, 2, 6}, {7, 0, 0, 1, 1, 7}, {0, 2, 0, 3, 0, 3}, {0, 3, 0, 0, 1, 1},
        {2, 3, 0, 2, 2, 6}, {3, 3, 0, 3, 1, 1}, {4, 3, 0, 1, 2, 2}, {5, 2, 0, 0, 2, 4},
        {6, 2, 0, 1, 1, 0}, {7, 3, 0, 2, 2, 6}, {1, 2, 0, 3, 2, 7}, {3, 0, 0, 3, 0, 0},
    }};
    return data;
}

} // namespace nawasagara
