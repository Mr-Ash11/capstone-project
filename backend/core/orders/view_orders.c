/*
 * MODULE: VIEW ORDERS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Loads orders and filters strictly by actor ownership when actor role is 'staff'.
 */
#include "backend/core/orders/view_orders.h"
#include "backend/database/repository.h"

static OrderItemList g_all_order_items;

Result order_get_all(const AuthSession *actor, OrderList *orders_out,
                     OrderItemList *items_out, ExecutionTrace *trace)
{
    char msg[128];
    trace_set_meta(trace, "orders/view_orders.c", "order_get_all()",
                   "repo_order_list()", "orders, order_items");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int is_staff = (c_strcmp(actor->role, "staff") == 0);
    const char *filter_uid = is_staff ? actor->user_id : "";

    if (!repo_order_list(filter_uid, orders_out)) {
        trace_finish(trace, 0, "Database query failed.");
        return result_fail_code(503, "Database connection failed.");
    }

    if (items_out) {
        if (!repo_order_items_list("", &g_all_order_items)) {
            trace_finish(trace, 0, "Could not fetch order items.");
            return result_fail_code(503, "Database connection failed.");
        }
        items_out->count = 0;
        for (int i = 0; i < g_all_order_items.count; ++i) {
            int visible = 0;
            for (int o = 0; o < orders_out->count; ++o) {
                if (c_strcmp(orders_out->items[o].id, g_all_order_items.items[i].order_id) == 0) {
                    visible = 1;
                    break;
                }
            }
            if (visible && items_out->count < MAX_LIST_ITEMS) {
                items_out->items[items_out->count++] = g_all_order_items.items[i];
            }
        }
    }

    c_snprintf(msg, sizeof msg, "%d visible order(s) returned.", orders_out->count);
    trace_finish(trace, 1, msg);
    return result_ok("Orders loaded.");
}
