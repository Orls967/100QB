#ifndef DAY011E_ENTITIES_TABLE_680_H
#define DAY011E_ENTITIES_TABLE_680_H

#include "config.h"

typedef struct {
    int ent_idx;
    const char *entity_id;
    int eco_id;
    int role_idx;
    const char *local_jobdesk;
} EntityCatalogEntry;

extern const EntityCatalogEntry ENTITIES_CATALOG_680[NUM_ENTITIES];

int audit_entities_catalog_680(void);

#endif
