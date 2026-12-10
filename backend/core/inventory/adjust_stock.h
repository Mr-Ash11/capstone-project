/*
 * MODULE: ADJUST STOCK
 *
 * RESPONSIBILITY:
 * Allows Admin or Manager to set the counted physical stock quantity
 * and records an adjustment movement if the quantity changed.
 *
 * MAIN FUNCTION:
 * inventory_adjust_stock()
 *
 * DEPENDENCIES:
 * validate.h, repository.h, trace.h
 *
 * DATABASE:
 * products, stock_movements
 */
#ifndef BACKEND_INVENTORY_ADJUST_STOCK_H
#define BACKEND_INVENTORY_ADJUST_STOCK_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result inventory_adjust_stock(const AuthSession *actor, const char *product_id,
                              const char *quantity_text, const char *note,
                              int64_t *after_qty_out, ExecutionTrace *trace);

#endif
