#ifndef DAY011E_STAGE_CATALOG_110_H
#define DAY011E_STAGE_CATALOG_110_H

#include "config.h"

typedef struct {
    const char *stage_id;
    const char *group_id;
    const char *name;
    const char *description;
} StageCatalogEntry;

extern const StageCatalogEntry STAGE_CATALOG_110[NUM_STAGES];

int audit_stage_catalog_110(void);

#endif
