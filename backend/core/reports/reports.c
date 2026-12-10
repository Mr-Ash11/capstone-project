#include "backend/core/accounts/permissions.h"
/*
 * MODULE: INVENTORY & SALES REPORTS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Computes all inventory, category, low-stock, sales, and movement totals in C
 * using integer-cent arithmetic and optional UNIX timestamp filtering.
 */
#include "backend/core/reports/reports.h"
#include "backend/database/repository.h"

static ProductList  g_rep_products;
static OrderList    g_rep_orders;
static MovementList g_rep_moves;

static int in_date_range(int64_t ts, int64_t from_ts, int64_t to_ts)
{
    if (from_ts > 0 && ts < from_ts) return 0;
    if (to_ts > 0 && ts > to_ts) return 0;
    return 1;
}

Result report_generate(const AuthSession *actor, int64_t from_ts, int64_t to_ts,
                       ReportSummary *out_summary, ExecutionTrace *trace)
{
    trace_set_meta(trace, "reports/reports.c", "report_generate()",
                   "repo_product_list_active() + repo_order_list() + repo_movement_list()",
                   "products, orders, stock_movements");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int role_ok = account_has_permission(actor, PERM_VIEW_REPORTS);
    trace_add_validation(trace, "Permission", role_ok);
    if (!role_ok) {
        trace_finish(trace, 0, "Operational reporting permission required.");
        return result_fail_code(403, "Operational reporting permission required.");
    }

    if (!repo_product_list_active(&g_rep_products) ||
        !repo_order_list("", &g_rep_orders) ||
        !repo_movement_list("", &g_rep_moves)) {
        trace_finish(trace, 0, "Database query failed.");
        return result_fail_code(503, "Database connection failed.");
    }

    c_memset(out_summary, 0, sizeof *out_summary);
    out_summary->from_ts = from_ts;
    out_summary->to_ts = to_ts;

    for (int i = 0; i < g_rep_products.count; ++i) {
        const Product *p = &g_rep_products.items[i];
        int c;
        if (!p->active) continue;
        out_summary->active_products++;
        out_summary->total_units += p->quantity;
        out_summary->stock_value_cents += p->quantity * p->price_cents;

        for (c = 0; c < out_summary->category_count; ++c) {
            if (c_strcmp(out_summary->categories[c].category, p->category) == 0) break;
        }
        if (c == out_summary->category_count && c < MAX_LIST_PRODUCTS) {
            c_strcpy(out_summary->categories[c].category,
                     sizeof out_summary->categories[c].category, p->category);
            out_summary->category_count++;
        }
        if (c < out_summary->category_count) {
            out_summary->categories[c].product_count++;
            out_summary->categories[c].units += p->quantity;
            out_summary->categories[c].value_cents += p->quantity * p->price_cents;
        }
        if (p->quantity < LOW_STOCK_LIMIT && out_summary->low_count < MAX_LIST_PRODUCTS) {
            out_summary->low_stock_products[out_summary->low_count++] = *p;
        }
    }

    for (int i = 0; i < g_rep_orders.count; ++i) {
        const Order *o = &g_rep_orders.items[i];
        if (c_strcmp(o->status, "draft") == 0) out_summary->draft_orders++;
        else if (c_strcmp(o->status, "cancelled") == 0) out_summary->cancelled_orders++;
        else if (c_strcmp(o->status, "completed") == 0) {
            out_summary->completed_orders++;
            out_summary->completed_sales_cents += o->total_cents;
            if (in_date_range(o->completed_at ? o->completed_at : o->created_at, from_ts, to_ts)) {
                out_summary->filtered_orders++;
                out_summary->filtered_sales_cents += o->total_cents;
            }
        }
    }

    for (int i = 0; i < g_rep_moves.count; ++i) {
        const Movement *m = &g_rep_moves.items[i];
        if (!in_date_range(m->created_at, from_ts, to_ts)) continue;
        out_summary->filtered_movements++;
        if (c_strcmp(m->type, "receipt") == 0) out_summary->receipt_units += m->delta;
        else if (c_strcmp(m->type, "sale") == 0) out_summary->sale_units += (-m->delta);
        else if (c_strcmp(m->type, "adjustment") == 0) out_summary->adjustment_net_units += m->delta;
    }

    trace_finish(trace, 1, "Report metrics aggregated in C from live PostgreSQL records.");
    return result_ok("Report generated.");
}

static void append_str(char *out, size_t cap, size_t *pos, const char *s)
{
    while (*s) {
        if (*pos + 1 < cap) out[*pos] = *s;
        (*pos)++;
        s++;
    }
    if (cap > 0) out[*pos < cap ? *pos : cap - 1] = 0;
}

static const char *lookup_user_name(const UserList *users, const char *uid, const char **role_out)
{
    if (users) {
        for (int i = 0; i < users->count; ++i) {
            if (c_strcmp(users->items[i].id, uid) == 0) {
                if (role_out) *role_out = users->items[i].role;
                return users->items[i].name;
            }
        }
    }
    if (role_out) *role_out = "unknown";
    return uid;
}

void report_format_text(const ReportSummary *summary, const ProductList *products,
                        const OrderList *orders, const MovementList *movements,
                        const UserList *users, char *out, size_t cap)
{
    size_t pos = 0;
    char line[512];
    if (!out || cap == 0) return;
    out[0] = 0;

    append_str(out, cap, &pos,
               "STOCKROOM 2.0 - STOCK AND INVENTORY REPORT\nCurrency: BDT | Low stock: quantity < 5\n\n");
    append_str(out, cap, &pos,
               "ID | NAME | CATEGORY | QUANTITY | UNIT PRICE | STOCK VALUE | STATUS\n");

    if (products) {
        for (int i = 0; i < products->count; ++i) {
            const Product *p = &products->items[i];
            if (!p->active) continue;
            int64_t val = p->quantity * p->price_cents;
            c_snprintf(line, sizeof line, "%s | %s | %s | %lld | %lld.%02lld | %lld.%02lld | %s\n",
                       p->id, p->name, p->category, (long long)p->quantity,
                       (long long)(p->price_cents / 100), (long long)(p->price_cents % 100),
                       (long long)(val / 100), (long long)(val % 100),
                       p->quantity < LOW_STOCK_LIMIT ? "LOW STOCK" : "In stock");
            append_str(out, cap, &pos, line);
        }
    }

    c_snprintf(line, sizeof line,
               "\nTotal units: %lld\nTotal stock value: BDT %lld.%02lld\n",
               (long long)summary->total_units,
               (long long)(summary->stock_value_cents / 100),
               (long long)(summary->stock_value_cents % 100));
    append_str(out, cap, &pos, line);

    append_str(out, cap, &pos, "\nCOMPLETED SALES\nORDER | COMPLETED (UNIX TIME) | TOTAL (BDT)\n");
    if (orders) {
        for (int i = 0; i < orders->count; ++i) {
            const Order *o = &orders->items[i];
            if (c_strcmp(o->status, "completed") != 0) continue;
            c_snprintf(line, sizeof line, "%s | %lld | %lld.%02lld\n",
                       o->id, (long long)o->completed_at,
                       (long long)(o->total_cents / 100), (long long)(o->total_cents % 100));
            append_str(out, cap, &pos, line);
        }
    }

    append_str(out, cap, &pos,
               "\nSTOCK MOVEMENT HISTORY\nTIME | PRODUCT | PERFORMED BY | ROLE | USER ID | CHANGE | AFTER | TYPE | ORDER | NOTE\n");
    if (movements) {
        for (int i = 0; i < movements->count; ++i) {
            const Movement *m = &movements->items[i];
            const char *role = "unknown";
            const char *uname = lookup_user_name(users, m->user_id, &role);
            c_snprintf(line, sizeof line, "%lld | %s | %s | %s | %s | %lld | %lld | %s | %s | %s\n",
                       (long long)m->created_at, m->product_id, uname, role, m->user_id,
                       (long long)m->delta, (long long)m->after_quantity,
                       m->type, m->order_id, m->note);
            append_str(out, cap, &pos, line);
        }
    }
}
