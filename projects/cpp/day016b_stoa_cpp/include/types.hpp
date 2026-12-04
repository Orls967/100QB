#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace stoa {

constexpr int32_t NUM_ENTITIES = 1020;
constexpr int32_t NUM_ROLES = 330;
constexpr int32_t NUM_ROLE_FAMILIES = 22;
constexpr int32_t ROLES_PER_FAMILY = 15;
constexpr int32_t NUM_ECOSYSTEMS = 30;
constexpr int32_t ENTITIES_PER_ECO = 34;
constexpr int32_t NUM_STEPS = 630;
constexpr int32_t NUM_STAGES = 165;
constexpr int32_t NUM_SCENARIOS = 97200;
constexpr int64_t DIRECTED_PAIRS = static_cast<int64_t>(NUM_ENTITIES) * (NUM_ENTITIES - 1);
constexpr int32_t BITMAP_WORDS = (NUM_ENTITIES * NUM_ENTITIES + 63) / 64;

constexpr int32_t NUM_DISTURBANCES = 10;
constexpr int32_t NUM_DEMAND_REGIMES = 9;
constexpr int32_t NUM_WEAR_REGIMES = 5;
constexpr int32_t NUM_CAP_LEVELS = 4;
constexpr int32_t NUM_QUEUE_RULES = 6;
constexpr int32_t NUM_POLICIES = 9;

constexpr int32_t NUM_TITLE_TIERS = 16;
constexpr int32_t NUM_SAMPLE_FILES = 60;
constexpr int32_t MIN_SVG_FILES = 6555;
constexpr int32_t MAX_SVG_BYTES = 15360;
constexpr int32_t MIN_MANIFEST_ENTRIES = 105470;
constexpr double STAT_SE_FLOOR = 1e-6;
constexpr double STAT_T_VACUOUS = 1000.0;
constexpr double STAT_D_VACUOUS = 50.0;

enum class PolicyId : int32_t {
    POL_0_Control = 0,
    POL_1_FrequentCatalogSync = 1,
    POL_2_ShorterLoanPeriod = 2,
    POL_3_PreventiveBindingRepair = 3,
    POL_4_FrequentInterlibraryCourier = 4,
    POL_5_PopularTitleCopies = 5,
    POL_6_MemberLoanCap = 6,
    POL_7_CollectivePrebooking = 7,
    POL_8_BalancedPackage = 8
};

enum class DisturbanceId : int32_t {
    D0_Nominal = 0,
    D1_WarehouseFlood = 1,
    D2_ExamSurge = 2,
    D3_BudgetCut = 3,
    D4_CatalogSyncError = 4,
    D5_MoldInfestation = 5,
    D6_CourierDisruption = 6,
    D7_EpidemicClosure = 7,
    D8_MassLoss = 8,
    D9_ArchiveFire = 9
};

enum class QueueRuleId : int32_t {
    R0_FIFO = 0,
    R1_ShortestWait = 1,
    R2_LocalFirst = 2,
    R3_RarityPriority = 3,
    R4_SchoolCommunityBatch = 4,
    R5_AdaptiveInterlibrary = 5
};

struct ScenarioParams {
    int32_t scenario_id = 0;
    int32_t disturbance = 0;
    int32_t demand_regime = 0;
    int32_t wear_regime = 0;
    int32_t capacity_level = 0;
    int32_t queue_rule = 0;
    int32_t policy = 0;
    uint64_t crn_seed = 0;
};

struct Ledger {
    int64_t requested = 0;
    int64_t filled_local = 0;
    int64_t filled_interlibrary = 0;
    int64_t queued_end = 0;
    int64_t rejected = 0;
    int64_t failed_damaged_or_lost = 0;
    int64_t phantom_hits = 0;

    int64_t accounted_sum() const {
        return filled_local + filled_interlibrary + queued_end + rejected + failed_damaged_or_lost;
    }

    int64_t residual() const {
        return requested - accounted_sum();
    }
};

struct AllPairsResult {
    int64_t expected_pairs = DIRECTED_PAIRS;
    int64_t observed_pairs = 0;
    int64_t missing_pairs = 0;
    int64_t self_pairs = 0;
    uint64_t pair_hash = 0;
    int64_t interlibrary_links = 0;
    int64_t local_links = 0;
    int64_t blocked_links = 0;
};

struct ScenarioMetrics {
    int32_t scenario_id = 0;
    int32_t disturbance = 0;
    int32_t demand_regime = 0;
    int32_t wear_regime = 0;
    int32_t capacity_level = 0;
    int32_t queue_rule = 0;
    int32_t policy = 0;

    int64_t observed_pairs = 0;
    int64_t missing_pairs = 0;
    int64_t self_pairs = 0;

    Ledger ledger{};
    double filled_ratio = 0.0;
    double interlibrary_share = 0.0;
    double wait_mean = 0.0;
    double damage_loss_ratio = 0.0;
    double phantom_hold_ratio = 0.0;
    double handling_cost_idx = 0.0;
    double avg_condition_end = 0.0;
    double queue_pressure_idx = 0.0;
    uint64_t pair_hash = 0;
};

struct PolicyCRNEntry {
    std::string policy_name;
    double mean_filled_ratio = 0.0;
    double mean_damage_loss_ratio = 0.0;
    double mean_phantom_hold_ratio = 0.0;
    double mean_wait_mean = 0.0;
    double mean_handling_cost_idx = 0.0;
    double ci95 = 0.0;
    double diff_vs_ctrl = 0.0;
    double se = 0.0;
    double t_stat = 0.0;
    double effect_size = 0.0;
    bool ge_3se = false;
    bool is_hampa = false;
};

struct CriterionResult {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
    double se = 0.0;
    double effect_size = 0.0;
};

} // namespace stoa
