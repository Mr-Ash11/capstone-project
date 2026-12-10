#include "backend/core/accounts/permissions.h"
/*
 * MODULE: RECORD SALE IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Parses 1-20 distinct product lines ("ID:QTY,ID:QTY"), verifies active status,
 * available stock, and MAX_ORDER_TOTAL in C, then executes transactional RPCs.
 */
#include "backend/core/sales/record_sale.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/json.h"
#include "backend/database/repository.h"

#define INVALID_ITEMS_MSG "Use 1-20 distinct active products with positive quantities within current stock."

static const Product *find_active_in_list(const ProductList *list, const char *id, int *idx_out)
{
    for (int i = 0; i < list->count; ++i) {
        if (list->items[i].active && c_strcmp(list->items[i].id, id) == 0) {
            if (idx_out) *idx_out = i;
            return &list->items[i];
        }
    }
    return NULL;
}

static ProductList g_sale_catalog;

Result sale_create_draft(const AuthSession *actor, const char *items_spec,
                         char *order_id_out, size_t order_id_cap,
                         int64_t *total_cents_out, ExecutionTrace *trace)
{
    char work[1025];
    char items_json[4096];
    int seen[MAX_SALE_LINES];
    int lines = 0;
    int64_t total = 0;
    int64_t now = platform_now_unix();
    JsonWriter jw;
    DbRpcOutcome rpc;

    trace_set_meta(trace, "sales/record_sale.c", "sale_create_draft()",
                   "repo_order_create_draft()", "orders, order_items, products");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int role_ok = account_has_permission(actor, PERM_RECORD_SALE);
    trace_add_validation(trace, "Sales permission", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Sales permission required.");
        return result_fail_code(403, "Sales permission required.");
    }

    if (!items_spec || !items_spec[0] || c_strlen(items_spec) >= sizeof work) {
        trace_add_validation(trace, "Items Spec", 0);
        trace_finish(trace, 0, "Empty or oversized order line spec.");
        return result_fail("Add 1-20 distinct products to your order.");
    }

    if (!repo_product_list_active(&g_sale_catalog)) {
        trace_finish(trace, 0, "Could not fetch active products.");
        return result_fail_code(503, "Database connection failed.");
    }

    c_strcpy(work, sizeof work, items_spec);
    jw_init(&jw, items_json, sizeof items_json);
    jw_arr_begin(&jw);

    char *entry = work;
    while (*entry) {
        char *comma = (char *)c_strchr(entry, ',');
        char *colon = NULL;
        int64_t quantity = 0;
        int prod_idx = -1;

        if (comma) *comma = 0;
        colon = (char *)c_strchr(entry, ':');
        if (!colon || lines == MAX_SALE_LINES) {
            trace_add_validation(trace, "Line Format / Limit", 0);
            trace_finish(trace, 0, "Invalid item line syntax or >20 items.");
            return result_fail(INVALID_ITEMS_MSG);
        }
        *colon++ = 0;

        const Product *prod = find_active_in_list(&g_sale_catalog, entry, &prod_idx);
        if (!prod || !validate_integer(colon, MAX_QUANTITY, &quantity) || quantity < 1) {
            trace_add_validation(trace, "Product / Quantity", 0);
            trace_finish(trace, 0, "Inactive/missing product or invalid quantity.");
            return result_fail(INVALID_ITEMS_MSG);
        }
        for (int i = 0; i < lines; ++i) {
            if (seen[i] == prod_idx) {
                trace_add_validation(trace, "Distinct Products", 0);
                trace_finish(trace, 0, "Duplicate product in order.");
                return result_fail(INVALID_ITEMS_MSG);
            }
        }
        if (quantity > prod->quantity ||
            (prod->price_cents > 0 && quantity > MAX_ORDER_TOTAL / prod->price_cents) ||
            total > MAX_ORDER_TOTAL - quantity * prod->price_cents) {
            trace_add_validation(trace, "Available Stock / Total", 0);
            trace_finish(trace, 0, "Insufficient stock or total overflow.");
            return result_fail(INVALID_ITEMS_MSG);
        }

        seen[lines++] = prod_idx;
        total += quantity * prod->price_cents;

        jw_obj_begin(&jw);
        jw_kv_str(&jw, "product_id", prod->id);
        jw_kv_i64(&jw, "quantity", quantity);
        jw_obj_end(&jw);

        if (!comma) break;
        entry = comma + 1;
        if (!*entry) {
            trace_add_validation(trace, "Trailing Comma", 0);
            trace_finish(trace, 0, "Trailing comma in item list.");
            return result_fail(INVALID_ITEMS_MSG);
        }
    }
    jw_arr_end(&jw);

    trace_add_validation(trace, "Order Items & Stock", 1);

    if (!repo_order_create_draft(actor->user_id, items_json, now, &rpc)) {
        trace_finish(trace, 0, "Database RPC failed.");
        return result_fail_code(503, "Could not save the order.");
    }
    if (!rpc.ok) {
        trace_finish(trace, 0, rpc.error);
        return result_fail(rpc.error[0] ? rpc.error : INVALID_ITEMS_MSG);
    }

    if (order_id_out && order_id_cap > 0) c_strcpy(order_id_out, order_id_cap, rpc.id);
    if (total_cents_out) *total_cents_out = rpc.number_val;

    trace_finish(trace, 1, "1 draft order and order items inserted.");
    return result_created("Draft order created. Complete it to deduct stock.");
}

Result sale_complete(const AuthSession *actor, const char *order_id, ExecutionTrace *trace)
{
    int64_t now = platform_now_unix();
    DbRpcOutcome rpc;

    trace_set_meta(trace, "sales/record_sale.c", "sale_complete()",
                   "repo_order_complete()", "orders, order_items, products, stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int role_ok = account_has_permission(actor, PERM_RECORD_SALE);
    trace_add_validation(trace, "Sales permission", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Manager blocked from completing sales.");
        return result_fail_code(403, "Sales permission required.");
    }
    if (!order_id || !order_id[0]) {
        trace_finish(trace, 0, "Missing order ID.");
        return result_fail("Order not found.");
    }

    if (!repo_order_complete(order_id, actor->user_id, actor->role, now, &rpc)) {
        trace_finish(trace, 0, "Database RPC failed.");
        return result_fail_code(503, "Could not save the order.");
    }
    if (!rpc.ok) {
        int code = c_strstr(rpc.error, "Permission") ? 403
                 : c_strstr(rpc.error, "not found") ? 404 : 409;
        trace_finish(trace, 0, rpc.error);
        return result_fail_code(code, rpc.error[0] ? rpc.error : "Could not complete sale.");
    }

    trace_finish(trace, 1, "Order completed; product quantities deducted and sale movements recorded.");
    return result_ok("Sale completed. Stock and transaction history updated.");
}

Result sale_cancel(const AuthSession *actor, const char *order_id, ExecutionTrace *trace)
{
    DbRpcOutcome rpc;

    trace_set_meta(trace, "sales/record_sale.c", "sale_cancel()",
                   "repo_order_cancel()", "orders");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int role_ok = account_has_permission(actor, PERM_RECORD_SALE);
    trace_add_validation(trace, "Sales permission", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Manager blocked from cancelling sales.");
        return result_fail_code(403, "Sales permission required.");
    }
    if (!order_id || !order_id[0]) {
        trace_finish(trace, 0, "Missing order ID.");
        return result_fail("Order not found.");
    }

    if (!repo_order_cancel(order_id, actor->user_id, actor->role, &rpc)) {
        trace_finish(trace, 0, "Database RPC failed.");
        return result_fail_code(503, "Could not cancel order.");
    }
    if (!rpc.ok) {
        int code = c_strstr(rpc.error, "Permission") ? 403
                 : c_strstr(rpc.error, "not found") ? 404 : 409;
        trace_finish(trace, 0, rpc.error);
        return result_fail_code(code, rpc.error[0] ? rpc.error : "Could not cancel order.");
    }

    trace_finish(trace, 1, "Draft order marked cancelled; stock unchanged.");
    return result_ok("Draft order cancelled. Stock was not changed.");
}
