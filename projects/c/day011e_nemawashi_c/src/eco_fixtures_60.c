#include "eco_fixtures_60.h"
#include "model.h"

const EcoHandFixture ECO_HAND_FIXTURES_60[NUM_ECOSYSTEMS * 3] = {
    {
        .eco_id = 0, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 5464, .expected_recovered = 12750, .expected_rejected = 0, .expected_lost = 1786, .expected_stored = 0,
    },
    {
        .eco_id = 0, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1050, .avail_cap = 12000, .direct_align_bp = 3000,
        .expected_reused = 3175, .expected_recovered = 7409, .expected_rejected = 0, .expected_lost = 1416, .expected_stored = 8000,
    },
    {
        .eco_id = 0, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4500, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 1, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 6255, .expected_recovered = 11619, .expected_rejected = 0, .expected_lost = 2126, .expected_stored = 0,
    },
    {
        .eco_id = 1, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 950, .avail_cap = 12000, .direct_align_bp = 3500,
        .expected_reused = 3633, .expected_recovered = 6747, .expected_rejected = 0, .expected_lost = 1620, .expected_stored = 8000,
    },
    {
        .eco_id = 1, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4100, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 2, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 7373, .expected_recovered = 11061, .expected_rejected = 0, .expected_lost = 1566, .expected_stored = 0,
    },
    {
        .eco_id = 2, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 850, .avail_cap = 12000, .direct_align_bp = 4000,
        .expected_reused = 4286, .expected_recovered = 6430, .expected_rejected = 0, .expected_lost = 1284, .expected_stored = 8000,
    },
    {
        .eco_id = 2, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 3700, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 3, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 8397, .expected_recovered = 10263, .expected_rejected = 0, .expected_lost = 1340, .expected_stored = 0,
    },
    {
        .eco_id = 3, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1150, .avail_cap = 12000, .direct_align_bp = 4500,
        .expected_reused = 4882, .expected_recovered = 5969, .expected_rejected = 0, .expected_lost = 1149, .expected_stored = 8000,
    },
    {
        .eco_id = 3, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4900, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 4, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 8820, .expected_recovered = 8820, .expected_rejected = 0, .expected_lost = 2360, .expected_stored = 0,
    },
    {
        .eco_id = 4, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1025, .avail_cap = 12000, .direct_align_bp = 5000,
        .expected_reused = 5119, .expected_recovered = 5120, .expected_rejected = 0, .expected_lost = 1761, .expected_stored = 8000,
    },
    {
        .eco_id = 4, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4400, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 5, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 5160, .expected_recovered = 12040, .expected_rejected = 0, .expected_lost = 2800, .expected_stored = 0,
    },
    {
        .eco_id = 5, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 725, .avail_cap = 12000, .direct_align_bp = 3000,
        .expected_reused = 2992, .expected_recovered = 6983, .expected_rejected = 0, .expected_lost = 2025, .expected_stored = 8000,
    },
    {
        .eco_id = 5, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 3200, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 6, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 6297, .expected_recovered = 11697, .expected_rejected = 0, .expected_lost = 2006, .expected_stored = 0,
    },
    {
        .eco_id = 6, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 600, .avail_cap = 12000, .direct_align_bp = 3500,
        .expected_reused = 3658, .expected_recovered = 6794, .expected_rejected = 0, .expected_lost = 1548, .expected_stored = 8000,
    },
    {
        .eco_id = 6, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 2700, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 7, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 7552, .expected_recovered = 11328, .expected_rejected = 0, .expected_lost = 1120, .expected_stored = 0,
    },
    {
        .eco_id = 7, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 525, .avail_cap = 12000, .direct_align_bp = 4000,
        .expected_reused = 4393, .expected_recovered = 6590, .expected_rejected = 0, .expected_lost = 1017, .expected_stored = 8000,
    },
    {
        .eco_id = 7, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 2400, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 8, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 7542, .expected_recovered = 9218, .expected_rejected = 0, .expected_lost = 3240, .expected_stored = 0,
    },
    {
        .eco_id = 8, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1300, .avail_cap = 12000, .direct_align_bp = 4500,
        .expected_reused = 4369, .expected_recovered = 5342, .expected_rejected = 0, .expected_lost = 2289, .expected_stored = 8000,
    },
    {
        .eco_id = 8, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 5500, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 9, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 8710, .expected_recovered = 8710, .expected_rejected = 0, .expected_lost = 2580, .expected_stored = 0,
    },
    {
        .eco_id = 9, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 900, .avail_cap = 12000, .direct_align_bp = 5000,
        .expected_reused = 5053, .expected_recovered = 5054, .expected_rejected = 0, .expected_lost = 1893, .expected_stored = 8000,
    },
    {
        .eco_id = 9, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 3900, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 10, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 5328, .expected_recovered = 12432, .expected_rejected = 0, .expected_lost = 2240, .expected_stored = 0,
    },
    {
        .eco_id = 10, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 675, .avail_cap = 12000, .direct_align_bp = 3000,
        .expected_reused = 3093, .expected_recovered = 7218, .expected_rejected = 0, .expected_lost = 1689, .expected_stored = 8000,
    },
    {
        .eco_id = 10, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 3000, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 11, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 6489, .expected_recovered = 12051, .expected_rejected = 0, .expected_lost = 1460, .expected_stored = 0,
    },
    {
        .eco_id = 11, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 550, .avail_cap = 12000, .direct_align_bp = 3500,
        .expected_reused = 3772, .expected_recovered = 7007, .expected_rejected = 0, .expected_lost = 1221, .expected_stored = 8000,
    },
    {
        .eco_id = 11, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 2500, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 12, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 7597, .expected_recovered = 11397, .expected_rejected = 0, .expected_lost = 1006, .expected_stored = 0,
    },
    {
        .eco_id = 12, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 450, .avail_cap = 12000, .direct_align_bp = 4000,
        .expected_reused = 4420, .expected_recovered = 6632, .expected_rejected = 0, .expected_lost = 948, .expected_stored = 8000,
    },
    {
        .eco_id = 12, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 2100, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 13, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 7461, .expected_recovered = 9119, .expected_rejected = 0, .expected_lost = 3420, .expected_stored = 0,
    },
    {
        .eco_id = 13, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1450, .avail_cap = 12000, .direct_align_bp = 4500,
        .expected_reused = 4321, .expected_recovered = 5282, .expected_rejected = 0, .expected_lost = 2397, .expected_stored = 8000,
    },
    {
        .eco_id = 13, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 6100, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 14, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 9054, .expected_recovered = 9054, .expected_rejected = 0, .expected_lost = 1892, .expected_stored = 0,
    },
    {
        .eco_id = 14, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 975, .avail_cap = 12000, .direct_align_bp = 5000,
        .expected_reused = 5260, .expected_recovered = 5260, .expected_rejected = 0, .expected_lost = 1480, .expected_stored = 8000,
    },
    {
        .eco_id = 14, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4200, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 15, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 5270, .expected_recovered = 12298, .expected_rejected = 0, .expected_lost = 2432, .expected_stored = 0,
    },
    {
        .eco_id = 15, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1075, .avail_cap = 12000, .direct_align_bp = 3000,
        .expected_reused = 3058, .expected_recovered = 7138, .expected_rejected = 0, .expected_lost = 1804, .expected_stored = 8000,
    },
    {
        .eco_id = 15, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 4600, .avail_cap = 30000, .direct_align_bp = 3000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 16, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 6568, .expected_recovered = 12200, .expected_rejected = 0, .expected_lost = 1232, .expected_stored = 0,
    },
    {
        .eco_id = 16, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 575, .avail_cap = 12000, .direct_align_bp = 3500,
        .expected_reused = 3820, .expected_recovered = 7096, .expected_rejected = 0, .expected_lost = 1084, .expected_stored = 8000,
    },
    {
        .eco_id = 16, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 2600, .avail_cap = 30000, .direct_align_bp = 3500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 17, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 6797, .expected_recovered = 10197, .expected_rejected = 0, .expected_lost = 3006, .expected_stored = 0,
    },
    {
        .eco_id = 17, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1225, .avail_cap = 12000, .direct_align_bp = 4000,
        .expected_reused = 3940, .expected_recovered = 5912, .expected_rejected = 0, .expected_lost = 2148, .expected_stored = 8000,
    },
    {
        .eco_id = 17, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 5200, .avail_cap = 30000, .direct_align_bp = 4000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 18, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 7359, .expected_recovered = 8995, .expected_rejected = 0, .expected_lost = 3646, .expected_stored = 0,
    },
    {
        .eco_id = 18, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 1375, .avail_cap = 12000, .direct_align_bp = 4500,
        .expected_reused = 4260, .expected_recovered = 5208, .expected_rejected = 0, .expected_lost = 2532, .expected_stored = 8000,
    },
    {
        .eco_id = 18, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 5800, .avail_cap = 30000, .direct_align_bp = 4500,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
    {
        .eco_id = 19, .regime = "clean_full_cap",
        .offered = 20000, .noise_ppm = 0, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 9020, .expected_recovered = 9020, .expected_rejected = 0, .expected_lost = 1960, .expected_stored = 0,
    },
    {
        .eco_id = 19, .regime = "partial_cap_stored",
        .offered = 20000, .noise_ppm = 875, .avail_cap = 12000, .direct_align_bp = 5000,
        .expected_reused = 5239, .expected_recovered = 5240, .expected_rejected = 0, .expected_lost = 1521, .expected_stored = 8000,
    },
    {
        .eco_id = 19, .regime = "over_noise_reject",
        .offered = 20000, .noise_ppm = 3800, .avail_cap = 30000, .direct_align_bp = 5000,
        .expected_reused = 0, .expected_recovered = 0, .expected_rejected = 20000, .expected_lost = 0, .expected_stored = 0,
    },
};

int verify_explicit_60_fixtures(void) {
    for (int i = 0; i < NUM_ECOSYSTEMS * 3; i++) {
        const EcoHandFixture *fx = &ECO_HAND_FIXTURES_60[i];
        const EcosystemConfig *eco = &ECOSYSTEMS[fx->eco_id];
        FlowLedger got = evaluate_flow_lot(fx->offered, fx->noise_ppm, eco->base_reject_thresh_ppm,
                                           eco->base_yield_bp, eco->base_degrade_bp, fx->avail_cap, fx->direct_align_bp);
        if (!flow_ledger_is_balanced(&got)) return 0;
        if (got.aligned_reused != fx->expected_reused || got.recovered != fx->expected_recovered ||
            got.rejected != fx->expected_rejected || got.rule_lost != fx->expected_lost ||
            got.stored != fx->expected_stored) return 0;
    }
    return 1;
}
