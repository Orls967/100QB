#include "stages.h"
#include "registry.h"
#include "rng.h"

#include <stdio.h>

static const char *TR_STAGE_GROUPS[8] = {
    "A_FondasiRegistry",
    "B_StokKarbonKelayakan",
    "C_Proses30Ekosistem",
    "D_InteraksiAllPairs",
    "E_KebijakanGrid97200",
    "F_CRNSensitivitas",
    "G_VisualisasiAudit",
    "H_BenchmarkLaporan"
};

uint32_t tr_run_all_stages(const char *out_dir, uint64_t seed_anchor) {
    char path[512];
    snprintf(path, sizeof(path), "%s/stages/stages_summary.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0U;

    fprintf(fp, "stage_id,group,digest_fnv1a\n");
    uint32_t done = 0U;
    for (uint32_t s = 1U; s <= TR_NUM_STAGES; ++s) {
        uint8_t grp = (uint8_t)(((s - 1U) * 8U) / TR_NUM_STAGES);
        uint64_t d = tr_derive_seed(seed_anchor, (uint64_t)s, (uint64_t)grp);
        fprintf(fp, "S%03u,%s,%016llx\n", (unsigned)s, TR_STAGE_GROUPS[grp], (unsigned long long)d);
        done++;
    }
    fclose(fp);
    return done;
}
