#ifndef DAY011E_ROLES_CATALOG_H
#define DAY011E_ROLES_CATALOG_H

#include "config.h"
#include <stdint.h>

typedef struct {
    int role_idx;
    const char *role_id;
    int family_idx;
    const char *family_id;
    const char *family_name;
    const char *role_name;
    const char *jobdesk;
    const char *allowed_actions;
    int32_t cap_tier;
    int32_t auth_level;
    int32_t supply_bp;
    int32_t demand_bp;
    int32_t assay_bp;
} RoleSpec;

extern const RoleSpec ROLES_220[NUM_ROLES];

void build_role_compat_matrix(int32_t mat[NUM_ROLES][NUM_ROLES]);
int audit_roles_220(void);

#endif
