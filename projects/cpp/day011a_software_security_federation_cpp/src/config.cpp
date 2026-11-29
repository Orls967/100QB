#include "config.hpp"

namespace fed {

const std::array<EcosystemSpec, NUM_ECOSYSTEMS>& ecosystem_specs() {
    static const std::array<EcosystemSpec, NUM_ECOSYSTEMS> specs{{
        {0, "E0_SOURCE_FORGE", "Source Forge", 37, "patch_avail_step",
         "Minimize time to verified patch availability", 12000, 10500, 9200},
        {1, "E1_REGISTRY_INDEX", "Registry Index", 37, "yank_update_step",
         "Minimize stale cache and artifact yank propagation lag", 10500, 11000, 10800},
        {2, "E2_BUILD_FOUNDRY", "Build Foundry", 37, "held_artifacts",
         "Maximize held vulnerable artifacts and reproducible builds", 11500, 10200, 9600},
        {3, "E3_DEPENDENCY_GRAPH", "Dependency Graph", 37, "transitive_exposed",
         "Minimize transitive exposure and speed safe version adoption", 13000, 9800, 11800},
        {4, "E4_IMAGE_HARBOR", "Image Harbor", 36, "images_revoked",
         "Maximize timely image revocation, rebuilds, and signature checks", 12500, 10000, 10400},
        {5, "E5_DISCLOSURE_SENTINEL", "Disclosure Sentinel", 36, "detect_step",
         "Minimize detection and disclosure latency with high precision", 9500, 11200, 9000},
        {6, "E6_PRODUCTION_FRONTLINE", "Production Frontline", 36, "prod_exposure_steps",
         "Minimize production exposure and downtime while keeping SLA", 14000, 9600, 11200}
    }};
    return specs;
}

const std::array<VulnClassSpec, NUM_VULN_CLASSES>& vuln_class_specs() {
    static const std::array<VulnClassSpec, NUM_VULN_CLASSES> specs{{
        {0, "V0_ZERO_CONTROL", "Synthetic Zero-Vuln Control", 0, 0, 0, 0, true},
        {1, "V1_TYPOSQUAT_HOOK", "Install-Hook Typosquat", 7200, 4800, 8200, 4200, false},
        {2, "V2_PROTO_POLLUTION", "Transitive Prototype/Config Mutation", 6800, 6200, 11500, 6500, false},
        {3, "V3_DESERIALIZE_RCE", "Unsafe Deserialization RCE", 9600, 5400, 9800, 8400, false},
        {4, "V4_MAINTAINER_HIJACK", "Maintainer Token Compromise", 9200, 7800, 12400, 7200, false},
        {5, "V5_BUILD_TAMPER", "Hermetic Build Cache Poisoning", 8800, 8400, 10600, 9100, false},
        {6, "V6_CRYPTO_DOWNGRADE", "Signature & TLS Downgrade Flaw", 7900, 7100, 9200, 7800, false},
        {7, "V7_WORMABLE_BASE_IMG", "Wormable Base-Image Native Overflow", 10000, 6600, 13200, 9600, false}
    }};
    return specs;
}

const std::array<PolicySpec, NUM_POLICIES>& policy_specs() {
    static const std::array<PolicySpec, NUM_POLICIES> specs{{
        {0, "P0_NoMitigation", "Kontrol Tanpa Mitigasi", 0, 0, 0, 0, 0, 0, 0, 1000, 0},
        {1, "P1_CoordinatedDisclosure", "Koordinasi Disclosure", 3800, 800, 1200, 600, 500, 1100, 900, 4200, 350},
        {2, "P2_RegistryQuarantine", "Karantina Registri", 1400, 4500, 900, 1800, 2200, 800, 600, 5400, 1600},
        {3, "P3_ReachabilityPatch", "Prioritas Patch Berbasis Reachability", 2000, 1200, 4600, 1400, 2400, 1900, 1500, 5100, 400},
        {4, "P4_BuildProvenance", "Verifikasi Build dan Provenance", 1500, 2100, 1100, 4800, 1500, 1400, 1000, 5800, 650},
        {5, "P5_DependencyClamp", "Pembatasan Dependency", 1200, 2400, 2200, 1600, 4700, 1100, 800, 5200, 1150},
        {6, "P6_UnifiedRollout", "Rollout Terpadu", 2400, 2200, 2500, 2300, 2100, 4600, 2600, 6900, 700},
        {7, "P7_BalancedRecovery", "Pemulihan Seimbang", 3100, 2900, 3200, 3100, 2800, 3500, 4200, 6400, 450}
    }};
    return specs;
}

const std::array<const char*, NUM_IMPACT_LEVELS>& impact_level_names() {
    static const std::array<const char*, NUM_IMPACT_LEVELS> names{
        "L0_LOW", "L1_MODERATE", "L2_HIGH", "L3_CRITICAL", "L4_CATASTROPHIC"
    };
    return names;
}

const std::array<const char*, NUM_DISC_POLICIES>& disclosure_policy_names() {
    static const std::array<const char*, NUM_DISC_POLICIES> names{
        "D0_OPEN_IMMEDIATE", "D1_SHORT_EMBARGO", "D2_COORD_FEDERATION", "D3_STRICT_TIERED"
    };
    return names;
}

const std::array<const char*, NUM_PATCH_CAPS>& patch_capacity_names() {
    static const std::array<const char*, NUM_PATCH_CAPS> names{
        "C0_CONSTRAINED", "C1_STANDARD", "C2_ELEVATED", "C3_SURGE_READY"
    };
    return names;
}

const std::array<const char*, NUM_INTEROP_REGIMES>& interop_regime_names() {
    static const std::array<const char*, NUM_INTEROP_REGIMES> names{
        "I0_SILOED", "I1_BILATERAL", "I2_FEDERATED_SCHEMA", "I3_FULL_MESH_ATTEST"
    };
    return names;
}

const std::array<const char*, NUM_LAG_PROFILES>& lag_profile_names() {
    static const std::array<const char*, NUM_LAG_PROFILES> names{
        "R0_INSTANT", "R1_FAST", "R2_NOMINAL", "R3_GUARDED",
        "R4_DELAYED", "R5_CONGESTED", "R6_STALLED", "R7_SEVERE_LAG"
    };
    return names;
}

} // namespace fed
