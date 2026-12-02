#include "territory_matrix.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

ShTerritoryMatrixReport sh_build_territory_matrix(const ShRegistry *reg, const ShPairTable *pt) {
    ShTerritoryMatrixReport tm;
    memset(&tm, 0, sizeof(tm));

    int64_t intra_off = 0, intra_lic = 0;
    int64_t cross_off = 0, cross_lic = 0, cross_trej = 0;
    int64_t cross_lic_p5 = 0;

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint8_t ts = reg->entities[s].territory_id % SH_NUM_TERRITORIES;
        uint8_t td = reg->entities[d].territory_id % SH_NUM_TERRITORIES;
        uint64_t noise = sh_pair_noise_u64(s, d, 0, 0);

        ShPairEvalResult pr0 = sh_evaluate_license_transfer(
            &reg->entities[s], &reg->entities[d], 0, 4, 2, 3, 2, 0, noise);
        tm.offered[ts][td] += pr0.ledger.units_offered;
        tm.licensed[ts][td] += pr0.ledger.units_licensed;
        tm.ter_rejected[ts][td] += pr0.territory_rejected;

        if (ts == td) {
            intra_off += pr0.ledger.units_offered;
            intra_lic += pr0.ledger.units_licensed;
        } else {
            cross_off += pr0.ledger.units_offered;
            cross_lic += pr0.ledger.units_licensed;
            cross_trej += pr0.territory_rejected;
            if ((k & 3U) == 0U) {
                ShPairEvalResult pr5 = sh_evaluate_license_transfer(
                    &reg->entities[s], &reg->entities[d], 0, 4, 2, 3, 2, 5, noise);
                cross_lic_p5 += pr5.ledger.units_licensed;
            }
        }
    }

    tm.intra_licensed_ratio = (intra_off > 0) ? ((double)intra_lic / (double)intra_off) : 0.0;
    tm.cross_licensed_ratio = (cross_off > 0) ? ((double)cross_lic / (double)cross_off) : 0.0;
    tm.cross_ter_reject_ratio = (cross_off > 0) ? ((double)cross_trej / (double)cross_off) : 0.0;
    double p5_ratio = (cross_off > 0) ? ((double)(cross_lic_p5 * 4LL) / (double)cross_off) : 0.0;
    tm.pol5_unlock_gain = p5_ratio - tm.cross_licensed_ratio;

    bool ok = true;
    for (int i = 0; i < SH_NUM_TERRITORIES; ++i) {
        for (int j = 0; j < SH_NUM_TERRITORIES; ++j) {
            if (tm.offered[i][j] < 0 || tm.licensed[i][j] < 0 || tm.ter_rejected[i][j] < 0 ||
                tm.licensed[i][j] > tm.offered[i][j]) {
                ok = false;
                break;
            }
        }
    }
    tm.matrix_invariants_ok = ok && isfinite(tm.intra_licensed_ratio) &&
                              isfinite(tm.cross_licensed_ratio) &&
                              isfinite(tm.cross_ter_reject_ratio);
    return tm;
}

bool sh_verify_territory_matrix_invariants(const ShTerritoryMatrixReport *tm) {
    if (!tm->matrix_invariants_ok) return false;
    if (tm->intra_licensed_ratio < 0.0 || tm->intra_licensed_ratio > 1.0) return false;
    if (tm->cross_licensed_ratio < 0.0 || tm->cross_licensed_ratio > 1.0) return false;
    if (tm->cross_ter_reject_ratio < 0.0 || tm->cross_ter_reject_ratio > 1.0) return false;
    return isfinite(tm->pol5_unlock_gain);
}

bool sh_write_territory_matrix_json(const char *out_dir, const ShTerritoryMatrixReport *tm) {
    char path[512];
    snprintf(path, sizeof(path), "%s/territory_matrix.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"intra_licensed_ratio\": %.6f,\n", tm->intra_licensed_ratio);
    fprintf(fp, "  \"cross_licensed_ratio\": %.6f,\n", tm->cross_licensed_ratio);
    fprintf(fp, "  \"cross_ter_reject_ratio\": %.6f,\n", tm->cross_ter_reject_ratio);
    fprintf(fp, "  \"pol5_unlock_gain\": %.6f,\n", tm->pol5_unlock_gain);
    fprintf(fp, "  \"diag_offered\": [");
    for (int i = 0; i < SH_NUM_TERRITORIES; ++i) {
        fprintf(fp, "%lld%s", (long long)tm->offered[i][i], (i == SH_NUM_TERRITORIES - 1) ? "" : ", ");
    }
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return true;
}
