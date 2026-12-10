/*
 * MODULE: INVENTORY & SALES REPORTS
 *
 * RESPONSIBILITY:
 * Aggregates inventory valuations, category breakdowns, low-stock alerts,
 * sales order summaries, and date-filtered movement metrics exclusively in C.
 * Blocks Staff role per RBAC rules.
 *
 * MAIN FUNCTIONS:
 * report_generate(), report_format_text()
 *
 * DEPENDENCIES:
 * repository.h, trace.h
 *
 * DATABASE:
 * products, orders, stock_movements, users
 */
#ifndef BACKEND_REPORTS_REPORTS_H
#define BACKEND_REPORTS_REPORTS_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

typedef struct {
    char    category[64];
    int     product_count;
    int64_t units;
    int64_t value_cents;
} CategoryTotal;

typedef struct {
    int           active_products;
    int64_t       total_units;
    int64_t       stock_value_cents;
    int           category_count;
    CategoryTotal categories[MAX_LIST_PRODUCTS];
    int           low_count;
    Product       low_stock_products[MAX_LIST_PRODUCTS];
    int           draft_orders;
    int           completed_orders;
    int           cancelled_orders;
    int64_t       completed_sales_cents;
    int           filtered_orders;
    int64_t       filtered_sales_cents;
    int           filtered_movements;
    int64_t       receipt_units;
    int64_t       sale_units;
    int64_t       adjustment_net_units;
    int64_t       from_ts;
    int64_t       to_ts;
} ReportSummary;

Result report_generate(const AuthSession *actor, int64_t from_ts, int64_t to_ts,
                       ReportSummary *out_summary, ExecutionTrace *trace);
void   report_format_text(const ReportSummary *summary, const ProductList *products,
                          const OrderList *orders, const MovementList *movements,
                          const UserList *users, char *out, size_t cap);

#endif
