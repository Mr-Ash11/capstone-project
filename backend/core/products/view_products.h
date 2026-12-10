/*
 * MODULE: VIEW PRODUCTS
 *
 * RESPONSIBILITY:
 * Retrieves active inventory products and applies search, category filtering,
 * low-stock filtering, and deterministic sorting in C.
 *
 * MAIN FUNCTIONS:
 * product_list(), product_find()
 *
 * DEPENDENCIES:
 * repository.h, trace.h
 *
 * DATABASE:
 * products
 */
#ifndef BACKEND_PRODUCTS_VIEW_PRODUCTS_H
#define BACKEND_PRODUCTS_VIEW_PRODUCTS_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

typedef struct {
    char search[84];
    char category[64];
    int  low_stock_only;
    char sort_by[24];   /* id / name / category / qty_asc / qty_desc / price_asc / price_desc */
} ProductFilter;

Result product_list(const AuthSession *actor, const ProductFilter *filter,
                    ProductList *out_list, ExecutionTrace *trace);
Result product_find(const AuthSession *actor, const char *id,
                    Product *out_product, ExecutionTrace *trace);

#endif
