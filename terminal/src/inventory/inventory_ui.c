#include "terminal/src/inventory/inventory_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/inventory/receive_stock.h"
#include "backend/core/inventory/adjust_stock.h"
#include <stdio.h>

void terminal_receive_stock_screen(const AuthSession *actor, int dev_trace)
{
    char id[68], qty[32], note[204];
    int64_t after_qty = 0;
    ExecutionTrace trace;

    puts("\n--- RECEIVE STOCK ---");
    if (!ask_line("Product ID: ", id, sizeof id) ||
        !ask_line("Quantity received: ", qty, sizeof qty) ||
        !ask_optional("Note (optional): ", note, sizeof note)) {
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL receive_stock");
    Result r = inventory_receive_stock(actor, id, qty, note, &after_qty, &trace);
    puts(r.message);
    if (r.ok) printf("Updated stock quantity: %lld\n", (long long)after_qty);
    demo_record_trace(&trace);
}

void terminal_adjust_stock_screen(const AuthSession *actor, int dev_trace)
{
    char id[68], qty[32], note[204];
    int64_t after_qty = 0;
    ExecutionTrace trace;

    puts("\n--- ADJUST STOCK COUNT ---");
    if (!ask_line("Product ID: ", id, sizeof id) ||
        !ask_line("New counted quantity: ", qty, sizeof qty) ||
        !ask_optional("Reason/Note (optional): ", note, sizeof note)) {
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL adjust_stock");
    Result r = inventory_adjust_stock(actor, id, qty, note, &after_qty, &trace);
    puts(r.message);
    if (r.ok) printf("Adjusted stock quantity: %lld\n", (long long)after_qty);
    demo_record_trace(&trace);
}
