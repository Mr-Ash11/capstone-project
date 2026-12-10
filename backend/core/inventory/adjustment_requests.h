#ifndef BACKEND_INVENTORY_ADJUSTMENT_REQUESTS_H
#define BACKEND_INVENTORY_ADJUSTMENT_REQUESTS_H

#include "backend/core/common/result.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

Result stock_request_list(const AuthSession *actor, StockAdjustmentRequestList *out, ExecutionTrace *trace);
Result stock_request_create(const AuthSession *actor, const char *product_id,
                            const char *quantity, const char *note, ExecutionTrace *trace);
Result stock_request_review(const AuthSession *actor, const char *request_id,
                            const char *decision, ExecutionTrace *trace);

#endif
