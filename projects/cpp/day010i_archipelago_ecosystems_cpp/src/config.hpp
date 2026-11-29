#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace nawasagara {

inline constexpr int N_ECOS = 4;
inline constexpr int N_ROLES = 16;
inline constexpr int N_ENTITIES = 128;
inline constexpr int ENTITIES_PER_ECO = 32;
inline constexpr int N_STEPS = 120;

inline constexpr int ECO_MANGROVE = 0;
inline constexpr int ECO_SEAGRASS = 1;
inline constexpr int ECO_CORAL = 2;
inline constexpr int ECO_FOREST = 3;

inline constexpr int ROLE_PRODUCER = 0;
inline constexpr int ROLE_HABITAT_BUILDER = 1;
inline constexpr int ROLE_POLLINATOR = 2;
inline constexpr int ROLE_SEED_DISPERSER = 3;
inline constexpr int ROLE_GRAZER = 4;
inline constexpr int ROLE_FILTER_FEEDER = 5;
inline constexpr int ROLE_PLANKTIVORE = 6;
inline constexpr int ROLE_DETRITIVORE = 7;
inline constexpr int ROLE_DECOMPOSER = 8;
inline constexpr int ROLE_PREY = 9;
inline constexpr int ROLE_OMNIVORE = 10;
inline constexpr int ROLE_MESOPREDATOR = 11;
inline constexpr int ROLE_PREDATOR = 12;
inline constexpr int ROLE_APEX_PREDATOR = 13;
inline constexpr int ROLE_ECOSYSTEM_ENGINEER = 14;
inline constexpr int ROLE_NUTRIENT_TRANSPORT = 15;

struct EcosystemSpec {
    int id;
    std::string code;
    std::string slug;
    std::string name;
    int64_t base_cap_fp;
    int64_t init_nutrient_fp;
    int64_t init_detritus_fp;
    int64_t inflow_rate_fp;
    int64_t outflow_rate_fp;
    int64_t salinity_base_fp;
    int64_t temp_sens_fp;
    int64_t benchmark_target;
    std::string target_name;
};

struct RoleSpec {
    int id;
    std::string code;
    std::string jobdesk;
    bool can_migrate;
    bool is_wator_baseline;
    std::string wator_origin;
    int64_t growth_fp;
    int64_t mort_fp;
    int64_t feed_eff_fp;
    uint16_t interact_mask;
    std::string audit_metric;
};

struct EntitySpec {
    int id;
    std::string code;
    int role_id;
    int home_eco;
    int64_t init_biomass_fp;
    int64_t affinity_fp;
    std::string jobdesk;
};

struct DisturbanceSpec {
    int id;
    std::string code;
    int start_step;
    int duration;
    int64_t severity_fp;
    int target_eco;
};

struct EnvRegimeSpec {
    int id;
    std::string code;
    int64_t temp_shift_fp;
    int64_t sal_shift_fp;
    int64_t nutrient_mul;
};

struct StrategySpec {
    int id;
    std::string code;
    std::string name;
    int64_t cost_units_fp;
    int64_t habitat_cost_fp;
    int64_t keystone_cost_fp;
    int64_t corridor_cost_fp;
    int64_t habitat_boost_fp;
    int64_t keystone_prot_fp;
    int64_t corridor_boost_fp;
};

struct ConnectivitySpec {
    int id;
    std::string code;
    int64_t mig_rate_fp;
};

struct HarvestSpec {
    int id;
    std::string code;
    int64_t rate_fp;
};

struct InitRegimeSpec {
    int id;
    std::string code;
    int64_t prod_mul;
    int64_t cons_mul;
    int64_t pred_mul;
};

const std::array<EcosystemSpec, N_ECOS>& ecosystems();
const std::array<RoleSpec, N_ROLES>& roles();
const std::array<EntitySpec, N_ENTITIES>& entities();
const std::array<DisturbanceSpec, 8>& disturbances();
const std::array<EnvRegimeSpec, 4>& env_regimes();
const std::array<StrategySpec, 5>& strategies();
const std::array<ConnectivitySpec, 4>& connectivities();
const std::array<HarvestSpec, 3>& harvests();
const std::array<InitRegimeSpec, 8>& init_regimes();
const std::array<std::array<int, 6>, 32>& sentinels_10i();
const char* cohort_name(int eco, int idx_in_eco);

} // namespace nawasagara
