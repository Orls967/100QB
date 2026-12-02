#include "contracts.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

ShContractReport sh_build_contract_report(const ShScenarioResult *results, uint32_t n_jobs,
                                          const ShRegistry *reg, const ShPairTable *pt) {
    ShContractReport cr;
    memset(&cr, 0, sizeof(cr));

    int cnt_con[SH_NUM_CONTRACTS] = {0};
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        uint8_t c = r->con_id;
        if (c < SH_NUM_CONTRACTS) {
            cr.contract_lic_ratio[c] += r->licensed_ratio;
            cr.contract_sublic_ratio[c] += r->sublicense_ratio;
            cr.contract_dispute_idx[c] += r->dispute_idx;
            cnt_con[c]++;
        }
    }
    for (int c = 0; c < SH_NUM_CONTRACTS; ++c) {
        if (cnt_con[c] > 0) {
            cr.contract_lic_ratio[c] /= (double)cnt_con[c];
            cr.contract_sublic_ratio[c] /= (double)cnt_con[c];
            cr.contract_dispute_idx[c] /= (double)cnt_con[c];
        }
    }

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        int bin = (int)(pt->step[k] / SH_STEPS_PER_BIN);
        if (bin < 0) bin = 0;
        if (bin >= SH_CONTRACT_BINS) bin = SH_CONTRACT_BINS - 1;

        uint64_t noise = sh_pair_noise_u64(s, d, 0, 0);
        ShPairEvalResult pr = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], 0, 2, 2, 3, 2, 0, noise);
        cr.bin_offered[bin] += pr.ledger.units_offered;
        cr.bin_licensed[bin] += pr.ledger.units_licensed;
        cr.bin_sublicensed[bin] += pr.ledger.units_sublicensed;
        cr.bin_rejected[bin] += pr.ledger.units_rejected;
        cr.bin_lost[bin] += pr.ledger.units_lost;
        cr.bin_queued[bin] += pr.ledger.units_queued;
    }

    bool ok = true;
    for (int b = 0; b < SH_CONTRACT_BINS; ++b) {
        int64_t rhs = cr.bin_licensed[b] + cr.bin_sublicensed[b] +
                      cr.bin_rejected[b] + cr.bin_lost[b] + cr.bin_queued[b];
        if (rhs != cr.bin_offered[b] || cr.bin_offered[b] <= 0) {
            ok = false;
            break;
        }
    }
    cr.all_bins_balanced = ok;
    return cr;
}

bool sh_verify_contract_report(const ShContractReport *cr) {
    if (!cr->all_bins_balanced) return false;
    for (int c = 0; c < SH_NUM_CONTRACTS; ++c) {
        if (!isfinite(cr->contract_lic_ratio[c]) || cr->contract_lic_ratio[c] < 0.0 ||
            cr->contract_lic_ratio[c] > 1.0) {
            return false;
        }
        if (!isfinite(cr->contract_sublic_ratio[c]) || cr->contract_sublic_ratio[c] < 0.0 ||
            cr->contract_sublic_ratio[c] > 1.0) {
            return false;
        }
        if (!isfinite(cr->contract_dispute_idx[c]) || cr->contract_dispute_idx[c] < 0.0 ||
            cr->contract_dispute_idx[c] > 1.0) {
            return false;
        }
    }
    return true;
}

bool sh_write_contract_report_json(const char *out_dir, const ShContractReport *cr) {
    char path[512];
    snprintf(path, sizeof(path), "%s/contracts_report.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"all_bins_balanced\": %s,\n", cr->all_bins_balanced ? "true" : "false");
    fprintf(fp, "  \"step_bins\": %d,\n", SH_CONTRACT_BINS);
    fprintf(fp, "  \"steps_per_bin\": %d,\n", SH_STEPS_PER_BIN);
    fprintf(fp, "  \"contracts\": [\n");
    for (int c = 0; c < SH_NUM_CONTRACTS; ++c) {
        fprintf(fp,
                "    {\"name\": \"%s\", \"licensed_ratio\": %.6f, "
                "\"sublicense_ratio\": %.6f, \"dispute_idx\": %.6f}%s\n",
                k_contracts[c].name, cr->contract_lic_ratio[c],
                cr->contract_sublic_ratio[c], cr->contract_dispute_idx[c],
                (c == SH_NUM_CONTRACTS - 1) ? "" : ",");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return true;
}
