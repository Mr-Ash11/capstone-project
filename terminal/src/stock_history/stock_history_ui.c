#include "terminal/src/stock_history/stock_history_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/stock_history/stock_history.h"
#include "backend/core/stock_history/edit_movement_note.h"
#include <stdio.h>

static MovementList g_term_moves;

void terminal_stock_history_screen(const AuthSession *actor, int dev_trace)
{
    ExecutionTrace trace;
    trace_init(&trace, dev_trace, "TERMINAL stock_history");
    Result r = stock_history_get(actor, "", "", &g_term_moves, &trace);
    if (!r.ok) {
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    puts("\nMovement ID | Product | Type | Change | After | User | Note");
    puts("--------------------------------------------------------------------------");
    if (g_term_moves.count == 0) puts("(No visible stock movements)");
    for (int i = 0; i < g_term_moves.count; ++i) {
        const Movement *m = &g_term_moves.items[i];
        printf("%s | %s | %s | %+lld | %lld | %s | %s\n",
               m->id, m->product_id, m->type, (long long)m->delta,
               (long long)m->after_quantity, m->user_id, m->note);
    }
    demo_record_trace(&trace);
}

void terminal_edit_movement_note_screen(const AuthSession *actor, int dev_trace)
{
    char id[32], note[204];
    ExecutionTrace trace;

    puts("\n--- EDIT MOVEMENT NOTE ---");
    if (!ask_line("Movement ID: ", id, sizeof id) ||
        !ask_line("New note (1-200 chars): ", note, sizeof note)) {
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL edit_movement_note");
    Result r = movement_note_update(actor, id, note, &trace);
    puts(r.message);
    demo_record_trace(&trace);
}
