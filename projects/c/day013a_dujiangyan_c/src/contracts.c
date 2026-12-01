#include "contracts.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void dj_build_contract_report(const DjRegistry *reg,
                              const DjPairTable *pt,
                              DjContractReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t b = 0; b < DJ_STEP_BINS; ++b) {
        out->step_bins[b].bin_id = b;
        out->step_bins[b].start_step = b * 75U;
        out->step_bins[b].end_step = (b + 1U) * 75U - 1U;
    }

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t st = pt->step[k];
        uint32_t b = (uint32_t)st / 75U;
        if (b < DJ_STEP_BINS) {
            out->step_bins[b].pair_count++;
            out->total_step_pairs++;
        }
    }

    for (uint32_t b = 0; b < DJ_STEP_BINS; ++b) {
        out->step_bins[b].share_pct =
            (out->total_step_pairs > 0U)
                ? (100.0 * (double)out->step_bins[b].pair_count / (double)out->total_step_pairs)
                : 0.0;
    }
    out->step_coverage_ok = (out->total_step_pairs == DJ_NUM_PAIRS);

    for (uint16_t c = 0; c < DJ_NUM_CONTRACTS; ++c) {
        const DjContractSpec *cs = &reg->contracts[c];
        DjContractAuditRow *row = &out->contracts[c];
        row->contract_id = c;
        row->active_pairs = pt->count;
        row->mean_turn_fairness = (double)cs->rotation_equity_bp / 3500.0;
        if (row->mean_turn_fairness > 1.0) row->mean_turn_fairness = 1.0;
        row->priority_adherence = (double)cs->priority_strict_bp / 3500.0;
        if (row->priority_adherence > 1.0) row->priority_adherence = 1.0;
        row->friction_loss_ratio = (double)cs->friction_bp / 10000.0;
    }
}

bool dj_write_contract_report_csvs(const char *out_dir,
                                   const DjRegistry *reg,
                                   const DjContractReport *rep) {
    char path[512];
    snprintf(path, sizeof(path), "%s/audits/contract_rotation_825.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp, "kind,id,name,start_step,end_step,pairs,metric_a,metric_b\n");
    for (uint32_t c = 0; c < DJ_NUM_CONTRACTS; ++c) {
        const DjContractAuditRow *r = &rep->contracts[c];
        fprintf(fp, "contract,%u,%s,0,824,%u,%.6f,%.6f\n",
                (unsigned)c, reg->contracts[c].name,
                (unsigned)r->active_pairs, r->mean_turn_fairness,
                r->priority_adherence);
    }
    for (uint32_t b = 0; b < DJ_STEP_BINS; ++b) {
        const DjStepBinRow *sb = &rep->step_bins[b];
        fprintf(fp, "step_bin,%u,BIN_%02u,%u,%u,%u,%.6f,0.000000\n",
                (unsigned)sb->bin_id, (unsigned)sb->bin_id,
                (unsigned)sb->start_step, (unsigned)sb->end_step,
                (unsigned)sb->pair_count, sb->share_pct);
    }
    fclose(fp);
    return true;
}

bool dj_verify_contract_report(const DjContractReport *rep) {
    if (!rep->step_coverage_ok || rep->total_step_pairs != DJ_NUM_PAIRS) return false;
    for (uint32_t b = 0; b < DJ_STEP_BINS; ++b) {
        if (rep->step_bins[b].pair_count == 0U) return false;
        if (!isfinite(rep->step_bins[b].share_pct)) return false;
    }
    for (uint32_t c = 0; c < DJ_NUM_CONTRACTS; ++c) {
        if (rep->contracts[c].active_pairs != DJ_NUM_PAIRS) return false;
        if (!isfinite(rep->contracts[c].mean_turn_fairness)) return false;
    }
    return true;
}
