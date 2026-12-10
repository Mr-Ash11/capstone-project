/*
 * MODULE: RECEIVE STOCK
 *
 * RESPONSIBILITY:
 * Handles incoming stock replenishment, validates quantity limits and notes,
 * and atomically increments product quantity + inserts a receipt movement.
 *
 * MAIN FUNCTION:
 * inventory_receive_stock()
 *
 * DEPENDENCIES:
 * validate.h, repository.h, trace.h
 *
 * DATABASE:
 * products, stock_movements
 */
#ifndef BACKEND_INVENTORY_RECEIVE_STOCK_H
#define BACKEND_INVENTORY_RECEIVE_STOCK_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result inventory_receive_stock(const AuthSession *actor, const char *product_id,
                               const char *quantity_text, const char *note,
                               int64_t *after_qty_out, ExecutionTrace *trace);

#endif
