/*
 * MODULE: DELETE PRODUCT IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Enforces Admin/Manager RBAC in C and invokes atomic PostgreSQL RPC
 * to verify zero stock + no draft order usage before soft deletion.
 */
#include "backend/core/products/delete_product.h"
#include "backend/database/repository.h"

Result product_delete(const AuthSession *actor, const char *id, ExecutionTrace *trace)
{
    DbRpcOutcome rpc;
    int64_t now = platform_now_unix();

    trace_set_meta(trace, "products/delete_product.c", "product_delete()",
                   "repo_product_delete()", "products, orders, order_items");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int role_ok = (c_strcmp(actor->role, "admin") == 0 || c_strcmp(actor->role, "manager") == 0);
    trace_add_validation(trace, "Role (Admin/Manager)", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Staff blocked from deleting products.");
        return result_fail_code(403, "Only Admin or Manager can delete products or make stock adjustments.");
    }

    if (!id || !id[0]) {
        trace_finish(trace, 0, "Missing product ID.");
        return result_fail("Product not found.");
    }

    if (!repo_product_delete(id, now, &rpc)) {
        trace_finish(trace, 0, "Database RPC failed.");
        return result_fail_code(503, "Could not save inventory. Check values and available storage.");
    }
    if (!rpc.ok) {
        int code = c_strstr(rpc.error, "not found") ? 404 : 409;
        trace_finish(trace, 0, rpc.error);
        return result_fail_code(code, rpc.error[0] ? rpc.error : "Product could not be deleted.");
    }

    trace_finish(trace, 1, "1 product marked inactive (soft deleted).");
    return result_ok("Inventory saved.");
}
