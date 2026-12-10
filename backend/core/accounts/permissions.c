#include "backend/core/accounts/permissions.h"
#include "backend/core/common/core_libc.h"

unsigned account_grantable_permissions(const char *role)
{
    if (!role) return 0;
    if (c_strcmp(role, "manager") == 0) return PERM_PRODUCT_WRITE | PERM_ADJUST_STOCK;
    if (c_strcmp(role, "staff") == 0) return PERM_RECEIVE_STOCK;
    return 0;
}

unsigned account_permissions(const AuthSession *actor)
{
    unsigned defaults;
    if (!actor || !actor->user_id[0]) return 0;
    if (c_strcmp(actor->role, "admin") == 0) {
        defaults = PERM_PRODUCT_WRITE | PERM_RECEIVE_STOCK | PERM_ADJUST_STOCK |
                   PERM_DELETE_PRODUCT | PERM_RECORD_SALE | PERM_VIEW_REPORTS |
                   PERM_MANAGE_ACCOUNTS | PERM_EDIT_MOVEMENT_NOTE;
    } else if (c_strcmp(actor->role, "manager") == 0) {
        defaults = PERM_RECEIVE_STOCK | PERM_RECORD_SALE | PERM_VIEW_REPORTS |
                   PERM_EDIT_MOVEMENT_NOTE;
    } else if (c_strcmp(actor->role, "staff") == 0) {
        defaults = PERM_RECORD_SALE;
    } else {
        return 0;
    }
    return defaults | (actor->permission_grants & account_grantable_permissions(actor->role));
}

int account_has_permission(const AuthSession *actor, AccountPermission permission)
{
    return (account_permissions(actor) & (unsigned)permission) != 0;
}
