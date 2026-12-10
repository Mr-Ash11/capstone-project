#include "backend/core/inventory/adjustment_requests.h"
#include "backend/core/accounts/permissions.h"
#include "backend/core/validation/validate.h"
#include "backend/database/repository.h"

static Result finish(ExecutionTrace *trace, int status, const char *message)
{
    const int ok = status < 300;
    trace_finish(trace, ok, message);
    if (status == 201) return result_created(message);
    return ok ? result_ok(message) : result_fail_code(status, message);
}

Result stock_request_list(const AuthSession *actor, StockAdjustmentRequestList *out, ExecutionTrace *trace)
{
    trace_set_meta(trace, "inventory/adjustment_requests.c", "stock_request_list()",
                   "repo_adjustment_requests()", "stock_adjustment_requests");
    if (!actor || !actor->user_id[0]) return finish(trace, 401, "Authentication required.");
    const char *requester = account_has_permission(actor, PERM_ADJUST_STOCK) ? NULL : actor->user_id;
    if (!repo_adjustment_requests(requester, out)) return finish(trace, 503, "Could not load adjustment requests.");
    return finish(trace, 200, "Adjustment requests loaded.");
}

Result stock_request_create(const AuthSession *actor, const char *product_id,
                            const char *quantity, const char *note, ExecutionTrace *trace)
{
    StockAdjustmentRequest request = {0};
    Product product;
    int found = 0, status = 0;
    trace_set_meta(trace, "inventory/adjustment_requests.c", "stock_request_create()",
                   "repo_adjustment_request_create()", "products, stock_adjustment_requests");
    if (!actor || !actor->user_id[0]) return finish(trace, 401, "Authentication required.");
    if (!validate_product_id(product_id) ||
        !validate_integer(quantity, MAX_QUANTITY, &request.counted_quantity) ||
        !validate_label(note, 200)) {
        return finish(trace, 400, "Provide a product, a valid counted quantity, and a reason.");
    }
    if (!repo_product_find_by_id(product_id, &product, &found)) return finish(trace, 503, "Could not load product.");
    if (!found || !product.active) return finish(trace, 404, "Product not found.");
    if (request.counted_quantity == product.quantity) return finish(trace, 400, "Counted quantity already matches stock.");
    c_strcpy(request.product_id, sizeof request.product_id, product.id);
    c_strcpy(request.requested_by, sizeof request.requested_by, actor->user_id);
    c_strcpy(request.note, sizeof request.note, note);
    request.expected_quantity = product.quantity;
    request.created_at = platform_now_unix();
    if (!repo_adjustment_request_create(&request, &status)) {
        if (status == 409) return finish(trace, 409, "You already have a pending request for this product.");
        return finish(trace, 503, "Could not save adjustment request.");
    }
    return finish(trace, 201, "Stock adjustment requested.");
}

Result stock_request_review(const AuthSession *actor, const char *request_id,
                            const char *decision, ExecutionTrace *trace)
{
    int64_t id;
    DbRpcOutcome outcome;
    trace_set_meta(trace, "inventory/adjustment_requests.c", "stock_request_review()",
                   "repo_adjustment_request_review()", "stock_adjustment_requests, products, stock_movements");
    if (!actor || !actor->user_id[0]) return finish(trace, 401, "Authentication required.");
    if (!account_has_permission(actor, PERM_ADJUST_STOCK)) return finish(trace, 403, "Stock adjustment approval permission required.");
    if (!validate_integer(request_id, 9007199254740991LL, &id) || id == 0 ||
        (c_strcmp(decision, "approve") != 0 && c_strcmp(decision, "reject") != 0)) {
        return finish(trace, 400, "Provide a request ID and approve or reject.");
    }
    const int approve = c_strcmp(decision, "approve") == 0;
    if (!repo_adjustment_request_review(id, actor->user_id, approve, platform_now_unix(), &outcome)) {
        return finish(trace, 503, "Could not review adjustment request.");
    }
    if (!outcome.ok) {
        const int status = c_strstr(outcome.error, "not found") ? 404 : 409;
        return finish(trace, status, outcome.error[0] ? outcome.error : "Could not review adjustment request.");
    }
    return finish(trace, 200, approve ? "Adjustment approved and stock updated." : "Adjustment rejected.");
}
