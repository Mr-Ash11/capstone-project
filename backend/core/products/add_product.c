#include "backend/core/accounts/permissions.h"
/*
 * MODULE: ADD PRODUCT IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Validates product ID, name, category, price in cents, initial quantity,
 * and overflow limits, then persists via atomic PostgreSQL RPC.
 */
#include "backend/core/products/add_product.h"
#include "backend/core/validation/validate.h"
#include "backend/database/repository.h"

Result product_add(const AuthSession *actor, const char *id, const char *name,
                   const char *category, const char *price_text, const char *quantity_text,
                   Product *created_out, ExecutionTrace *trace)
{
    int64_t price = 0, quantity = 0;
    int64_t now = platform_now_unix();
    const char *qty_src = (quantity_text && quantity_text[0]) ? quantity_text : "0";
    DbRpcOutcome rpc;

    trace_set_meta(trace, "products/add_product.c", "product_add()",
                   "repo_product_create()", "products, stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Unauthorized request.");
        return result_fail_code(401, "Authentication required.");
    }
    if (!account_has_permission(actor, PERM_PRODUCT_WRITE)) {
        trace_finish(trace, 0, "Product editing permission required.");
        return result_fail_code(403, "Product editing permission required.");
    }

    int ok_id    = validate_product_id(id);
    int ok_name  = validate_label(name, 80);
    int ok_cat   = validate_label(category, 60);
    int ok_price = validate_money(price_text, &price);
    int ok_qty   = validate_integer(qty_src, MAX_QUANTITY, &quantity);
    int ok_val   = ok_price && ok_qty && (price == 0 || quantity <= MAX_PRODUCT_VALUE / price);

    trace_add_validation(trace, "Product ID", ok_id);
    trace_add_validation(trace, "Name", ok_name);
    trace_add_validation(trace, "Category", ok_cat);
    trace_add_validation(trace, "Price", ok_price);
    trace_add_validation(trace, "Quantity", ok_qty && ok_val);

    if (!ok_id || !ok_name || !ok_cat || !ok_price || !ok_qty || !ok_val) {
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Check the unique product ID, name, category, price and quantity. Use stock receipt/adjustment for quantity changes.");
    }

    if (!repo_product_create(id, name, category, price, quantity, actor->user_id, now, &rpc)) {
        trace_finish(trace, 0, "Database connection or RPC error.");
        return result_fail_code(503, "Could not save inventory. Check values and available storage.");
    }
    if (!rpc.ok) {
        trace_finish(trace, 0, rpc.error[0] ? rpc.error : "Duplicate product ID.");
        return result_fail_code(409, "Check the unique product ID, name, category, price and quantity. Use stock receipt/adjustment for quantity changes.");
    }

    if (created_out) {
        c_memset(created_out, 0, sizeof *created_out);
        c_strcpy(created_out->id, sizeof created_out->id, id);
        c_strcpy(created_out->name, sizeof created_out->name, name);
        c_strcpy(created_out->category, sizeof created_out->category, category);
        created_out->quantity = quantity;
        created_out->price_cents = price;
        created_out->active = 1;
        created_out->created_at = now;
        created_out->updated_at = now;
    }

    trace_finish(trace, 1,
                 quantity > 0 ? "1 product inserted; 1 initial stock movement recorded."
                              : "1 product inserted.");
    return result_created("Inventory saved.");
}
