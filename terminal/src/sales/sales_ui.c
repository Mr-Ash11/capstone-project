#include "terminal/src/sales/sales_ui.h"
#include "terminal/src/products/products_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/sales/record_sale.h"
#include <stdio.h>
#include <string.h>
#include "backend/core/accounts/permissions.h"

void terminal_record_sale_screen(const AuthSession *actor, int dev_trace)
{
    char items[1025], order_id[24];
    int64_t total_cents = 0;
    ExecutionTrace trace;

    if (!account_has_permission(actor, PERM_RECORD_SALE)) {
        puts("Sales permission required.");
        return;
    }

    terminal_view_products_screen(actor, 0);
    puts("\n--- RECORD SALE ---");
    puts("Enter one or more product lines as PRODUCT_ID:QTY,PRODUCT_ID:QTY (max 20).");
    if (!ask_line("Items: ", items, sizeof items)) return;

    trace_init(&trace, dev_trace, "TERMINAL sale_create_draft");
    Result r = sale_create_draft(actor, items, order_id, sizeof order_id, &total_cents, &trace);
    puts(r.message);
    demo_record_trace(&trace);
    if (!r.ok) return;

    printf("Draft order: %s | Total: BDT %lld.%02lld\n", order_id,
           (long long)(total_cents / 100), (long long)(total_cents % 100));

    int action = ask_number("1) Complete sale  2) Cancel draft: ", 1, 2);
    if (action == 1) {
        trace_init(&trace, dev_trace, "TERMINAL sale_complete");
        r = sale_complete(actor, order_id, &trace);
    } else {
        trace_init(&trace, dev_trace, "TERMINAL sale_cancel");
        r = sale_cancel(actor, order_id, &trace);
    }
    puts(r.message);
    demo_record_trace(&trace);
}
