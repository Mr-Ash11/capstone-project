/*
 * MODULE: EDIT MOVEMENT NOTE
 *
 * RESPONSIBILITY:
 * Allows Admin or Manager to update the descriptive note of an existing
 * stock movement record. Blocks Staff role.
 *
 * MAIN FUNCTION:
 * movement_note_update()
 *
 * DEPENDENCIES:
 * validate.h, repository.h, trace.h
 *
 * DATABASE:
 * stock_movements
 */
#ifndef BACKEND_STOCK_HISTORY_EDIT_NOTE_H
#define BACKEND_STOCK_HISTORY_EDIT_NOTE_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result movement_note_update(const AuthSession *actor, const char *movement_id,
                            const char *note, ExecutionTrace *trace);

#endif
