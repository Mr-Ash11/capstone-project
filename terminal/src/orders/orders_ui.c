#include "terminal/src/orders/orders_ui.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/orders/view_orders.h"
#include <stdio.h>
#include <string.h>

static OrderList     g_term_orders;
static OrderItemList g_term_order_items;

void terminal_view_orders_screen(const AuthSession *actor, int dev_trace)
{
    ExecutionTrace trace;
    trace_init(&trace, dev_trace, "TERMINAL view_orders");
    Result r = order_get_all(actor, &g_term_orders, &g_term_order_items, &trace);
    if (!r.ok) {
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    puts("\nOrder ID | Status | User | Total BDT");
    puts("----------------------------------------------------");
    if (g_term_orders.count == 0) puts("(No visible orders)");
    for (int i = 0; i < g_term_orders.count; ++i) {
        const Order *o = &g_term_orders.items[i];
        printf("%s | %s | %s | %lld.%02lld\n", o->id, o->status, o->user_id,
               (long long)(o->total_cents / 100), (long long)(o->total_cents % 100));
        for (int k = 0; k < g_term_order_items.count; ++k) {
            const OrderItem *it = &g_term_order_items.items[k];
            if (strcmp(it->order_id, o->id) == 0) {
                printf("   -> %s (%s) x%lld @ %lld.%02lld\n",
                       it->product_id, it->product_name, (long long)it->quantity,
                       (long long)(it->price_cents / 100), (long long)(it->price_cents % 100));
            }
        }
    }
    demo_record_trace(&trace);
}
