/*
 * MODULE: DELETE PRODUCT
 *
 * RESPONSIBILITY:
 * Soft-deletes eligible products (administrator only, zero stock,
 * and not referenced by any draft order).
 *
 * MAIN FUNCTION:
 * product_delete()
 *
 * DEPENDENCIES:
 * repository.h, trace.h
 *
 * DATABASE:
 * products, orders, order_items
 */
#ifndef BACKEND_PRODUCTS_DELETE_PRODUCT_H
#define BACKEND_PRODUCTS_DELETE_PRODUCT_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result product_delete(const AuthSession *actor, const char *id, ExecutionTrace *trace);

#endif
