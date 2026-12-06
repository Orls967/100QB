#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "registry.hpp"
#include "rng.hpp"

namespace zunft {

enum class ScarcityRegime : int {
    Scarc0Abundant = 0,
    Scarc1StableLimited = 1,
    Scarc2Seasonal = 2,
    Scarc3RightTailLead = 3,
    Scarc4SingleMaterialShort = 4,
    Scarc5DualMaterialShort = 5,
    Scarc6Intermittent = 6,
    Scarc7PriceSurge = 7,
    Scarc8ClusterCorrelated = 8,
};
constexpr std::size_t NUM_SCARC_REGIMES = 9;

enum class SkillRegime : int {
    Skill0FastShortLag = 0,
    Skill1Moderate = 1,
    Skill2SlowTransfer = 2,
    Skill3SingleKeyMaster = 3,
    Skill4ClusterCorrelated = 4,
};
constexpr std::size_t NUM_SKILL_REGIMES = 5;

enum class CapacityLevel : int {
    Cap0Tight = 0,
    Cap1Baseline = 1,
    Cap2Expanded = 2,
    Cap3Abundant = 3,
};
constexpr std::size_t NUM_CAP_LEVELS = 4;

enum class OperationRule : int {
    Rule0MostEndangeredFirst = 0,
    Rule1MaterialAvailableFirst = 1,
    Rule2CostFirst = 2,
    Rule3SkillTransferFirst = 3,
    Rule4VisitorValueFirst = 4,
    Rule5AdaptiveTriage = 5,
};
constexpr std::size_t NUM_RULES = 6;

enum class DisruptionProfile : int {
    D0Nominal = 0,
    D1MaterialShortage = 1,
    D2MasterRetirementWave = 2,
    D3DamageSurge = 3,
    D4PermitFreeze = 4,
    D5FundingGap = 5,
    D6ClimateDecayWave = 6,
    D7EmergencyShoring = 7,
    D8MaterialSubstitution = 8,
    D9CompoundShortageRetirement = 9,
};
constexpr std::size_t NUM_DISRUPTIONS = 10;

enum class PolicyId : int {
    Pol0Control = 0,
    Pol1StrategicReserve = 1,
    Pol2ApprenticeExpansion = 2,
    Pol3SalvageReuse = 3,
    Pol4VulnerabilityTriage = 4,
    Pol5GuildMasterRotation = 5,
    Pol6ClimateVault = 6,
    Pol7DonorSmoothing = 7,
    Pol8ComboReserveApprentice = 8,
};
constexpr std::size_t NUM_POLICIES = 9;

struct WorkshopState {
    std::size_t eco_id = 0;
    std::size_t cluster_id = 0;

    // Material Ledger: initial + procured + internal_in == consumed + wasted + internal_out + current
    std::int64_t material_stock = 0;
    std::int64_t initial_material_unit = 0;
    std::int64_t procured_material_unit = 0;
    std::int64_t consumed_material_unit = 0;
    std::int64_t wasted_material_unit = 0;
    std::int64_t internal_mat_in = 0;
    std::int64_t internal_mat_out = 0;
    std::int64_t reserve_stock = 0;

    // Skill Hour Ledger: initial + trained == applied + lost + current
    std::int64_t skill_hours = 0;
    std::int64_t initial_skill_hour_unit = 0;
    std::int64_t trained_skill_hour_unit = 0;
    std::int64_t applied_skill_hour_unit = 0;
    std::int64_t lost_skill_hour_unit = 0;
    std::int64_t apprentice_pipeline = 0;

    // Restoration Workload Ledger: initial + newly_damaged == completed + deferred_loss + current
    std::int64_t backlog_work = 0;
    std::int64_t initial_backlog_work_unit = 0;
    std::int64_t newly_damaged_work_unit = 0;
    std::int64_t completed_work_unit = 0;
    std::int64_t deferred_loss_work_unit = 0;

    // Auxiliary Domain Metrics
    std::int64_t authenticity_loss_unit = 0;
    std::int64_t travel_hour_unit = 0;
    std::int64_t shoring_ready = 0;
    double budget_pool = 100.0;
    double wait_tick_accum = 0.0;
    std::size_t wait_samples = 0;
    double recovery_tick_accum = 0.0;
    std::size_t recovery_samples = 0;

    std::int64_t material_ledger_residual() const;
    std::int64_t skill_ledger_residual() const;
    std::int64_t workload_ledger_residual() const;
};

double capacity_multiplier(CapacityLevel cap);

// Implements SIM-14 core mechanism ProcureAndConsumeMaterials.
void ProcureAndConsumeMaterials(
    Xoshiro256Pp& g,
    std::size_t tick,
    const Registry& reg,
    std::vector<WorkshopState>& states,
    ScarcityRegime scarc,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol);

} // namespace zunft
