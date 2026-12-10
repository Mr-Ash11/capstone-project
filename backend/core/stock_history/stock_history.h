/*
 * MODULE: STOCK HISTORY
 *
 * RESPONSIBILITY:
 * Retrieves stock movement audit history while enforcing role-based visibility:
 * Admin/Manager see all movements; Staff see only their own movements.
 *
 * MAIN FUNCTION:
 * stock_history_get()
 *
 * DEPENDENCIES:
 * repository.h, trace.h
 *
 * DATABASE:
 * stock_movements
 */
#ifndef BACKEND_STOCK_HISTORY_H
#define BACKEND_STOCK_HISTORY_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

Result stock_history_get(const AuthSession *actor, const char *type_filter,
                         const char *product_filter, MovementList *out_list,
                         ExecutionTrace *trace);

#endif
