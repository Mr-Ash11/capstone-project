/*
 * MODULE: EDIT PRODUCT
 *
 * RESPONSIBILITY:
 * Updates existing active product metadata (name, category, unit price)
 * while preserving stock quantities and enforcing MAX_PRODUCT_VALUE bounds.
 *
 * MAIN FUNCTION:
 * product_update()
 *
 * DEPENDENCIES:
 * validate.h, repository.h, trace.h
 *
 * DATABASE:
 * products
 */
#ifndef BACKEND_PRODUCTS_EDIT_PRODUCT_H
#define BACKEND_PRODUCTS_EDIT_PRODUCT_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result product_update(const AuthSession *actor, const char *id, const char *name,
                      const char *category, const char *price_text,
                      Product *updated_out, ExecutionTrace *trace);

#endif
