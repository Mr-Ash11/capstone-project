#ifndef BACKEND_ACCOUNTS_PERMISSIONS_H
#define BACKEND_ACCOUNTS_PERMISSIONS_H

#include "backend/core/common/types.h"

typedef enum {
    PERM_PRODUCT_WRITE = 1u,
    PERM_RECEIVE_STOCK = 2u,
    PERM_ADJUST_STOCK = 4u,
    PERM_DELETE_PRODUCT = 8u,
    PERM_RECORD_SALE = 16u,
    PERM_VIEW_REPORTS = 32u,
    PERM_MANAGE_ACCOUNTS = 64u,
    PERM_EDIT_MOVEMENT_NOTE = 128u
} AccountPermission;

unsigned account_grantable_permissions(const char *role);
unsigned account_permissions(const AuthSession *actor);
int account_has_permission(const AuthSession *actor, AccountPermission permission);

#endif
