/*
 * MODULE: C API ROUTER IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Central C-only HTTP request router, authentication/session guard,
 * JSON request/response marshaling, and development trace attachment.
 */
#include "backend/api/api_router.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/common/json.h"
#include "backend/core/common/questions.h"
#include "backend/core/common/trace.h"
#include "backend/core/authentication/session.h"
#include "backend/core/authentication/first_admin.h"
#include "backend/core/authentication/login.h"
#include "backend/core/authentication/forgot_password.h"
#include "backend/core/authentication/change_password.h"
#include "backend/core/registration/registration.h"
#include "backend/core/registration/accept_invitation.h"
#include "backend/core/products/add_product.h"
#include "backend/core/products/view_products.h"
#include "backend/core/products/edit_product.h"
#include "backend/core/products/delete_product.h"
#include "backend/core/inventory/receive_stock.h"
#include "backend/core/inventory/adjust_stock.h"
#include "backend/core/inventory/adjustment_requests.h"
#include "backend/core/sales/record_sale.h"
#include "backend/core/orders/view_orders.h"
#include "backend/core/stock_history/stock_history.h"
#include "backend/core/stock_history/edit_movement_note.h"
#include "backend/core/reports/reports.h"
#include "backend/core/accounts/manage_accounts.h"
#include "backend/core/accounts/permissions.h"
#include "backend/database/repository.h"

/* Shared BSS scratch buffers to keep WASM/native stack usage tiny */
static ProductList   g_api_products;
static OrderList     g_api_orders;
static OrderItemList g_api_order_items;
static MovementList  g_api_movements;
static UserList      g_api_users;
static ReportSummary g_api_report;
static StockAdjustmentRequestList g_api_adjustments;
static char          g_api_data_buf[220000];
static char          g_api_trace_buf[4096];

static void query_get_param(const char *query, const char *key, char *out, size_t cap)
{
    size_t klen;
    if (!out || cap == 0) return;
    out[0] = 0;
    if (!query || !key) return;
    klen = c_strlen(key);
    const char *p = query;
    while (*p) {
        const char *amp = c_strchr(p, '&');
        size_t len = amp ? (size_t)(amp - p) : c_strlen(p);
        if (len > klen + 1 && c_strncmp(p, key, klen) == 0 && p[klen] == '=') {
            size_t vlen = len - (klen + 1);
            size_t j = 0;
            for (size_t i = 0; i < vlen && j + 1 < cap; ++i) {
                char c = p[klen + 1 + i];
                if (c == '+') c = ' ';
                else if (c == '%' && i + 2 < vlen) {
                    char h1 = p[klen + 2 + i], h2 = p[klen + 3 + i];
                    int v1 = (h1 >= '0' && h1 <= '9') ? h1 - '0' : (c_tolower(h1) - 'a' + 10);
                    int v2 = (h2 >= '0' && h2 <= '9') ? h2 - '0' : (c_tolower(h2) - 'a' + 10);
                    if (v1 >= 0 && v1 < 16 && v2 >= 0 && v2 < 16) {
                        c = (char)((v1 << 4) | v2);
                        i += 2;
                    }
                }
                out[j++] = c;
            }
            out[j] = 0;
            return;
        }
        if (!amp) break;
        p = amp + 1;
    }
}

static void write_result_json(ApiResponse *resp, int status, int ok, const char *message,
                              const char *data_raw_json, const ExecutionTrace *trace)
{
    JsonWriter w;
    resp->http_status = status;
    c_strcpy(resp->content_type, sizeof resp->content_type, "application/json");
    jw_init(&w, resp->body, sizeof resp->body);
    jw_obj_begin(&w);
    jw_kv_bool(&w, "ok", ok);
    jw_kv_str(&w, "message", message ? message : "");
    if (data_raw_json && data_raw_json[0]) {
        jw_key(&w, "data");
        jw_raw(&w, data_raw_json);
    }
    if (trace && trace->enabled) {
        trace_to_json(trace, g_api_trace_buf, sizeof g_api_trace_buf);
        jw_key(&w, "trace");
        jw_raw(&w, g_api_trace_buf);
    }
    jw_obj_end(&w);
}

static void write_user_obj(JsonWriter *w, const User *u)
{
    AuthSession account = {0};
    c_strcpy(account.user_id, sizeof account.user_id, u->id);
    c_strcpy(account.role, sizeof account.role, u->role);
    account.permission_grants = u->permission_grants;
    jw_obj_begin(w);
    jw_kv_str(w, "id", u->id);
    jw_kv_str(w, "name", u->name);
    jw_kv_str(w, "identity", u->identity);
    jw_kv_str(w, "role", u->role);
    jw_kv_i64(w, "permissions", account_permissions(&account));
    jw_kv_i64(w, "permission_grants", u->permission_grants & account_grantable_permissions(u->role));
    jw_kv_str(w, "status", u->status);
    jw_kv_i64(w, "question", u->question);
    jw_kv_i64(w, "password_fails", u->password_fails);
    jw_kv_i64(w, "answer_fails", u->answer_fails);
    jw_kv_i64(w, "lock_until", u->lock_until);
    jw_kv_i64(w, "created_at", u->created_at);
    jw_obj_end(w);
}

static void write_product_obj(JsonWriter *w, const Product *p)
{
    jw_obj_begin(w);
    jw_kv_str(w, "id", p->id);
    jw_kv_str(w, "name", p->name);
    jw_kv_str(w, "category", p->category);
    jw_kv_i64(w, "quantity", p->quantity);
    jw_kv_i64(w, "price_cents", p->price_cents);
    jw_kv_bool(w, "active", p->active);
    jw_kv_bool(w, "low_stock", p->quantity < LOW_STOCK_LIMIT);
    jw_kv_i64(w, "created_at", p->created_at);
    jw_kv_i64(w, "updated_at", p->updated_at);
    jw_obj_end(w);
}

static int authenticate_request(const ApiRequest *req, AuthSession *session_out,
                                User *live_user_out, int *db_err_out)
{
    int64_t now = platform_now_unix();
    User u;
    int found = 0;
    *db_err_out = 0;

    if (!req->session_token[0] ||
        !session_verify_token(req->session_token, req->auth_secret, now, session_out)) {
        return 0;
    }
    if (!repo_user_find_by_id(session_out->user_id, &u, &found)) {
        *db_err_out = 1;
        return 0;
    }
    if (!found || c_strcmp(u.status, "active") != 0 || u.token_version != session_out->token_version) {
        return 0;
    }
    /* Always reflect live role & name from PostgreSQL */
    c_strcpy(session_out->role, sizeof session_out->role, u.role);
    session_out->permission_grants = u.permission_grants;
    c_strcpy(session_out->name, sizeof session_out->name, u.name);
    if (live_user_out) *live_user_out = u;
    return 1;
}

static int match_prefix(const char *path, const char *prefix, const char **rest_out)
{
    size_t len = c_strlen(prefix);
    if (c_strncmp(path, prefix, len) == 0) {
        *rest_out = path + len;
        return 1;
    }
    return 0;
}

void api_handle_request(const ApiRequest *req, ApiResponse *resp)
{
    ExecutionTrace trace;
    AuthSession actor;
    User live_user;
    JsonWriter dw;
    const char *rest = NULL;
    char full_ep[128];

    c_memset(resp, 0, sizeof *resp);
    c_snprintf(full_ep, sizeof full_ep, "%s %s", req->method, req->path);
    trace_init(&trace, req->dev_trace, full_ep);
    c_memset(&actor, 0, sizeof actor);
    c_memset(&live_user, 0, sizeof live_user);

    /* 1. Public Health & Metadata */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/health") == 0) {
        trace_set_meta(&trace, "api/api_router.c", "api_handle_request()", "None", "None");
        trace_finish(&trace, 1, "C/WASM backend healthy.");
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_obj_begin(&dw);
        jw_kv_str(&dw, "engine", "stockroom-c11-core");
        jw_kv_i64(&dw, "low_stock_limit", LOW_STOCK_LIMIT);
        jw_obj_end(&dw);
        write_result_json(resp, 200, 1, "STOCKROOM C backend ready.", g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/auth/questions") == 0) {
        trace_set_meta(&trace, "common/questions.c", "security_question()", "None", "None");
        trace_finish(&trace, 1, "5 security questions returned.");
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_arr_begin(&dw);
        for (int i = 0; i < security_question_count(); ++i) {
            jw_obj_begin(&dw);
            jw_kv_i64(&dw, "index", i);
            jw_kv_str(&dw, "text", security_question(i));
            jw_obj_end(&dw);
        }
        jw_arr_end(&dw);
        write_result_json(resp, 200, 1, "Security questions loaded.", g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/auth/setup-status") == 0) {
        int has_admin = 0;
        if (!auth_has_admin(&has_admin, &trace)) {
            write_result_json(resp, 503, 0, "Database connection failed.", NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_obj_begin(&dw);
        jw_kv_bool(&dw, "has_admin", has_admin);
        jw_obj_end(&dw);
        write_result_json(resp, 200, 1, "Setup status loaded.", g_api_data_buf, &trace);
        return;
    }

    /* 2. Public Auth Endpoints */
    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/first-admin") == 0) {
        char name[84], id[116], pw[132], q[16], ans[204];
        User created;
        json_get_string(req->body, "name", name, sizeof name);
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "password", pw, sizeof pw);
        if (!json_get_string(req->body, "question", q, sizeof q)) {
            int64_t qn = -1;
            if (json_get_i64(req->body, "question", &qn)) c_snprintf(q, sizeof q, "%lld", (long long)qn);
            else q[0] = 0;
        }
        json_get_string(req->body, "answer", ans, sizeof ans);

        Result r = auth_create_first_admin(name, id, pw, q, ans, &created, &trace);
        c_memset(pw, 0, sizeof pw);
        c_memset(ans, 0, sizeof ans);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            write_user_obj(&dw, &created);
            write_result_json(resp, r.http_status, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/register") == 0) {
        char name[84], id[116], role[24], pw[132], cf[132], q[16], ans[204];
        json_get_string(req->body, "name", name, sizeof name);
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "role", role, sizeof role);
        json_get_string(req->body, "password", pw, sizeof pw);
        json_get_string(req->body, "confirm", cf, sizeof cf);
        if (!json_get_string(req->body, "question", q, sizeof q)) {
            int64_t qn = -1;
            if (json_get_i64(req->body, "question", &qn)) c_snprintf(q, sizeof q, "%lld", (long long)qn);
            else q[0] = 0;
        }
        json_get_string(req->body, "answer", ans, sizeof ans);

        Result r = auth_register(name, id, role, pw, cf, q, ans, &trace);
        c_memset(pw, 0, sizeof pw);
        c_memset(cf, 0, sizeof cf);
        c_memset(ans, 0, sizeof ans);
        write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/accept-invitation") == 0) {
        char id[116], code[40], pw[132], cf[132], q[16], ans[204];
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "code", code, sizeof code);
        json_get_string(req->body, "password", pw, sizeof pw);
        json_get_string(req->body, "confirm", cf, sizeof cf);
        if (!json_get_string(req->body, "question", q, sizeof q)) {
            int64_t qn = -1;
            if (json_get_i64(req->body, "question", &qn)) c_snprintf(q, sizeof q, "%lld", (long long)qn);
            else q[0] = 0;
        }
        json_get_string(req->body, "answer", ans, sizeof ans);

        Result r = auth_accept_invitation(id, code, pw, cf, q, ans, &trace);
        c_memset(code, 0, sizeof code);
        c_memset(pw, 0, sizeof pw);
        c_memset(cf, 0, sizeof cf);
        c_memset(ans, 0, sizeof ans);
        write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/login") == 0) {
        char id[116], pw[132], token[SESSION_TOKEN_CAP];
        User logged_user;
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "password", pw, sizeof pw);
        c_memset(token, 0, sizeof token);

        Result r = auth_login(id, pw, req->auth_secret, &logged_user, token, sizeof token, &trace);
        c_memset(pw, 0, sizeof pw);
        if (r.ok) {
            c_strcpy(resp->set_cookie_token, sizeof resp->set_cookie_token, token);
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_key(&dw, "user");
            write_user_obj(&dw, &logged_user);
            jw_obj_end(&dw);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        c_memset(token, 0, sizeof token);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/logout") == 0) {
        trace_set_meta(&trace, "api/api_router.c", "api_logout()", "None", "None");
        trace_finish(&trace, 1, "Session cookie cleared.");
        resp->clear_cookie = 1;
        write_result_json(resp, 200, 1, "Signed out.", NULL, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/recovery/start") == 0) {
        char id[116], qtext[256];
        int qidx = -1;
        json_get_string(req->body, "identity", id, sizeof id);
        Result r = auth_recovery_start(id, &qidx, qtext, sizeof qtext, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_i64(&dw, "question_index", qidx);
            jw_kv_str(&dw, "question", qtext);
            jw_obj_end(&dw);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/recovery/verify") == 0) {
        char id[116], ans[204], rtoken[64];
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "answer", ans, sizeof ans);
        Result r = auth_recovery_verify(id, ans, rtoken, sizeof rtoken, &trace);
        c_memset(ans, 0, sizeof ans);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "recovery_token", rtoken);
            jw_obj_end(&dw);
            c_memset(rtoken, 0, sizeof rtoken);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/recovery/reset") == 0) {
        char id[116], rtoken[64], pw[132], cf[132];
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "recovery_token", rtoken, sizeof rtoken);
        json_get_string(req->body, "password", pw, sizeof pw);
        json_get_string(req->body, "confirm", cf, sizeof cf);
        Result r = auth_recovery_reset(id, rtoken, pw, cf, &trace);
        c_memset(rtoken, 0, sizeof rtoken);
        c_memset(pw, 0, sizeof pw);
        c_memset(cf, 0, sizeof cf);
        write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
        return;
    }

    /* 3. Authenticated Endpoints */
    int db_err = 0;
    if (!authenticate_request(req, &actor, &live_user, &db_err)) {
        trace_set_meta(&trace, "authentication/session.c", "session_verify_token()",
                       "repo_user_find_by_id()", "users");
        trace_finish(&trace, 0, db_err ? "Database error during session check." : "Invalid or expired session.");
        write_result_json(resp, db_err ? 503 : 401, 0,
                          db_err ? "Database connection failed." : "Authentication required.",
                          NULL, &trace);
        return;
    }

    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/auth/me") == 0) {
        trace_set_meta(&trace, "authentication/session.c", "authenticate_request()",
                       "repo_user_find_by_id()", "users");
        trace_finish(&trace, 1, "Authenticated user profile returned.");
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_obj_begin(&dw);
        jw_key(&dw, "user");
        write_user_obj(&dw, &live_user);
        jw_obj_end(&dw);
        write_result_json(resp, 200, 1, "Authenticated.", g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/auth/change-password") == 0) {
        char old_pw[132], new_pw[132], cf[132];
        json_get_string(req->body, "old_password", old_pw, sizeof old_pw);
        json_get_string(req->body, "password", new_pw, sizeof new_pw);
        json_get_string(req->body, "confirm", cf, sizeof cf);
        Result r = auth_change_password(&actor, old_pw, new_pw, cf, &trace);
        c_memset(old_pw, 0, sizeof old_pw);
        c_memset(new_pw, 0, sizeof new_pw);
        c_memset(cf, 0, sizeof cf);
        if (r.ok) resp->clear_cookie = 1;
        write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
        return;
    }

    /* Products */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/products") == 0) {
        ProductFilter pf;
        char low_s[16];
        c_memset(&pf, 0, sizeof pf);
        query_get_param(req->query, "search", pf.search, sizeof pf.search);
        query_get_param(req->query, "category", pf.category, sizeof pf.category);
        query_get_param(req->query, "sort", pf.sort_by, sizeof pf.sort_by);
        query_get_param(req->query, "low_stock", low_s, sizeof low_s);
        pf.low_stock_only = (c_strcmp(low_s, "true") == 0 || c_strcmp(low_s, "1") == 0);

        Result r = product_list(&actor, &pf, &g_api_products, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_products.count; ++i) {
            write_product_obj(&dw, &g_api_products.items[i]);
        }
        jw_arr_end(&dw);
        write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/products") == 0) {
        char id[68], name[84], category[64], price[32], qty[32];
        Product created;
        json_get_string(req->body, "id", id, sizeof id);
        json_get_string(req->body, "name", name, sizeof name);
        json_get_string(req->body, "category", category, sizeof category);
        if (!json_get_string(req->body, "price", price, sizeof price)) {
            int64_t pc = 0;
            if (json_get_i64(req->body, "price_cents", &pc)) {
                c_snprintf(price, sizeof price, "%lld.%02lld", (long long)(pc / 100), (long long)(pc % 100));
            } else price[0] = 0;
        }
        if (!json_get_string(req->body, "quantity", qty, sizeof qty)) {
            int64_t qn = 0;
            if (json_get_i64(req->body, "quantity", &qn)) c_snprintf(qty, sizeof qty, "%lld", (long long)qn);
            else qty[0] = 0;
        }
        Result r = product_add(&actor, id, name, category, price, qty, &created, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            write_product_obj(&dw, &created);
            write_result_json(resp, r.http_status, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (match_prefix(req->path, "/api/products/", &rest) && rest[0] && !c_strchr(rest, '/')) {
        if (c_strcmp(req->method, "GET") == 0) {
            Product p;
            Result r = product_find(&actor, rest, &p, &trace);
            if (r.ok) {
                jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
                write_product_obj(&dw, &p);
                write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
            } else {
                write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            }
            return;
        }
        if (c_strcmp(req->method, "PATCH") == 0 || c_strcmp(req->method, "PUT") == 0) {
            char name[84], category[64], price[32];
            Product updated;
            json_get_string(req->body, "name", name, sizeof name);
            json_get_string(req->body, "category", category, sizeof category);
            if (!json_get_string(req->body, "price", price, sizeof price)) price[0] = 0;
            Result r = product_update(&actor, rest, name, category, price, &updated, &trace);
            if (r.ok) {
                jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
                write_product_obj(&dw, &updated);
                write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
            } else {
                write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            }
            return;
        }
        if (c_strcmp(req->method, "DELETE") == 0) {
            Result r = product_delete(&actor, rest, &trace);
            write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
            return;
        }
    }

    /* Inventory */
    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/inventory/receive") == 0) {
        char id[68], qty[32], note[204];
        int64_t after_qty = 0;
        json_get_string(req->body, "product_id", id, sizeof id);
        if (!json_get_string(req->body, "quantity", qty, sizeof qty)) {
            int64_t qn = 0;
            if (json_get_i64(req->body, "quantity", &qn)) c_snprintf(qty, sizeof qty, "%lld", (long long)qn);
            else qty[0] = 0;
        }
        json_get_string(req->body, "note", note, sizeof note);
        Result r = inventory_receive_stock(&actor, id, qty, note, &after_qty, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "product_id", id);
            jw_kv_i64(&dw, "after_quantity", after_qty);
            jw_obj_end(&dw);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/inventory/adjust") == 0) {
        char id[68], qty[32], note[204];
        int64_t after_qty = 0;
        json_get_string(req->body, "product_id", id, sizeof id);
        if (!json_get_string(req->body, "quantity", qty, sizeof qty)) {
            int64_t qn = 0;
            if (json_get_i64(req->body, "quantity", &qn)) c_snprintf(qty, sizeof qty, "%lld", (long long)qn);
            else qty[0] = 0;
        }
        json_get_string(req->body, "note", note, sizeof note);
        Result r = inventory_adjust_stock(&actor, id, qty, note, &after_qty, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "product_id", id);
            jw_kv_i64(&dw, "after_quantity", after_qty);
            jw_obj_end(&dw);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->path, "/api/inventory/adjustment-requests") == 0) {
        if (c_strcmp(req->method, "GET") == 0) {
            Result r = stock_request_list(&actor, &g_api_adjustments, &trace);
            if (!r.ok) {
                write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
                return;
            }
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_arr_begin(&dw);
            for (int i = 0; i < g_api_adjustments.count; ++i) {
                const StockAdjustmentRequest *row = &g_api_adjustments.items[i];
                jw_obj_begin(&dw);
                jw_kv_i64(&dw, "id", row->id);
                jw_kv_str(&dw, "product_id", row->product_id);
                jw_kv_str(&dw, "requested_by", row->requested_by);
                jw_kv_str(&dw, "reviewed_by", row->reviewed_by);
                jw_kv_i64(&dw, "expected_quantity", row->expected_quantity);
                jw_kv_i64(&dw, "counted_quantity", row->counted_quantity);
                jw_kv_str(&dw, "note", row->note);
                jw_kv_str(&dw, "status", row->status);
                jw_kv_i64(&dw, "created_at", row->created_at);
                jw_kv_i64(&dw, "reviewed_at", row->reviewed_at);
                jw_obj_end(&dw);
            }
            jw_arr_end(&dw);
            write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
            return;
        }
        if (c_strcmp(req->method, "POST") == 0) {
            char product_id[68], quantity[32], note[204];
            json_get_string(req->body, "product_id", product_id, sizeof product_id);
            json_get_string(req->body, "quantity", quantity, sizeof quantity);
            json_get_string(req->body, "note", note, sizeof note);
            Result r = stock_request_create(&actor, product_id, quantity, note, &trace);
            write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
            return;
        }
    }

    if (c_strcmp(req->path, "/api/inventory/adjustment-requests/review") == 0 &&
        c_strcmp(req->method, "POST") == 0) {
        char id[32], decision[12];
        json_get_string(req->body, "request_id", id, sizeof id);
        json_get_string(req->body, "decision", decision, sizeof decision);
        Result r = stock_request_review(&actor, id, decision, &trace);
        write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
        return;
    }

    /* Sales */
    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/sales/draft") == 0) {
        char spec[1025], order_id[24];
        int64_t total_cents = 0;
        if (!json_get_string(req->body, "items_spec", spec, sizeof spec)) {
            /* Also support JSON array items: [{product_id, quantity}] */
            const char *arr_start = NULL;
            size_t arr_len = 0;
            spec[0] = 0;
            if (json_get_raw(req->body, "items", &arr_start, &arr_len)) {
                size_t cursor = 0, el_len = 0, pos = 0;
                const char *el_start = NULL;
                char item_obj[256];
                while (json_array_next(arr_start, &cursor, &el_start, &el_len)) {
                    char pid[68];
                    int64_t qty = 0;
                    if (el_len >= sizeof item_obj) el_len = sizeof item_obj - 1;
                    c_memcpy(item_obj, el_start, el_len);
                    item_obj[el_len] = 0;
                    if (!json_get_string(item_obj, "product_id", pid, sizeof pid) ||
                        !json_get_i64(item_obj, "quantity", &qty)) {
                        spec[0] = 0;
                        break;
                    }
                    if (pos > 0 && pos + 1 < sizeof spec) spec[pos++] = ',';
                    pos += (size_t)c_snprintf(spec + pos, sizeof spec - pos, "%s:%lld", pid, (long long)qty);
                }
            }
        }
        Result r = sale_create_draft(&actor, spec, order_id, sizeof order_id, &total_cents, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "order_id", order_id);
            jw_kv_i64(&dw, "total_cents", total_cents);
            jw_kv_str(&dw, "status", "draft");
            jw_obj_end(&dw);
            write_result_json(resp, r.http_status, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && match_prefix(req->path, "/api/sales/", &rest)) {
        char oid[32];
        const char *slash = c_strchr(rest, '/');
        if (slash && slash > rest && (size_t)(slash - rest) < sizeof oid) {
            c_memcpy(oid, rest, (size_t)(slash - rest));
            oid[slash - rest] = 0;
            if (c_strcmp(slash, "/complete") == 0) {
                Result r = sale_complete(&actor, oid, &trace);
                write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
                return;
            }
            if (c_strcmp(slash, "/cancel") == 0) {
                Result r = sale_cancel(&actor, oid, &trace);
                write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
                return;
            }
        }
    }

    /* Orders */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/orders") == 0) {
        Result r = order_get_all(&actor, &g_api_orders, &g_api_order_items, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_orders.count; ++i) {
            const Order *o = &g_api_orders.items[i];
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "id", o->id);
            jw_kv_str(&dw, "status", o->status);
            jw_kv_str(&dw, "user_id", o->user_id);
            jw_kv_i64(&dw, "created_at", o->created_at);
            jw_kv_i64(&dw, "total_cents", o->total_cents);
            jw_kv_i64(&dw, "completed_at", o->completed_at);
            jw_key(&dw, "items");
            jw_arr_begin(&dw);
            for (int k = 0; k < g_api_order_items.count; ++k) {
                const OrderItem *it = &g_api_order_items.items[k];
                if (c_strcmp(it->order_id, o->id) != 0) continue;
                jw_obj_begin(&dw);
                jw_kv_str(&dw, "product_id", it->product_id);
                jw_kv_str(&dw, "product_name", it->product_name);
                jw_kv_i64(&dw, "quantity", it->quantity);
                jw_kv_i64(&dw, "price_cents", it->price_cents);
                jw_obj_end(&dw);
            }
            jw_arr_end(&dw);
            jw_obj_end(&dw);
        }
        jw_arr_end(&dw);
        write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        return;
    }

    /* Stock History */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/stock-history") == 0) {
        char f_type[24], f_prod[68];
        query_get_param(req->query, "type", f_type, sizeof f_type);
        query_get_param(req->query, "product_id", f_prod, sizeof f_prod);
        Result r = stock_history_get(&actor, f_type, f_prod, &g_api_movements, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_movements.count; ++i) {
            const Movement *m = &g_api_movements.items[i];
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "id", m->id);
            jw_kv_str(&dw, "product_id", m->product_id);
            jw_kv_i64(&dw, "delta", m->delta);
            jw_kv_str(&dw, "type", m->type);
            jw_kv_str(&dw, "user_id", m->user_id);
            jw_kv_str(&dw, "order_id", m->order_id);
            jw_kv_str(&dw, "note", m->note);
            jw_kv_i64(&dw, "after_quantity", m->after_quantity);
            jw_kv_i64(&dw, "created_at", m->created_at);
            jw_obj_end(&dw);
        }
        jw_arr_end(&dw);
        write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "PATCH") == 0 && match_prefix(req->path, "/api/stock-history/", &rest)) {
        char mid[32], note[204];
        const char *slash = c_strchr(rest, '/');
        if (slash && slash > rest && c_strcmp(slash, "/note") == 0 && (size_t)(slash - rest) < sizeof mid) {
            c_memcpy(mid, rest, (size_t)(slash - rest));
            mid[slash - rest] = 0;
            json_get_string(req->body, "note", note, sizeof note);
            Result r = movement_note_update(&actor, mid, note, &trace);
            write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
            return;
        }
    }

    /* Reports */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/reports") == 0) {
        char from_s[32], to_s[32];
        query_get_param(req->query, "from", from_s, sizeof from_s);
        query_get_param(req->query, "to", to_s, sizeof to_s);
        int64_t from_ts = from_s[0] ? c_atoll(from_s) : 0;
        int64_t to_ts   = to_s[0] ? c_atoll(to_s) : 0;

        Result r = report_generate(&actor, from_ts, to_ts, &g_api_report, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_obj_begin(&dw);
        jw_kv_i64(&dw, "active_products", g_api_report.active_products);
        jw_kv_i64(&dw, "total_units", g_api_report.total_units);
        jw_kv_i64(&dw, "stock_value_cents", g_api_report.stock_value_cents);
        jw_kv_i64(&dw, "draft_orders", g_api_report.draft_orders);
        jw_kv_i64(&dw, "completed_orders", g_api_report.completed_orders);
        jw_kv_i64(&dw, "cancelled_orders", g_api_report.cancelled_orders);
        jw_kv_i64(&dw, "completed_sales_cents", g_api_report.completed_sales_cents);
        jw_kv_i64(&dw, "filtered_orders", g_api_report.filtered_orders);
        jw_kv_i64(&dw, "filtered_sales_cents", g_api_report.filtered_sales_cents);
        jw_kv_i64(&dw, "filtered_movements", g_api_report.filtered_movements);
        jw_kv_i64(&dw, "receipt_units", g_api_report.receipt_units);
        jw_kv_i64(&dw, "sale_units", g_api_report.sale_units);
        jw_kv_i64(&dw, "adjustment_net_units", g_api_report.adjustment_net_units);
        jw_key(&dw, "categories");
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_report.category_count; ++i) {
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "category", g_api_report.categories[i].category);
            jw_kv_i64(&dw, "product_count", g_api_report.categories[i].product_count);
            jw_kv_i64(&dw, "units", g_api_report.categories[i].units);
            jw_kv_i64(&dw, "value_cents", g_api_report.categories[i].value_cents);
            jw_obj_end(&dw);
        }
        jw_arr_end(&dw);
        jw_key(&dw, "low_stock");
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_report.low_count; ++i) {
            write_product_obj(&dw, &g_api_report.low_stock_products[i]);
        }
        jw_arr_end(&dw);
        jw_obj_end(&dw);
        write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/reports/export") == 0) {
        Result r = report_generate(&actor, 0, 0, &g_api_report, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        repo_product_list_active(&g_api_products);
        repo_order_list("", &g_api_orders);
        repo_movement_list("", &g_api_movements);
        repo_user_list_all(&g_api_users);
        resp->http_status = 200;
        c_strcpy(resp->content_type, sizeof resp->content_type, "text/plain; charset=utf-8");
        report_format_text(&g_api_report, &g_api_products, &g_api_orders,
                           &g_api_movements, &g_api_users, resp->body, sizeof resp->body);
        return;
    }

    /* Accounts */
    if (c_strcmp(req->method, "GET") == 0 && c_strcmp(req->path, "/api/accounts") == 0) {
        Result r = account_list(&actor, &g_api_users, &trace);
        if (!r.ok) {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
            return;
        }
        jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
        jw_arr_begin(&dw);
        for (int i = 0; i < g_api_users.count; ++i) {
            write_user_obj(&dw, &g_api_users.items[i]);
        }
        jw_arr_end(&dw);
        write_result_json(resp, 200, 1, r.message, g_api_data_buf, &trace);
        return;
    }

    if (c_strcmp(req->method, "POST") == 0 && c_strcmp(req->path, "/api/accounts/invite") == 0) {
        char name[84], id[116], role[24], code[32], uid[24];
        json_get_string(req->body, "name", name, sizeof name);
        json_get_string(req->body, "identity", id, sizeof id);
        json_get_string(req->body, "role", role, sizeof role);
        Result r = account_invite(&actor, name, id, role, code, sizeof code, uid, sizeof uid, &trace);
        if (r.ok) {
            jw_init(&dw, g_api_data_buf, sizeof g_api_data_buf);
            jw_obj_begin(&dw);
            jw_kv_str(&dw, "user_id", uid);
            jw_kv_str(&dw, "invitation_code", code);
            jw_obj_end(&dw);
            c_memset(code, 0, sizeof code);
            write_result_json(resp, r.http_status, 1, r.message, g_api_data_buf, &trace);
        } else {
            write_result_json(resp, r.http_status, 0, r.message, NULL, &trace);
        }
        return;
    }

    if (match_prefix(req->path, "/api/accounts/", &rest)) {
        char uid[32];
        const char *slash = c_strchr(rest, '/');
        if (slash && slash > rest && (size_t)(slash - rest) < sizeof uid) {
            c_memcpy(uid, rest, (size_t)(slash - rest));
            uid[slash - rest] = 0;
            if (c_strcmp(req->method, "PATCH") == 0 && c_strcmp(slash, "/permissions") == 0) {
                int64_t grants;
                if (!json_get_i64(req->body, "grants", &grants)) grants = -1;
                Result r = account_set_permissions(&actor, uid, grants, &trace);
                write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
                return;
            }
            if (c_strcmp(req->method, "PATCH") == 0 && c_strcmp(slash, "/rename") == 0) {
                char name[84];
                json_get_string(req->body, "name", name, sizeof name);
                Result r = account_rename(&actor, uid, name, &trace);
                write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
                return;
            }
            if (c_strcmp(req->method, "POST") == 0 && c_strcmp(slash, "/action") == 0) {
                char action[24], role[24];
                json_get_string(req->body, "action", action, sizeof action);
                json_get_string(req->body, "role", role, sizeof role);
                Result r = account_action(&actor, action, uid, role, &trace);
                write_result_json(resp, r.http_status, r.ok, r.message, NULL, &trace);
                return;
            }
        }
    }

    trace_set_meta(&trace, "api/api_router.c", "api_handle_request()", "None", "None");
    trace_finish(&trace, 0, "Route not found.");
    write_result_json(resp, 404, 0, "API endpoint not found.", NULL, &trace);
}
