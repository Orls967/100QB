#ifndef SHAKKEI_TERRITORY_MATRIX_H
#define SHAKKEI_TERRITORY_MATRIX_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SH_NUM_TERRITORIES 8

typedef struct {
    int64_t offered[SH_NUM_TERRITORIES][SH_NUM_TERRITORIES];
    int64_t licensed[SH_NUM_TERRITORIES][SH_NUM_TERRITORIES];
    int64_t ter_rejected[SH_NUM_TERRITORIES][SH_NUM_TERRITORIES];
    double intra_licensed_ratio;
    double cross_licensed_ratio;
    double cross_ter_reject_ratio;
    double pol5_unlock_gain;
    bool matrix_invariants_ok;
} ShTerritoryMatrixReport;

ShTerritoryMatrixReport sh_build_territory_matrix(const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_territory_matrix_invariants(const ShTerritoryMatrixReport *tm);
bool sh_write_territory_matrix_json(const char *out_dir, const ShTerritoryMatrixReport *tm);

#endif
