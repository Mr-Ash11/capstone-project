/*
 * MODULE: VIEW ORDERS
 *
 * RESPONSIBILITY:
 * Retrieves orders and line items while enforcing role-based visibility:
 * Admin/Manager see all orders; Staff see only their own orders.
 *
 * MAIN FUNCTIONS:
 * order_get_all(), order_get_detail()
 *
 * DEPENDENCIES:
 * repository.h, trace.h
 *
 * DATABASE:
 * orders, order_items
 */
#ifndef BACKEND_ORDERS_VIEW_ORDERS_H
#define BACKEND_ORDERS_VIEW_ORDERS_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

Result order_get_all(const AuthSession *actor, OrderList *orders_out,
                     OrderItemList *items_out, ExecutionTrace *trace);

#endif
