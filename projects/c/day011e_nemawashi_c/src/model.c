#include "model.h"

FlowLedger evaluate_flow_lot(
    int32_t offered,
    int32_t noise_ppm,
    int32_t tol_ppm,
    int32_t yield_bp,
    int32_t degrade_bp,
    int32_t avail_cap,
    int32_t direct_align_bp
) {
    FlowLedger l = {0, 0, 0, 0, 0, 0};
    if (offered <= 0) {
        return l;
    }
    l.flow_in = (int64_t)offered;

    /* Zero-capacity negative control: all offered flow is buffered/stored */
    if (avail_cap <= 0) {
        l.stored = (int64_t)offered;
        return l;
    }

    int32_t accepted_cap = offered < avail_cap ? offered : avail_cap;
    l.stored = (int64_t)(offered - accepted_cap);

    /* Noise/ambiguity gate: if noise exceeds tolerance, accepted_cap is rejected */
    if (noise_ppm > tol_ppm) {
        l.rejected = (int64_t)accepted_cap;
        return l;
    }

    int32_t denom = tol_ppm > 0 ? tol_ppm : 1;
    int32_t pen_bp = (int32_t)(((int64_t)noise_ppm * 1150LL) / denom);
    int32_t eff_yield = yield_bp - pen_bp - (degrade_bp / 3);
    if (eff_yield < 2500) eff_yield = 2500;
    if (eff_yield > 9950) eff_yield = 9950;

    int64_t useful = ((int64_t)accepted_cap * (int64_t)eff_yield) / 10000LL;
    l.rule_lost = (int64_t)accepted_cap - useful;

    int32_t da = direct_align_bp < 0 ? 0 : (direct_align_bp > 10000 ? 10000 : direct_align_bp);
    l.aligned_reused = (useful * (int64_t)da) / 10000LL;
    l.recovered = useful - l.aligned_reused;
    return l;
}

int flow_ledger_is_balanced(const FlowLedger *l) {
    if (l->flow_in < 0 || l->aligned_reused < 0 || l->recovered < 0 ||
        l->rejected < 0 || l->rule_lost < 0 || l->stored < 0) {
        return 0;
    }
    int64_t sum = l->aligned_reused + l->recovered + l->rejected + l->rule_lost + l->stored;
    return sum == l->flow_in;
}

int verify_model_fixtures_and_negatives(void) {
    /* Hand-calculated fixture 1: clean lot */
    FlowLedger f1 = evaluate_flow_lot(10000, 0, 4000, 9000, 300, 20000, 4000);
    /* eff_yield = 9000 - 0 - 100 = 8900 => useful=8900, lost=1100, reused=3560, recovered=5340 */
    if (!flow_ledger_is_balanced(&f1)) return 0;
    if (f1.aligned_reused != 3560 || f1.recovered != 5340 || f1.rule_lost != 1100 || f1.rejected != 0 || f1.stored != 0) return 0;

    /* Negative control 1: zero-capacity => stored=10000, useful=0 */
    FlowLedger nc1 = evaluate_flow_lot(10000, 400, 4000, 9000, 300, 0, 4000);
    if (!flow_ledger_is_balanced(&nc1) || nc1.stored != 10000 || nc1.aligned_reused != 0 || nc1.recovered != 0) return 0;

    /* Negative control 2: noise > tol => rejected=10000, useful=0 */
    FlowLedger nc2 = evaluate_flow_lot(10000, 4500, 4000, 9000, 300, 15000, 4000);
    if (!flow_ledger_is_balanced(&nc2) || nc2.rejected != 10000 || nc2.aligned_reused != 0 || nc2.recovered != 0) return 0;

    /* Negative control 3: zero offer => all 0 */
    FlowLedger nc3 = evaluate_flow_lot(0, 100, 4000, 9000, 300, 15000, 4000);
    if (!flow_ledger_is_balanced(&nc3) || nc3.flow_in != 0) return 0;

    return 1;
}
