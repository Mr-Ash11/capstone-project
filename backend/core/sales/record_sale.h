/*
 * MODULE: RECORD SALE
 *
 * RESPONSIBILITY:
 * Manages the sales order lifecycle (draft creation with multi-item
 * validation, atomic sale completion with stock deduction, and draft cancellation).
 * Enforces sales permission and order ownership.
 *
 * MAIN FUNCTIONS:
 * sale_create_draft(), sale_complete(), sale_cancel()
 *
 * DEPENDENCIES:
 * validate.h, json.h, repository.h, trace.h
 *
 * DATABASE:
 * orders, order_items, products, stock_movements
 */
#ifndef BACKEND_SALES_RECORD_SALE_H
#define BACKEND_SALES_RECORD_SALE_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include <stddef.h>

Result sale_create_draft(const AuthSession *actor, const char *items_spec,
                         char *order_id_out, size_t order_id_cap,
                         int64_t *total_cents_out, ExecutionTrace *trace);
Result sale_complete(const AuthSession *actor, const char *order_id, ExecutionTrace *trace);
Result sale_cancel(const AuthSession *actor, const char *order_id, ExecutionTrace *trace);

#endif
