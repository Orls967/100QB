#include "piracy_audit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

ShPiracyAuditReport sh_build_piracy_audit_report(const ShScenarioResult *results, uint32_t n_jobs) {
    ShPiracyAuditReport pa;
    memset(&pa, 0, sizeof(pa));

    int cnt_q[SH_NUM_QUALITIES] = {0};
    int cnt_d[SH_NUM_DISRUPTIONS] = {0};

    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        uint8_t q = r->qual_id;
        uint8_t d = r->dis_id;
        if (q < SH_NUM_QUALITIES) {
            pa.qual_loss_ratio[q] += r->loss_ratio;
            pa.qual_rights_reject[q] += r->rights_conflict_reject_ratio;
            cnt_q[q]++;
        }
        if (d < SH_NUM_DISRUPTIONS) {
            pa.dis_leakage_idx[d] += r->royalty_leakage_idx;
            pa.dis_loss_ratio[d] += r->loss_ratio;
            cnt_d[d]++;
        }
    }

    for (int q = 0; q < SH_NUM_QUALITIES; ++q) {
        if (cnt_q[q] > 0) {
            pa.qual_loss_ratio[q] /= (double)cnt_q[q];
            pa.qual_rights_reject[q] /= (double)cnt_q[q];
        }
    }
    for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
        if (cnt_d[d] > 0) {
            pa.dis_leakage_idx[d] /= (double)cnt_d[d];
            pa.dis_loss_ratio[d] /= (double)cnt_d[d];
        }
    }

    if (cnt_q[0] > 0 && cnt_q[SH_NUM_QUALITIES - 1] > 0) {
        pa.meta_cliff_slope = pa.qual_rights_reject[SH_NUM_QUALITIES - 1] - pa.qual_rights_reject[0];
        pa.orphan_risk_ratio = pa.qual_rights_reject[SH_NUM_QUALITIES - 1];
    }
    if (cnt_d[0] > 0 && cnt_d[1] > 0 && pa.dis_leakage_idx[0] > 1e-9) {
        pa.piracy_elasticity = (pa.dis_loss_ratio[1] - pa.dis_loss_ratio[0]) /
                               (pa.dis_leakage_idx[1] - pa.dis_leakage_idx[0] + 1e-9);
    }

    pa.monotonicity_ok = (pa.qual_rights_reject[SH_NUM_QUALITIES - 1] >= pa.qual_rights_reject[0]);
    return pa;
}

bool sh_verify_piracy_audit_invariants(const ShPiracyAuditReport *pa) {
    if (!isfinite(pa->meta_cliff_slope) || !isfinite(pa->orphan_risk_ratio) ||
        !isfinite(pa->piracy_elasticity)) {
        return false;
    }
    for (int q = 0; q < SH_NUM_QUALITIES; ++q) {
        if (!isfinite(pa->qual_loss_ratio[q]) || pa->qual_loss_ratio[q] < 0.0 ||
            pa->qual_loss_ratio[q] > 1.0) {
            return false;
        }
        if (!isfinite(pa->qual_rights_reject[q]) || pa->qual_rights_reject[q] < 0.0 ||
            pa->qual_rights_reject[q] > 1.0) {
            return false;
        }
    }
    for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
        if (!isfinite(pa->dis_leakage_idx[d]) || pa->dis_leakage_idx[d] < 0.0 ||
            pa->dis_leakage_idx[d] > 1.0) {
            return false;
        }
        if (!isfinite(pa->dis_loss_ratio[d]) || pa->dis_loss_ratio[d] < 0.0 ||
            pa->dis_loss_ratio[d] > 1.0) {
            return false;
        }
    }
    return true;
}

bool sh_write_piracy_audit_json(const char *out_dir, const ShPiracyAuditReport *pa) {
    char path[512];
    snprintf(path, sizeof(path), "%s/piracy_audit.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"meta_cliff_slope\": %.6f,\n", pa->meta_cliff_slope);
    fprintf(fp, "  \"orphan_risk_ratio\": %.6f,\n", pa->orphan_risk_ratio);
    fprintf(fp, "  \"piracy_elasticity\": %.6f,\n", pa->piracy_elasticity);
    fprintf(fp, "  \"monotonicity_ok\": %s,\n", pa->monotonicity_ok ? "true" : "false");
    fprintf(fp, "  \"dis_loss_ratio\": [");
    for (int d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
        fprintf(fp, "%.6f%s", pa->dis_loss_ratio[d], (d == SH_NUM_DISRUPTIONS - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return true;
}
