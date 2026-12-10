/*
 * MODULE: ADJUST STOCK IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Enforces Admin/Manager RBAC in C, validates counted stock quantity & note,
 * and invokes atomic PostgreSQL adjustment RPC.
 */
#include "backend/core/inventory/adjust_stock.h"
#include "backend/core/validation/validate.h"
#include "backend/database/repository.h"

Result inventory_adjust_stock(const AuthSession *actor, const char *product_id,
                              const char *quantity_text, const char *note,
                              int64_t *after_qty_out, ExecutionTrace *trace)
{
    int64_t amount = 0;
    int64_t now = platform_now_unix();
    DbRpcOutcome rpc;
    const char *final_note = (note && note[0]) ? note : "Stock count correction";

    trace_set_meta(trace, "inventory/adjust_stock.c", "inventory_adjust_stock()",
                   "repo_stock_adjust()", "products, stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int role_ok = (c_strcmp(actor->role, "admin") == 0 || c_strcmp(actor->role, "manager") == 0);
    trace_add_validation(trace, "Role (Admin/Manager)", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Staff blocked from manual stock adjustment.");
        return result_fail_code(403, "Only Admin or Manager can delete products or make stock adjustments.");
    }

    int ok_id   = validate_product_id(product_id);
    int ok_qty  = validate_integer(quantity_text, MAX_QUANTITY, &amount);
    int ok_note = (!note || !note[0]) || validate_label(note, 200);

    trace_add_validation(trace, "Product ID", ok_id);
    trace_add_validation(trace, "Counted Quantity", ok_qty);
    trace_add_validation(trace, "Note", ok_note);

    if (!ok_id || !ok_qty || !ok_note) {
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Check the unique product ID, name, category, price and quantity. Use stock receipt/adjustment for quantity changes.");
    }

    if (!repo_stock_adjust(product_id, amount, actor->user_id, final_note, now, &rpc)) {
        trace_finish(trace, 0, "Database RPC failed.");
        return result_fail_code(503, "Could not save inventory. Check values and available storage.");
    }
    if (!rpc.ok) {
        int code = c_strstr(rpc.error, "not found") ? 404 : 400;
        trace_finish(trace, 0, rpc.error);
        return result_fail_code(code, rpc.error[0] ? rpc.error : "Could not adjust stock.");
    }

    if (after_qty_out) *after_qty_out = rpc.number_val;
    trace_finish(trace, 1,
                 rpc.extra_val != 0 ? "Product quantity updated; 1 adjustment movement recorded."
                                    : "Quantity unchanged; no movement needed.");
    return result_ok("Inventory saved.");
}
