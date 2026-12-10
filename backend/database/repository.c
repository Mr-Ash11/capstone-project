/*
 * MODULE: DATABASE REPOSITORY IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Translates typed repository calls into Supabase PostgREST / RPC HTTP requests
 * via db_adapter_request() and parses returned JSON rows into C structs.
 * Also implements the deterministic replay cache for async Cloudflare WASM.
 *
 * DEPENDENCIES:
 * db_adapter.h, json.h, sha256.h, core_libc.h
 */
#include "backend/database/repository.h"
#include "backend/adapters/db_adapter.h"
#include "backend/core/common/json.h"
#include "backend/core/common/sha256.h"
#include "backend/core/common/core_libc.h"

/* --- Platform Replay & Adapter State --- */

#define MAX_REPLAY_SLOTS 12

typedef struct {
    int  has_response;
    int  http_status;
    char resp_body[DB_MAX_RESPONSE_BYTES];
} ReplaySlot;

static DbTransportFn g_transport_fn = NULL;
static void *g_transport_user_data = NULL;

static int         g_replay_mode = 0;
static int         g_replay_cursor = 0;
static int         g_replay_count = 0;
static int         g_replay_needs_io = 0;
static char        g_pending_method[16];
static char        g_pending_path[DB_MAX_PATH_BYTES];
static char        g_pending_body[DB_MAX_BODY_BYTES];
static ReplaySlot  g_replay_slots[MAX_REPLAY_SLOTS];

static uint8_t     g_prng_seed[32];
static uint32_t    g_prng_counter = 0;
static int64_t     g_replay_now = 0;
static int         g_replay_prng_active = 0;

void db_adapter_set_transport(DbTransportFn fn, void *user_data)
{
    g_transport_fn = fn;
    g_transport_user_data = user_data;
}

void db_adapter_enable_replay_mode(int enabled)
{
    g_replay_mode = enabled ? 1 : 0;
}

void db_adapter_replay_begin_request(const uint8_t seed[32], int64_t now_unix)
{
    c_memcpy(g_prng_seed, seed, 32);
    g_prng_counter = 0;
    g_replay_now = now_unix;
    g_replay_prng_active = 1;
    g_replay_count = 0;
    g_replay_cursor = 0;
    g_replay_needs_io = 0;
    c_memset(g_replay_slots, 0, sizeof g_replay_slots);
}

void db_adapter_replay_begin_pass(void)
{
    g_prng_counter = 0;
    g_replay_cursor = 0;
    g_replay_needs_io = 0;
}

void db_adapter_replay_push_response(int http_status, const char *resp_body)
{
    if (g_replay_count >= MAX_REPLAY_SLOTS) return;
    ReplaySlot *slot = &g_replay_slots[g_replay_count++];
    slot->has_response = 1;
    slot->http_status = http_status;
    c_strcpy(slot->resp_body, sizeof slot->resp_body, resp_body ? resp_body : "");
}

int db_adapter_replay_needs_io(const char **method_out,
                               const char **path_out,
                               const char **body_out)
{
    if (!g_replay_needs_io) return 0;
    if (method_out) *method_out = g_pending_method;
    if (path_out) *path_out = g_pending_path;
    if (body_out) *body_out = g_pending_body;
    return 1;
}

/* Deterministic SHA-256 CTR DRBG helper for WASM replay passes */
int db_replay_prng_bytes(uint8_t *out, size_t len)
{
    if (!g_replay_prng_active) return 0;
    size_t offset = 0;
    while (offset < len) {
        uint8_t input[36], digest[SHA256_DIGEST_SIZE];
        c_memcpy(input, g_prng_seed, 32);
        input[32] = (uint8_t)(g_prng_counter >> 24);
        input[33] = (uint8_t)(g_prng_counter >> 16);
        input[34] = (uint8_t)(g_prng_counter >> 8);
        input[35] = (uint8_t)(g_prng_counter);
        g_prng_counter++;
        sha256_hash(input, sizeof input, digest);
        size_t take = len - offset;
        if (take > SHA256_DIGEST_SIZE) take = SHA256_DIGEST_SIZE;
        c_memcpy(out + offset, digest, take);
        offset += take;
    }
    return 1;
}

int db_replay_now_unix(int64_t *out)
{
    if (!g_replay_prng_active) return 0;
    *out = g_replay_now;
    return 1;
}

int db_adapter_request(const char *method,
                       const char *path,
                       const char *body,
                       int *http_status_out,
                       char *resp_out,
                       size_t resp_cap)
{
    if (resp_out && resp_cap > 0) resp_out[0] = 0;
    if (http_status_out) *http_status_out = 0;

    if (g_replay_mode) {
        if (g_replay_needs_io) return 0;
        if (g_replay_cursor < g_replay_count && g_replay_slots[g_replay_cursor].has_response) {
            const ReplaySlot *slot = &g_replay_slots[g_replay_cursor++];
            if (http_status_out) *http_status_out = slot->http_status;
            c_strcpy(resp_out, resp_cap, slot->resp_body);
            return (slot->http_status >= 200 && slot->http_status < 300) ? 1 : 0;
        }
        g_replay_needs_io = 1;
        c_strcpy(g_pending_method, sizeof g_pending_method, method ? method : "GET");
        c_strcpy(g_pending_path, sizeof g_pending_path, path ? path : "");
        c_strcpy(g_pending_body, sizeof g_pending_body, body ? body : "");
        return 0;
    }

    if (!g_transport_fn) return 0;
    return g_transport_fn(method, path, body, http_status_out, resp_out, resp_cap, g_transport_user_data);
}

/* --- Shared JSON & URL Helpers --- */

static char g_resp_buf[DB_MAX_RESPONSE_BYTES];
static char g_body_buf[DB_MAX_BODY_BYTES];
static char g_path_buf[DB_MAX_PATH_BYTES];

static void url_encode(const char *src, char *dst, size_t cap)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t j = 0;
    if (!src || !dst || cap == 0) return;
    for (size_t i = 0; src[i] && j + 4 < cap; ++i) {
        unsigned char c = (unsigned char)src[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            dst[j++] = (char)c;
        } else {
            dst[j++] = '%';
            dst[j++] = hex[(c >> 4) & 0x0f];
            dst[j++] = hex[c & 0x0f];
        }
    }
    dst[j] = 0;
}

static void parse_user_obj(const char *obj, User *u)
{
    c_memset(u, 0, sizeof *u);
    json_get_string(obj, "id", u->id, sizeof u->id);
    json_get_string(obj, "name", u->name, sizeof u->name);
    json_get_string(obj, "identity", u->identity, sizeof u->identity);
    json_get_string(obj, "password_hash", u->password_hash, sizeof u->password_hash);
    json_get_string(obj, "role", u->role, sizeof u->role);
    json_get_string(obj, "status", u->status, sizeof u->status);
    int64_t v = -1;
    if (json_get_i64(obj, "question", &v)) u->question = (int)v;
    else u->question = -1;
    json_get_string(obj, "answer_hash", u->answer_hash, sizeof u->answer_hash);
    if (json_get_i64(obj, "password_fails", &v)) u->password_fails = (int)v;
    if (json_get_i64(obj, "answer_fails", &v)) u->answer_fails = (int)v;
    json_get_i64(obj, "lock_until", &u->lock_until);
    json_get_string(obj, "recovery_token_hash", u->recovery_token_hash, sizeof u->recovery_token_hash);
    json_get_i64(obj, "recovery_expires_at", &u->recovery_expires_at);
    if (json_get_i64(obj, "token_version", &v)) u->token_version = (int)v;
    else u->token_version = 1;
    u->permission_grants = 0;
    if (json_get_i64(obj, "permission_grants", &v) && v >= 0 && v <= 7) u->permission_grants = (unsigned)v;
    json_get_i64(obj, "created_at", &u->created_at);
    json_get_i64(obj, "updated_at", &u->updated_at);
}

static void parse_product_obj(const char *obj, Product *p)
{
    c_memset(p, 0, sizeof *p);
    json_get_string(obj, "id", p->id, sizeof p->id);
    json_get_string(obj, "name", p->name, sizeof p->name);
    json_get_string(obj, "category", p->category, sizeof p->category);
    json_get_i64(obj, "quantity", &p->quantity);
    json_get_i64(obj, "price_cents", &p->price_cents);
    int active = 1;
    if (json_get_bool(obj, "active", &active)) p->active = active;
    json_get_i64(obj, "created_at", &p->created_at);
    json_get_i64(obj, "updated_at", &p->updated_at);
}

static void parse_order_obj(const char *obj, Order *o)
{
    c_memset(o, 0, sizeof *o);
    json_get_string(obj, "id", o->id, sizeof o->id);
    json_get_string(obj, "status", o->status, sizeof o->status);
    json_get_string(obj, "user_id", o->user_id, sizeof o->user_id);
    json_get_i64(obj, "created_at", &o->created_at);
    json_get_i64(obj, "total_cents", &o->total_cents);
    json_get_i64(obj, "completed_at", &o->completed_at);
}

static void parse_order_item_obj(const char *obj, OrderItem *it)
{
    c_memset(it, 0, sizeof *it);
    json_get_string(obj, "order_id", it->order_id, sizeof it->order_id);
    json_get_string(obj, "product_id", it->product_id, sizeof it->product_id);
    json_get_string(obj, "product_name", it->product_name, sizeof it->product_name);
    json_get_i64(obj, "quantity", &it->quantity);
    json_get_i64(obj, "price_cents", &it->price_cents);
}

static void parse_movement_obj(const char *obj, Movement *m)
{
    c_memset(m, 0, sizeof *m);
    json_get_string(obj, "id", m->id, sizeof m->id);
    json_get_string(obj, "product_id", m->product_id, sizeof m->product_id);
    json_get_i64(obj, "delta", &m->delta);
    json_get_string(obj, "type", m->type, sizeof m->type);
    json_get_string(obj, "user_id", m->user_id, sizeof m->user_id);
    json_get_string(obj, "order_id", m->order_id, sizeof m->order_id);
    json_get_string(obj, "note", m->note, sizeof m->note);
    json_get_i64(obj, "after_quantity", &m->after_quantity);
    json_get_i64(obj, "created_at", &m->created_at);
}

static int parse_rpc_outcome(const char *resp, DbRpcOutcome *out)
{
    c_memset(out, 0, sizeof *out);
    if (!resp || !resp[0]) return 0;
    int ok = 0;
    if (!json_get_bool(resp, "ok", &ok)) return 0;
    out->ok = ok;
    json_get_string(resp, "error", out->error, sizeof out->error);
    if (!json_get_string(resp, "product_id", out->id, sizeof out->id)) {
        if (!json_get_string(resp, "order_id", out->id, sizeof out->id)) {
            json_get_string(resp, "user_id", out->id, sizeof out->id);
        }
    }
    if (!json_get_string(resp, "movement_id", out->secondary_id, sizeof out->secondary_id)) {
        json_get_string(resp, "invitation_id", out->secondary_id, sizeof out->secondary_id);
    }
    if (!json_get_i64(resp, "after_quantity", &out->number_val)) {
        json_get_i64(resp, "total_cents", &out->number_val);
    }
    json_get_i64(resp, "delta", &out->extra_val);
    return 1;
}

static int extract_first_array_object(const char *arr_json, char *obj_buf, size_t obj_cap)
{
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    if (!json_array_next(arr_json, &cursor, &el_start, &el_len)) return 0;
    if (el_len >= obj_cap) el_len = obj_cap - 1;
    c_memcpy(obj_buf, el_start, el_len);
    obj_buf[el_len] = 0;
    return 1;
}

/* --- Users & Auth Repository --- */

int repo_has_admin(int *has_admin_out)
{
    int status = 0;
    char obj[512];
    *has_admin_out = 0;
    if (!db_adapter_request("GET", "/rest/v1/users?role=eq.admin&select=id&limit=1",
                            "", &status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    *has_admin_out = extract_first_array_object(g_resp_buf, obj, sizeof obj);
    return 1;
}

int repo_user_find_by_identity(const char *identity, User *out, int *found_out)
{
    int status = 0;
    char enc[256], obj[2048];
    *found_out = 0;
    url_encode(identity, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?identity=eq.%s&select=*&limit=1", enc);
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    if (extract_first_array_object(g_resp_buf, obj, sizeof obj)) {
        parse_user_obj(obj, out);
        *found_out = 1;
    }
    return 1;
}

int repo_user_find_by_id(const char *id, User *out, int *found_out)
{
    int status = 0;
    char enc[128], obj[2048];
    *found_out = 0;
    url_encode(id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?id=eq.%s&select=*&limit=1", enc);
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    if (extract_first_array_object(g_resp_buf, obj, sizeof obj)) {
        parse_user_obj(obj, out);
        *found_out = 1;
    }
    return 1;
}

int repo_user_list_all(UserList *out)
{
    int status = 0;
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    char obj[2048];
    out->count = 0;
    if (!db_adapter_request("GET", "/rest/v1/users?select=*&order=created_at.asc,id.asc",
                            "", &status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    while (out->count < MAX_LIST_USERS &&
           json_array_next(g_resp_buf, &cursor, &el_start, &el_len)) {
        if (el_len >= sizeof obj) el_len = sizeof obj - 1;
        c_memcpy(obj, el_start, el_len);
        obj[el_len] = 0;
        parse_user_obj(obj, &out->items[out->count++]);
    }
    return 1;
}

int repo_user_create(const char *name, const char *identity, const char *password_hash,
                     const char *role, const char *status, int question,
                     const char *answer_hash, int64_t now_unix, User *created_out)
{
    JsonWriter w;
    int http_status = 0;
    char obj[2048];

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "name", name);
    jw_kv_str(&w, "identity", identity);
    jw_kv_str(&w, "password_hash", password_hash);
    jw_kv_str(&w, "role", role);
    jw_kv_str(&w, "status", status);
    jw_kv_i64(&w, "question", question);
    jw_kv_str(&w, "answer_hash", answer_hash ? answer_hash : "");
    jw_kv_i64(&w, "created_at", now_unix);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/users", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    if (created_out && extract_first_array_object(g_resp_buf, obj, sizeof obj)) {
        parse_user_obj(obj, created_out);
    }
    return 1;
}

int repo_user_update_login_state(const char *user_id, int password_fails, int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    char enc[128];
    url_encode(user_id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_i64(&w, "password_fails", password_fails);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}

int repo_user_update_recovery_state(const char *user_id, int answer_fails, int64_t lock_until,
                                    const char *recovery_token_hash, int64_t recovery_expires_at,
                                    int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    char enc[128];
    url_encode(user_id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_i64(&w, "answer_fails", answer_fails);
    jw_kv_i64(&w, "lock_until", lock_until);
    jw_kv_str(&w, "recovery_token_hash", recovery_token_hash ? recovery_token_hash : "");
    jw_kv_i64(&w, "recovery_expires_at", recovery_expires_at);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}

int repo_user_reset_password(const char *user_id, const char *password_hash, int new_token_version,
                             int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    char enc[128];
    url_encode(user_id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "password_hash", password_hash);
    jw_kv_i64(&w, "password_fails", 0);
    jw_kv_i64(&w, "answer_fails", 0);
    jw_kv_i64(&w, "lock_until", 0);
    jw_kv_str(&w, "recovery_token_hash", "");
    jw_kv_i64(&w, "recovery_expires_at", 0);
    jw_kv_i64(&w, "token_version", new_token_version);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}

int repo_user_update_account_fields(const char *user_id, const char *name, const char *role,
                                    const char *status, int password_fails, int answer_fails,
                                    int64_t lock_until, int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    char enc[128];
    url_encode(user_id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/users?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    if (name && name[0]) jw_kv_str(&w, "name", name);
    if (role && role[0]) jw_kv_str(&w, "role", role);
    if (status && status[0]) jw_kv_str(&w, "status", status);
    jw_kv_i64(&w, "password_fails", password_fails);
    jw_kv_i64(&w, "answer_fails", answer_fails);
    jw_kv_i64(&w, "lock_until", lock_until);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}

int repo_user_set_access(const char *user_id, const char *expected_role, const char *new_role,
                         unsigned grants, int64_t now, int *matched_out)
{
    JsonWriter w;
    int status;
    char enc[128], role[48], obj[128];
    *matched_out = 0;
    url_encode(user_id, enc, sizeof enc);
    url_encode(expected_role, role, sizeof role);
    c_snprintf(g_path_buf, sizeof g_path_buf,
               "/rest/v1/users?id=eq.%s&role=eq.%s&status=eq.active&select=id", enc, role);
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    if (new_role) jw_kv_str(&w, "role", new_role);
    jw_kv_i64(&w, "permission_grants", grants);
    jw_kv_i64(&w, "updated_at", now);
    jw_obj_end(&w);
    if (!db_adapter_request("PATCH", g_path_buf, g_body_buf, &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    *matched_out = extract_first_array_object(g_resp_buf, obj, sizeof obj);
    return 1;
}

int repo_adjustment_requests(const char *requester, StockAdjustmentRequestList *out)
{
    int status;
    char encoded[96], filter[144] = "", obj[1200];
    const char *item;
    size_t cursor = 0, len;
    out->count = 0;
    if (requester) {
        url_encode(requester, encoded, sizeof encoded);
        c_snprintf(filter, sizeof filter, "requested_by=eq.%s&", encoded);
    }
    c_snprintf(g_path_buf, sizeof g_path_buf,
               "/rest/v1/stock_adjustment_requests?%sselect=*&order=reviewed_at.desc.nullsfirst,created_at.desc,id.desc&limit=%d",
               filter, MAX_ADJUSTMENT_REQUESTS);
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    while (out->count < MAX_ADJUSTMENT_REQUESTS && json_array_next(g_resp_buf, &cursor, &item, &len)) {
        if (len >= sizeof obj) return 0;
        c_memcpy(obj, item, len);
        obj[len] = 0;
        StockAdjustmentRequest *row = &out->items[out->count++];
        c_memset(row, 0, sizeof *row);
        json_get_i64(obj, "id", &row->id);
        json_get_string(obj, "product_id", row->product_id, sizeof row->product_id);
        json_get_string(obj, "requested_by", row->requested_by, sizeof row->requested_by);
        json_get_string(obj, "reviewed_by", row->reviewed_by, sizeof row->reviewed_by);
        json_get_string(obj, "status", row->status, sizeof row->status);
        json_get_string(obj, "note", row->note, sizeof row->note);
        json_get_i64(obj, "expected_quantity", &row->expected_quantity);
        json_get_i64(obj, "counted_quantity", &row->counted_quantity);
        json_get_i64(obj, "created_at", &row->created_at);
        json_get_i64(obj, "reviewed_at", &row->reviewed_at);
    }
    return 1;
}

int repo_adjustment_request_create(const StockAdjustmentRequest *request, int *status)
{
    JsonWriter w;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "product_id", request->product_id);
    jw_kv_str(&w, "requested_by", request->requested_by);
    jw_kv_i64(&w, "expected_quantity", request->expected_quantity);
    jw_kv_i64(&w, "counted_quantity", request->counted_quantity);
    jw_kv_str(&w, "note", request->note);
    jw_kv_i64(&w, "created_at", request->created_at);
    jw_obj_end(&w);
    return db_adapter_request("POST", "/rest/v1/stock_adjustment_requests", g_body_buf,
                              status, g_resp_buf, sizeof g_resp_buf);
}

int repo_adjustment_request_review(int64_t id, const char *reviewer, int approve,
                                   int64_t now, DbRpcOutcome *out)
{
    JsonWriter w;
    int status;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_i64(&w, "p_request_id", id);
    jw_kv_str(&w, "p_reviewer_id", reviewer);
    jw_kv_bool(&w, "p_approve", approve);
    jw_kv_i64(&w, "p_now", now);
    jw_obj_end(&w);
    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_review_stock_adjustment", g_body_buf,
                            &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    return parse_rpc_outcome(g_resp_buf, out);
}

int repo_invitation_create(const char *name, const char *identity, const char *code_hash,
                           const char *role, const char *invited_by, int64_t now_unix,
                           DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_name", name);
    jw_kv_str(&w, "p_identity", identity);
    jw_kv_str(&w, "p_code_hash", code_hash);
    jw_kv_str(&w, "p_role", role);
    jw_kv_str(&w, "p_invited_by", invited_by);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_create_invitation", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_invitation_accept(const char *user_id, const char *password_hash, int question,
                           const char *answer_hash, int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_user_id", user_id);
    jw_kv_str(&w, "p_password_hash", password_hash);
    jw_kv_i64(&w, "p_question", question);
    jw_kv_str(&w, "p_answer_hash", answer_hash);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_accept_invitation", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_audit_log(const char *identity, const char *event_type, int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "identity", identity ? identity : "");
    jw_kv_str(&w, "event_type", event_type ? event_type : "");
    jw_kv_i64(&w, "created_at", now_unix);
    jw_obj_end(&w);
    return db_adapter_request("POST", "/rest/v1/auth_audit_logs", g_body_buf,
                              &http_status, g_resp_buf, sizeof g_resp_buf);
}

/* --- Products Repository --- */

int repo_product_list_active(ProductList *out)
{
    int status = 0;
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    char obj[1024];
    out->count = 0;
    if (!db_adapter_request("GET", "/rest/v1/products?active=eq.true&select=*&order=id.asc",
                            "", &status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    while (out->count < MAX_LIST_PRODUCTS &&
           json_array_next(g_resp_buf, &cursor, &el_start, &el_len)) {
        if (el_len >= sizeof obj) el_len = sizeof obj - 1;
        c_memcpy(obj, el_start, el_len);
        obj[el_len] = 0;
        parse_product_obj(obj, &out->items[out->count++]);
    }
    return 1;
}

int repo_product_find_by_id(const char *id, Product *out, int *found_out)
{
    int status = 0;
    char enc[192], obj[1024];
    *found_out = 0;
    url_encode(id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/products?id=eq.%s&select=*&limit=1", enc);
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    if (extract_first_array_object(g_resp_buf, obj, sizeof obj)) {
        parse_product_obj(obj, out);
        *found_out = 1;
    }
    return 1;
}

int repo_product_create(const char *id, const char *name, const char *category,
                        int64_t price_cents, int64_t quantity, const char *user_id,
                        int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_id", id);
    jw_kv_str(&w, "p_name", name);
    jw_kv_str(&w, "p_category", category);
    jw_kv_i64(&w, "p_price_cents", price_cents);
    jw_kv_i64(&w, "p_quantity", quantity);
    jw_kv_str(&w, "p_user_id", user_id);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_create_product", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_product_update(const char *id, const char *name, const char *category,
                        int64_t price_cents, int64_t now_unix)
{
    JsonWriter w;
    int http_status = 0;
    char enc[192];
    url_encode(id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/products?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "name", name);
    jw_kv_str(&w, "category", category);
    jw_kv_i64(&w, "price_cents", price_cents);
    jw_kv_i64(&w, "updated_at", now_unix);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}

int repo_product_delete(const char *id, int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_product_id", id);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_delete_product", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

/* --- Inventory Repository --- */

int repo_stock_receive(const char *product_id, int64_t amount, const char *user_id,
                       const char *note, int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_product_id", product_id);
    jw_kv_i64(&w, "p_amount", amount);
    jw_kv_str(&w, "p_user_id", user_id);
    jw_kv_str(&w, "p_note", note);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_receive_stock", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_stock_adjust(const char *product_id, int64_t new_quantity, const char *user_id,
                      const char *note, int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_product_id", product_id);
    jw_kv_i64(&w, "p_new_qty", new_quantity);
    jw_kv_str(&w, "p_user_id", user_id);
    jw_kv_str(&w, "p_note", note);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_adjust_stock", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

/* --- Orders & Sales Repository --- */

int repo_order_create_draft(const char *user_id, const char *items_json_array,
                            int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_user_id", user_id);
    jw_key(&w, "p_items_json");
    jw_raw(&w, items_json_array);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_create_draft_order", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_order_complete(const char *order_id, const char *actor_id, const char *actor_role,
                        int64_t now_unix, DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_order_id", order_id);
    jw_kv_str(&w, "p_actor_id", actor_id);
    jw_kv_str(&w, "p_actor_role", actor_role);
    jw_kv_i64(&w, "p_now", now_unix);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_complete_sale", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_order_cancel(const char *order_id, const char *actor_id, const char *actor_role,
                      DbRpcOutcome *outcome)
{
    JsonWriter w;
    int http_status = 0;
    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "p_order_id", order_id);
    jw_kv_str(&w, "p_actor_id", actor_id);
    jw_kv_str(&w, "p_actor_role", actor_role);
    jw_obj_end(&w);

    if (!db_adapter_request("POST", "/rest/v1/rpc/rpc_cancel_sale", g_body_buf,
                            &http_status, g_resp_buf, sizeof g_resp_buf)) {
        return 0;
    }
    return parse_rpc_outcome(g_resp_buf, outcome);
}

int repo_order_list(const char *filter_user_id, OrderList *out)
{
    int status = 0;
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    char obj[1024], enc[128];
    out->count = 0;
    if (filter_user_id && filter_user_id[0]) {
        url_encode(filter_user_id, enc, sizeof enc);
        c_snprintf(g_path_buf, sizeof g_path_buf,
                   "/rest/v1/orders?user_id=eq.%s&select=*&order=created_at.desc,id.desc", enc);
    } else {
        c_strcpy(g_path_buf, sizeof g_path_buf,
                 "/rest/v1/orders?select=*&order=created_at.desc,id.desc");
    }
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    while (out->count < MAX_LIST_ORDERS &&
           json_array_next(g_resp_buf, &cursor, &el_start, &el_len)) {
        if (el_len >= sizeof obj) el_len = sizeof obj - 1;
        c_memcpy(obj, el_start, el_len);
        obj[el_len] = 0;
        parse_order_obj(obj, &out->items[out->count++]);
    }
    return 1;
}

int repo_order_items_list(const char *filter_order_id, OrderItemList *out)
{
    int status = 0;
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    char obj[1024], enc[128];
    out->count = 0;
    if (filter_order_id && filter_order_id[0]) {
        url_encode(filter_order_id, enc, sizeof enc);
        c_snprintf(g_path_buf, sizeof g_path_buf,
                   "/rest/v1/order_items?order_id=eq.%s&select=*&order=id.asc", enc);
    } else {
        c_strcpy(g_path_buf, sizeof g_path_buf, "/rest/v1/order_items?select=*&order=id.asc");
    }
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    while (out->count < MAX_LIST_ITEMS &&
           json_array_next(g_resp_buf, &cursor, &el_start, &el_len)) {
        if (el_len >= sizeof obj) el_len = sizeof obj - 1;
        c_memcpy(obj, el_start, el_len);
        obj[el_len] = 0;
        parse_order_item_obj(obj, &out->items[out->count++]);
    }
    return 1;
}

/* --- Stock Movements Repository --- */

int repo_movement_list(const char *filter_user_id, MovementList *out)
{
    int status = 0;
    size_t cursor = 0, el_len = 0;
    const char *el_start = NULL;
    char obj[1024], enc[128];
    out->count = 0;
    if (filter_user_id && filter_user_id[0]) {
        url_encode(filter_user_id, enc, sizeof enc);
        c_snprintf(g_path_buf, sizeof g_path_buf,
                   "/rest/v1/stock_movements?user_id=eq.%s&select=*&order=created_at.desc,id.desc", enc);
    } else {
        c_strcpy(g_path_buf, sizeof g_path_buf,
                 "/rest/v1/stock_movements?select=*&order=created_at.desc,id.desc");
    }
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    while (out->count < MAX_LIST_MOVES &&
           json_array_next(g_resp_buf, &cursor, &el_start, &el_len)) {
        if (el_len >= sizeof obj) el_len = sizeof obj - 1;
        c_memcpy(obj, el_start, el_len);
        obj[el_len] = 0;
        parse_movement_obj(obj, &out->items[out->count++]);
    }
    return 1;
}

int repo_movement_find_by_id(const char *id, Movement *out, int *found_out)
{
    int status = 0;
    char enc[128], obj[1024];
    *found_out = 0;
    url_encode(id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/stock_movements?id=eq.%s&select=*&limit=1", enc);
    if (!db_adapter_request("GET", g_path_buf, "", &status, g_resp_buf, sizeof g_resp_buf)) return 0;
    if (extract_first_array_object(g_resp_buf, obj, sizeof obj)) {
        parse_movement_obj(obj, out);
        *found_out = 1;
    }
    return 1;
}

int repo_movement_update_note(const char *id, const char *note)
{
    JsonWriter w;
    int http_status = 0;
    char enc[128];
    url_encode(id, enc, sizeof enc);
    c_snprintf(g_path_buf, sizeof g_path_buf, "/rest/v1/stock_movements?id=eq.%s", enc);

    jw_init(&w, g_body_buf, sizeof g_body_buf);
    jw_obj_begin(&w);
    jw_kv_str(&w, "note", note);
    jw_obj_end(&w);

    return db_adapter_request("PATCH", g_path_buf, g_body_buf, &http_status, g_resp_buf, sizeof g_resp_buf);
}
