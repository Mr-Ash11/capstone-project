#include "backend/core/accounts/permissions.h"
/*
 * MODULE: EDIT MOVEMENT NOTE IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Enforces Admin/Manager permission, validates 1-200 char note,
 * verifies movement existence, and updates stock_movements.note.
 */
#include "backend/core/stock_history/edit_movement_note.h"
#include "backend/core/validation/validate.h"
#include "backend/database/repository.h"

Result movement_note_update(const AuthSession *actor, const char *movement_id,
                            const char *note, ExecutionTrace *trace)
{
    Movement m;
    int found = 0;

    trace_set_meta(trace, "stock_history/edit_movement_note.c", "movement_note_update()",
                   "repo_movement_update_note()", "stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int role_ok = account_has_permission(actor, PERM_EDIT_MOVEMENT_NOTE);
    trace_add_validation(trace, "Permission", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Stock history editing permission required.");
        return result_fail_code(403, "Stock history editing permission required.");
    }

    int ok_note = validate_label(note, 200);
    trace_add_validation(trace, "Note", ok_note);
    if (!movement_id || !movement_id[0] || !ok_note) {
        trace_finish(trace, 0, "Invalid movement ID or note.");
        return result_fail("Provide only a movement ID and a note of 1-200 characters.");
    }

    if (!repo_movement_find_by_id(movement_id, &m, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found) {
        trace_finish(trace, 0, "Stock movement not found.");
        return result_fail_code(404, "Stock movement not found.");
    }

    if (!repo_movement_update_note(movement_id, note)) {
        trace_finish(trace, 0, "Database update failed.");
        return result_fail_code(500, "Could not save the movement note.");
    }

    trace_finish(trace, 1, "1 stock movement note updated.");
    return result_ok("Movement note updated.");
}
