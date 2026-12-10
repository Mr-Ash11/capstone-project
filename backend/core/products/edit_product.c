#include "backend/core/accounts/permissions.h"
/*
 * MODULE: EDIT PRODUCT IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Validates changed product attributes (empty string preserves old value),
 * enforces value overflow constraints, and updates PostgreSQL.
 */
#include "backend/core/products/edit_product.h"
#include "backend/core/validation/validate.h"
#include "backend/database/repository.h"

Result product_update(const AuthSession *actor, const char *id, const char *name,
                      const char *category, const char *price_text,
                      Product *updated_out, ExecutionTrace *trace)
{
    Product current;
    int found = 0;
    int64_t new_price = 0;
    int64_t now = platform_now_unix();

    trace_set_meta(trace, "products/edit_product.c", "product_update()",
                   "repo_product_update()", "products");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    if (!account_has_permission(actor, PERM_PRODUCT_WRITE)) {
        trace_finish(trace, 0, "Product editing permission required.");
        return result_fail_code(403, "Product editing permission required.");
    }

    if (!id || !id[0] || !repo_product_find_by_id(id, &current, &found)) {
        trace_finish(trace, 0, found ? "Invalid ID." : "Database lookup failed.");
        return found ? result_fail_code(404, "Product not found.")
                     : result_fail_code(503, "Database connection failed.");
    }
    if (!found || !current.active) {
        trace_finish(trace, 0, "Product not found or inactive.");
        return result_fail_code(404, "Product not found.");
    }

    int has_name  = name && name[0] != 0;
    int has_cat   = category && category[0] != 0;
    int has_price = price_text && price_text[0] != 0;

    int ok_name  = !has_name || validate_label(name, 80);
    int ok_cat   = !has_cat || validate_label(category, 60);
    int ok_price = !has_price || (validate_money(price_text, &new_price) &&
                                  (new_price == 0 || current.quantity <= MAX_PRODUCT_VALUE / new_price));

    trace_add_validation(trace, "Name", ok_name);
    trace_add_validation(trace, "Category", ok_cat);
    trace_add_validation(trace, "Price", ok_price);

    if (!ok_name || !ok_cat || !ok_price) {
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Check the unique product ID, name, category, price and quantity. Use stock receipt/adjustment for quantity changes.");
    }

    if (has_name)  c_strcpy(current.name, sizeof current.name, name);
    if (has_cat)   c_strcpy(current.category, sizeof current.category, category);
    if (has_price) current.price_cents = new_price;
    current.updated_at = now;

    if (!repo_product_update(current.id, current.name, current.category, current.price_cents, now)) {
        trace_finish(trace, 0, "Database update failed.");
        return result_fail_code(500, "Could not save inventory. Check values and available storage.");
    }

    if (updated_out) *updated_out = current;
    trace_finish(trace, 1, "1 product updated.");
    return result_ok("Inventory saved.");
}
