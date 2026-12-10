/*
 * MODULE: STOCK HISTORY IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Queries stock_movements filtered by user ownership (for staff) and
 * optional movement type or product ID filter.
 */
#include "backend/core/stock_history/stock_history.h"
#include "backend/database/repository.h"

static MovementList g_raw_moves;

Result stock_history_get(const AuthSession *actor, const char *type_filter,
                         const char *product_filter, MovementList *out_list,
                         ExecutionTrace *trace)
{
    char msg[128];

    trace_set_meta(trace, "stock_history/stock_history.c", "stock_history_get()",
                   "repo_movement_list()", "stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int is_staff = (c_strcmp(actor->role, "staff") == 0);
    const char *uid = is_staff ? actor->user_id : "";

    if (!repo_movement_list(uid, &g_raw_moves)) {
        trace_finish(trace, 0, "Database query failed.");
        return result_fail_code(503, "Database connection failed.");
    }

    out_list->count = 0;
    for (int i = 0; i < g_raw_moves.count; ++i) {
        const Movement *m = &g_raw_moves.items[i];
        if (type_filter && type_filter[0] && c_strcmp(m->type, type_filter) != 0) continue;
        if (product_filter && product_filter[0] && c_strcmp(m->product_id, product_filter) != 0) continue;
        if (out_list->count < MAX_LIST_MOVES) {
            out_list->items[out_list->count++] = *m;
        }
    }

    c_snprintf(msg, sizeof msg, "%d movement record(s) returned.", out_list->count);
    trace_finish(trace, 1, msg);
    return result_ok("Stock history loaded.");
}
