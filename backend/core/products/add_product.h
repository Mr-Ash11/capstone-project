/*
 * MODULE: ADD PRODUCT
 *
 * RESPONSIBILITY:
 * Handles creation of new inventory products and optional initial stock movement.
 *
 * MAIN FUNCTION:
 * product_add()
 *
 * DEPENDENCIES:
 * validate.h, repository.h, trace.h
 *
 * DATABASE:
 * products, stock_movements
 */
#ifndef BACKEND_PRODUCTS_ADD_PRODUCT_H
#define BACKEND_PRODUCTS_ADD_PRODUCT_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result product_add(const AuthSession *actor, const char *id, const char *name,
                   const char *category, const char *price_text, const char *quantity_text,
                   Product *created_out, ExecutionTrace *trace);

#endif
