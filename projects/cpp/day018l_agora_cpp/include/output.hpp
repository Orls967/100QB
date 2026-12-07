#pragma once
#include "model.hpp"
#include "registry.hpp"
#include "stats.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace agora {

inline constexpr std::size_t kSampleCsvCount = 60;

struct AuditMeta {
    const Registry* reg;
    std::size_t unused_roles;
    std::size_t min_entities_per_role;
    bool trace_ok;
    bool hand_ok;
    bool catalog_ok;
    std::size_t distinct_ecos;
    std::size_t constant_cols;
    double placebo_diff;
    int64_t max_slot_res;
    int64_t max_cust_res;
    int64_t max_perm_res;
};

struct CriterionEntry {
    const char* id;
    const char* description;
    const char* status;
    std::string measured;
    const char* threshold;
};

struct ResultsMeta {
    const char* mode;
    std::size_t workers;
    int64_t elapsed_ms;
    std::string det_csv_fnv1a;
    std::string det_svg_fnv1a;
    std::string small_csv_fnv1a;
    std::size_t scenarios_run;
    std::size_t svg_count;
    std::size_t sample_count;
    std::size_t manifest_entries;
    std::size_t manifest_bytes;
    std::size_t logical_lines;
    std::size_t total_lines;
    std::size_t constant_cols;
    std::size_t non_finite_count;
    const AuditMeta* audit;
    std::vector<std::string> vac_flags;
    std::vector<PolicyCrnSummary> policies;
    std::vector<HypothesisCheck> hypotheses;
    InteractionCheck interaction;
};

std::string HashScenariosCsv(const std::vector<ScenarioRow>& rows);
std::pair<std::string, std::size_t> WriteScenariosCsvAndSamples(const std::string& out_dir, const std::vector<ScenarioRow>& rows);
void WriteBenchmarkEcosystems(const std::string& out_dir, const std::vector<EcosystemBenchmark>& ecos);
void WriteTraceSentinel(const std::string& out_dir, const std::vector<TraceEntry>& traces);
void WriteAuditSummary(const std::string& out_dir, const AuditMeta& a);
std::vector<CriterionEntry> EvaluateCriteria(const ResultsMeta& m);
void WriteResultsJson(const std::string& out_dir, const ResultsMeta& m);
std::pair<std::size_t, std::size_t> WriteManifest(
    const std::string& out_dir,
    const std::vector<std::string>& svg_names,
    std::size_t sample_count,
    const std::vector<ScenarioRow>& rows,
    const std::vector<TraceEntry>& traces,
    const std::vector<EcosystemBenchmark>& ecos
);

} // namespace agora
