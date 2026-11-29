#include "entity_catalog.hpp"

namespace fed {

static std::array<EntityCatalogEntry, NUM_ENTITIES> build_catalog_256() {
    static const std::array<const char*, 32> comp_prefixes{
        "core-pkg", "sdk-runtime", "cli-driver", "crypto-lib",
        "index-shard", "cdn-edge", "mirror-sync", "cache-proxy",
        "ci-worker", "attest-svc", "sbom-gen", "sandbox-gate",
        "dep-resolver", "lock-audit", "reach-eng", "graph-idx",
        "base-rootfs", "img-builder", "sig-verify", "layer-scan",
        "triage-bot", "fuzz-farm", "cvss-eval", "embargo-hub",
        "canary-gw", "prod-mesh", "rollout-ctrl", "sla-guard",
        "audit-sink", "trust-eval", "fed-envoy", "recov-orch"
    };
    const auto& ecos = ecosystem_specs();
    std::array<int, NUM_ENTITIES> eco_assign{};
    int idx = 0;
    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
        for (int k = 0; k < ecos[e].entity_count; ++k) {
            eco_assign[idx++] = e;
        }
    }
    static const std::array<const char*, NUM_ENTITIES> codes{{
        "ENT_000","ENT_001","ENT_002","ENT_003","ENT_004","ENT_005","ENT_006","ENT_007",
        "ENT_008","ENT_009","ENT_010","ENT_011","ENT_012","ENT_013","ENT_014","ENT_015",
        "ENT_016","ENT_017","ENT_018","ENT_019","ENT_020","ENT_021","ENT_022","ENT_023",
        "ENT_024","ENT_025","ENT_026","ENT_027","ENT_028","ENT_029","ENT_030","ENT_031",
        "ENT_032","ENT_033","ENT_034","ENT_035","ENT_036","ENT_037","ENT_038","ENT_039",
        "ENT_040","ENT_041","ENT_042","ENT_043","ENT_044","ENT_045","ENT_046","ENT_047",
        "ENT_048","ENT_049","ENT_050","ENT_051","ENT_052","ENT_053","ENT_054","ENT_055",
        "ENT_056","ENT_057","ENT_058","ENT_059","ENT_060","ENT_061","ENT_062","ENT_063",
        "ENT_064","ENT_065","ENT_066","ENT_067","ENT_068","ENT_069","ENT_070","ENT_071",
        "ENT_072","ENT_073","ENT_074","ENT_075","ENT_076","ENT_077","ENT_078","ENT_079",
        "ENT_080","ENT_081","ENT_082","ENT_083","ENT_084","ENT_085","ENT_086","ENT_087",
        "ENT_088","ENT_089","ENT_090","ENT_091","ENT_092","ENT_093","ENT_094","ENT_095",
        "ENT_096","ENT_097","ENT_098","ENT_099","ENT_100","ENT_101","ENT_102","ENT_103",
        "ENT_104","ENT_105","ENT_106","ENT_107","ENT_108","ENT_109","ENT_110","ENT_111",
        "ENT_112","ENT_113","ENT_114","ENT_115","ENT_116","ENT_117","ENT_118","ENT_119",
        "ENT_120","ENT_121","ENT_122","ENT_123","ENT_124","ENT_125","ENT_126","ENT_127",
        "ENT_128","ENT_129","ENT_130","ENT_131","ENT_132","ENT_133","ENT_134","ENT_135",
        "ENT_136","ENT_137","ENT_138","ENT_139","ENT_140","ENT_141","ENT_142","ENT_143",
        "ENT_144","ENT_145","ENT_146","ENT_147","ENT_148","ENT_149","ENT_150","ENT_151",
        "ENT_152","ENT_153","ENT_154","ENT_155","ENT_156","ENT_157","ENT_158","ENT_159",
        "ENT_160","ENT_161","ENT_162","ENT_163","ENT_164","ENT_165","ENT_166","ENT_167",
        "ENT_168","ENT_169","ENT_170","ENT_171","ENT_172","ENT_173","ENT_174","ENT_175",
        "ENT_176","ENT_177","ENT_178","ENT_179","ENT_180","ENT_181","ENT_182","ENT_183",
        "ENT_184","ENT_185","ENT_186","ENT_187","ENT_188","ENT_189","ENT_190","ENT_191",
        "ENT_192","ENT_193","ENT_194","ENT_195","ENT_196","ENT_197","ENT_198","ENT_199",
        "ENT_200","ENT_201","ENT_202","ENT_203","ENT_204","ENT_205","ENT_206","ENT_207",
        "ENT_208","ENT_209","ENT_210","ENT_211","ENT_212","ENT_213","ENT_214","ENT_215",
        "ENT_216","ENT_217","ENT_218","ENT_219","ENT_220","ENT_221","ENT_222","ENT_223",
        "ENT_224","ENT_225","ENT_226","ENT_227","ENT_228","ENT_229","ENT_230","ENT_231",
        "ENT_232","ENT_233","ENT_234","ENT_235","ENT_236","ENT_237","ENT_238","ENT_239",
        "ENT_240","ENT_241","ENT_242","ENT_243","ENT_244","ENT_245","ENT_246","ENT_247",
        "ENT_248","ENT_249","ENT_250","ENT_251","ENT_252","ENT_253","ENT_254","ENT_255"
    }};
    std::array<EntityCatalogEntry, NUM_ENTITIES> cat{};
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        int e = eco_assign[i];
        int r = i % NUM_ROLES;
        const char* pfx = comp_prefixes[(i * 5 + e) % comp_prefixes.size()];
        int64_t cap = 7500 + ((i * 173) % 5000);
        int64_t tr = 7600 + ((i * 131) % 2300);
        int64_t exp = 6800 + ((i * 197) % 6200);
        cat[i] = {i, codes[i], e, r, pfx, cap, tr, exp};
    }
    return cat;
}

const std::array<EntityCatalogEntry, NUM_ENTITIES>& entity_catalog_256() {
    static const auto cat = build_catalog_256();
    return cat;
}

} // namespace fed
