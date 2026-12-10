#include "terminal/src/inventory/adjustment_requests_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/accounts/permissions.h"
#include "backend/core/inventory/adjustment_requests.h"
#include <stdio.h>
#include <string.h>

static StockAdjustmentRequestList requests;

void terminal_adjustment_requests_screen(const AuthSession *actor, int dev_trace)
{
    ExecutionTrace trace;
    char action[16], id[68], quantity[32], note[204];
    trace_init(&trace, dev_trace, "TERMINAL adjustment requests");
    Result result = stock_request_list(actor, &requests, &trace);
    puts(result.message);
    demo_record_trace(&trace);
    if (!result.ok) return;
    puts("ID | Product | System count | Counted | Requester | Status | Reason");
    for (int i = 0; i < requests.count; ++i) {
        const StockAdjustmentRequest *row = &requests.items[i];
        printf("%lld | %s | %lld | %lld | %s | %s | %s\n", (long long)row->id,
               row->product_id, (long long)row->expected_quantity, (long long)row->counted_quantity,
               row->requested_by, row->status, row->note);
    }
    const int can_review = account_has_permission(actor, PERM_ADJUST_STOCK);
    if (!ask_line(can_review ? "Action (submit/approve/reject/back): " : "Action (submit/back): ",
                  action, sizeof action) || strcmp(action, "back") == 0) return;
    trace_init(&trace, dev_trace, "TERMINAL adjustment request action");
    if (strcmp(action, "submit") == 0) {
        if (!ask_line("Product ID: ", id, sizeof id) ||
            !ask_line("Counted quantity: ", quantity, sizeof quantity) ||
            !ask_line("Reason: ", note, sizeof note)) return;
        result = stock_request_create(actor, id, quantity, note, &trace);
    } else if (can_review && (strcmp(action, "approve") == 0 || strcmp(action, "reject") == 0)) {
        if (!ask_line("Request ID: ", id, sizeof id)) return;
        result = stock_request_review(actor, id, action, &trace);
    } else {
        puts("Unknown action.");
        return;
    }
    puts(result.message);
    demo_record_trace(&trace);
}
