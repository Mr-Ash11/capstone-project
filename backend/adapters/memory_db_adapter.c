/*
 * MODULE: IN-MEMORY POSTGRESQL / SUPABASE ADAPTER IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Simulates Supabase PostgREST queries/mutations and RPC transactions
 * against a deterministic in-memory MemoryDatabase struct for tests.
 */
#include "backend/adapters/memory_db_adapter.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/common/json.h"

void memory_db_init(MemoryDatabase *mdb)
{
    c_memset(mdb, 0, sizeof *mdb);
    mdb->seq_user = 1;
    mdb->seq_inv = 1;
    mdb->seq_order = 1;
    mdb->seq_move = 1;
}

void memory_db_set_fail_mode(MemoryDatabase *mdb, int fail)
{
    mdb->force_db_failure = fail ? 1 : 0;
}

static void url_decode(const char *src, char *dst, size_t cap)
{
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < cap; ++i) {
        if (src[i] == '%' && src[i + 1] && src[i + 2]) {
            char h1 = src[i + 1], h2 = src[i + 2];
            int v1 = (h1 >= '0' && h1 <= '9') ? h1 - '0' : (c_tolower(h1) - 'a' + 10);
            int v2 = (h2 >= '0' && h2 <= '9') ? h2 - '0' : (c_tolower(h2) - 'a' + 10);
            if (v1 >= 0 && v1 < 16 && v2 >= 0 && v2 < 16) {
                dst[j++] = (char)((v1 << 4) | v2);
                i += 2;
                continue;
            }
        }
        dst[j++] = src[i];
    }
    dst[j] = 0;
}

static int extract_eq_param(const char *path, const char *key, char *out, size_t cap)
{
    char needle[64];
    c_snprintf(needle, sizeof needle, "%s=eq.", key);
    const char *p = c_strstr(path, needle);
    if (!p) return 0;
    p += c_strlen(needle);
    char enc[256];
    size_t i = 0;
    while (p[i] && p[i] != '&' && i + 1 < sizeof enc) {
        enc[i] = p[i];
        i++;
    }
    enc[i] = 0;
    url_decode(enc, out, cap);
    return 1;
}

static void write_user_json(JsonWriter *w, const User *u)
{
    jw_obj_begin(w);
    jw_kv_str(w, "id", u->id);
    jw_kv_str(w, "name", u->name);
    jw_kv_str(w, "identity", u->identity);
    jw_kv_str(w, "password_hash", u->password_hash);
    jw_kv_str(w, "role", u->role);
    jw_kv_str(w, "status", u->status);
    jw_kv_i64(w, "question", u->question);
    jw_kv_str(w, "answer_hash", u->answer_hash);
    jw_kv_i64(w, "password_fails", u->password_fails);
    jw_kv_i64(w, "answer_fails", u->answer_fails);
    jw_kv_i64(w, "lock_until", u->lock_until);
    jw_kv_str(w, "recovery_token_hash", u->recovery_token_hash);
    jw_kv_i64(w, "recovery_expires_at", u->recovery_expires_at);
    jw_kv_i64(w, "token_version", u->token_version);
    jw_kv_i64(w, "permission_grants", u->permission_grants);
    jw_kv_i64(w, "created_at", u->created_at);
    jw_kv_i64(w, "updated_at", u->updated_at);
    jw_obj_end(w);
}

static void write_product_json(JsonWriter *w, const Product *p)
{
    jw_obj_begin(w);
    jw_kv_str(w, "id", p->id);
    jw_kv_str(w, "name", p->name);
    jw_kv_str(w, "category", p->category);
    jw_kv_i64(w, "quantity", p->quantity);
    jw_kv_i64(w, "price_cents", p->price_cents);
    jw_kv_bool(w, "active", p->active);
    jw_kv_i64(w, "created_at", p->created_at);
    jw_kv_i64(w, "updated_at", p->updated_at);
    jw_obj_end(w);
}

static int find_prod(MemoryDatabase *mdb, const char *id)
{
    for (int i = 0; i < mdb->product_count; ++i) {
        if (c_strcmp(mdb->products[i].id, id) == 0) return i;
    }
    return -1;
}

static int find_user(MemoryDatabase *mdb, const char *id)
{
    for (int i = 0; i < mdb->user_count; ++i) {
        if (c_strcmp(mdb->users[i].id, id) == 0) return i;
    }
    return -1;
}

int memory_db_transport(const char *method,
                        const char *path,
                        const char *body,
                        int *http_status_out,
                        char *resp_out,
                        size_t resp_cap,
                        void *user_data)
{
    MemoryDatabase *mdb = (MemoryDatabase *)user_data;
    JsonWriter w;
    char filter[256];

    if (!mdb || mdb->force_db_failure) {
        *http_status_out = 503;
        c_strcpy(resp_out, resp_cap, "{\"error\":\"Simulated database failure\"}");
        return 0;
    }

    jw_init(&w, resp_out, resp_cap);

    /* --- USERS --- */
    if (c_strncmp(path, "/rest/v1/users", 14) == 0) {
        if (c_strcmp(method, "GET") == 0) {
            jw_arr_begin(&w);
            if (extract_eq_param(path, "role", filter, sizeof filter)) {
                for (int i = 0; i < mdb->user_count; ++i) {
                    if (c_strcmp(mdb->users[i].role, filter) == 0) {
                        write_user_json(&w, &mdb->users[i]);
                        break;
                    }
                }
            } else if (extract_eq_param(path, "identity", filter, sizeof filter)) {
                for (int i = 0; i < mdb->user_count; ++i) {
                    if (c_strcmp(mdb->users[i].identity, filter) == 0) {
                        write_user_json(&w, &mdb->users[i]);
                        break;
                    }
                }
            } else if (extract_eq_param(path, "id", filter, sizeof filter)) {
                int idx = find_user(mdb, filter);
                if (idx >= 0) write_user_json(&w, &mdb->users[idx]);
            } else {
                for (int i = 0; i < mdb->user_count; ++i) write_user_json(&w, &mdb->users[i]);
            }
            jw_arr_end(&w);
            *http_status_out = 200;
            return 1;
        }
        if (c_strcmp(method, "POST") == 0) {
            User u;
            c_memset(&u, 0, sizeof u);
            c_snprintf(u.id, sizeof u.id, "U%d", mdb->seq_user++);
            json_get_string(body, "name", u.name, sizeof u.name);
            json_get_string(body, "identity", u.identity, sizeof u.identity);
            json_get_string(body, "password_hash", u.password_hash, sizeof u.password_hash);
            json_get_string(body, "role", u.role, sizeof u.role);
            json_get_string(body, "status", u.status, sizeof u.status);
            int64_t q = -1;
            if (json_get_i64(body, "question", &q)) u.question = (int)q;
            json_get_string(body, "answer_hash", u.answer_hash, sizeof u.answer_hash);
            u.token_version = 1;
            json_get_i64(body, "created_at", &u.created_at);
            json_get_i64(body, "updated_at", &u.updated_at);
            mdb->users[mdb->user_count++] = u;
            jw_arr_begin(&w);
            write_user_json(&w, &u);
            jw_arr_end(&w);
            *http_status_out = 201;
            return 1;
        }
        if (c_strcmp(method, "PATCH") == 0 && extract_eq_param(path, "id", filter, sizeof filter)) {
            int idx = find_user(mdb, filter);
            if (idx < 0) { *http_status_out = 404; return 0; }
            User *u = &mdb->users[idx];
            char tmp[256], role_filter[16], status_filter[16];
            if ((extract_eq_param(path, "role", role_filter, sizeof role_filter) && c_strcmp(u->role, role_filter) != 0) ||
                (extract_eq_param(path, "status", status_filter, sizeof status_filter) && c_strcmp(u->status, status_filter) != 0)) {
                c_strcpy(resp_out, resp_cap, "[]");
                *http_status_out = 200;
                return 1;
            }
            int64_t iv = 0;
            if (json_get_string(body, "name", tmp, sizeof tmp) && tmp[0]) c_strcpy(u->name, sizeof u->name, tmp);
            if (json_get_string(body, "role", tmp, sizeof tmp) && tmp[0]) c_strcpy(u->role, sizeof u->role, tmp);
            if (json_get_string(body, "status", tmp, sizeof tmp) && tmp[0]) c_strcpy(u->status, sizeof u->status, tmp);
            if (json_get_string(body, "password_hash", tmp, sizeof tmp) && tmp[0]) c_strcpy(u->password_hash, sizeof u->password_hash, tmp);
            if (json_get_string(body, "recovery_token_hash", tmp, sizeof tmp)) c_strcpy(u->recovery_token_hash, sizeof u->recovery_token_hash, tmp);
            if (json_get_i64(body, "password_fails", &iv)) u->password_fails = (int)iv;
            if (json_get_i64(body, "answer_fails", &iv)) u->answer_fails = (int)iv;
            if (json_get_i64(body, "lock_until", &iv)) u->lock_until = iv;
            if (json_get_i64(body, "recovery_expires_at", &iv)) u->recovery_expires_at = iv;
            if (json_get_i64(body, "token_version", &iv)) u->token_version = (int)iv;
            if (json_get_i64(body, "permission_grants", &iv)) u->permission_grants = (unsigned)iv;
            if (json_get_i64(body, "updated_at", &iv)) u->updated_at = iv;
            jw_arr_begin(&w);
            write_user_json(&w, u);
            jw_arr_end(&w);
            *http_status_out = 200;
            return 1;
        }
    }

    /* --- PRODUCTS --- */
    if (c_strncmp(path, "/rest/v1/products", 17) == 0) {
        if (c_strcmp(method, "GET") == 0) {
            jw_arr_begin(&w);
            if (extract_eq_param(path, "id", filter, sizeof filter)) {
                int idx = find_prod(mdb, filter);
                if (idx >= 0) write_product_json(&w, &mdb->products[idx]);
            } else {
                int only_active = (c_strstr(path, "active=eq.true") != NULL);
                for (int i = 0; i < mdb->product_count; ++i) {
                    if (only_active && !mdb->products[i].active) continue;
                    write_product_json(&w, &mdb->products[i]);
                }
            }
            jw_arr_end(&w);
            *http_status_out = 200;
            return 1;
        }
        if (c_strcmp(method, "PATCH") == 0 && extract_eq_param(path, "id", filter, sizeof filter)) {
            int idx = find_prod(mdb, filter);
            if (idx < 0) { *http_status_out = 404; return 0; }
            Product *p = &mdb->products[idx];
            char tmp[128];
            int64_t iv = 0;
            if (json_get_string(body, "name", tmp, sizeof tmp)) c_strcpy(p->name, sizeof p->name, tmp);
            if (json_get_string(body, "category", tmp, sizeof tmp)) c_strcpy(p->category, sizeof p->category, tmp);
            if (json_get_i64(body, "price_cents", &iv)) p->price_cents = iv;
            if (json_get_i64(body, "updated_at", &iv)) p->updated_at = iv;
            jw_arr_begin(&w);
            write_product_json(&w, p);
            jw_arr_end(&w);
            *http_status_out = 200;
            return 1;
        }
    }

    /* --- ORDERS & ORDER ITEMS --- */
    if (c_strncmp(path, "/rest/v1/orders", 15) == 0 && c_strcmp(method, "GET") == 0) {
        int has_uid = extract_eq_param(path, "user_id", filter, sizeof filter);
        jw_arr_begin(&w);
        for (int i = mdb->order_count - 1; i >= 0; --i) {
            const Order *o = &mdb->orders[i];
            if (has_uid && c_strcmp(o->user_id, filter) != 0) continue;
            jw_obj_begin(&w);
            jw_kv_str(&w, "id", o->id);
            jw_kv_str(&w, "status", o->status);
            jw_kv_str(&w, "user_id", o->user_id);
            jw_kv_i64(&w, "created_at", o->created_at);
            jw_kv_i64(&w, "total_cents", o->total_cents);
            jw_kv_i64(&w, "completed_at", o->completed_at);
            jw_obj_end(&w);
        }
        jw_arr_end(&w);
        *http_status_out = 200;
        return 1;
    }

    if (c_strncmp(path, "/rest/v1/order_items", 20) == 0 && c_strcmp(method, "GET") == 0) {
        int has_oid = extract_eq_param(path, "order_id", filter, sizeof filter);
        jw_arr_begin(&w);
        for (int i = 0; i < mdb->item_count; ++i) {
            const OrderItem *it = &mdb->items[i];
            if (has_oid && c_strcmp(it->order_id, filter) != 0) continue;
            jw_obj_begin(&w);
            jw_kv_str(&w, "order_id", it->order_id);
            jw_kv_str(&w, "product_id", it->product_id);
            jw_kv_str(&w, "product_name", it->product_name);
            jw_kv_i64(&w, "quantity", it->quantity);
            jw_kv_i64(&w, "price_cents", it->price_cents);
            jw_obj_end(&w);
        }
        jw_arr_end(&w);
        *http_status_out = 200;
        return 1;
    }

    /* --- STOCK MOVEMENTS --- */
    if (c_strncmp(path, "/rest/v1/stock_movements", 24) == 0) {
        if (c_strcmp(method, "GET") == 0) {
            int has_id = extract_eq_param(path, "id", filter, sizeof filter);
            char ufilter[64];
            int has_uid = extract_eq_param(path, "user_id", ufilter, sizeof ufilter);
            jw_arr_begin(&w);
            for (int i = mdb->move_count - 1; i >= 0; --i) {
                const Movement *m = &mdb->moves[i];
                if (has_id && c_strcmp(m->id, filter) != 0) continue;
                if (has_uid && c_strcmp(m->user_id, ufilter) != 0) continue;
                jw_obj_begin(&w);
                jw_kv_str(&w, "id", m->id);
                jw_kv_str(&w, "product_id", m->product_id);
                jw_kv_i64(&w, "delta", m->delta);
                jw_kv_str(&w, "type", m->type);
                jw_kv_str(&w, "user_id", m->user_id);
                jw_kv_str(&w, "order_id", m->order_id);
                jw_kv_str(&w, "note", m->note);
                jw_kv_i64(&w, "after_quantity", m->after_quantity);
                jw_kv_i64(&w, "created_at", m->created_at);
                jw_obj_end(&w);
            }
            jw_arr_end(&w);
            *http_status_out = 200;
            return 1;
        }
        if (c_strcmp(method, "PATCH") == 0 && extract_eq_param(path, "id", filter, sizeof filter)) {
            for (int i = 0; i < mdb->move_count; ++i) {
                if (c_strcmp(mdb->moves[i].id, filter) == 0) {
                    json_get_string(body, "note", mdb->moves[i].note, sizeof mdb->moves[i].note);
                    *http_status_out = 200;
                    c_strcpy(resp_out, resp_cap, "[]");
                    return 1;
                }
            }
            *http_status_out = 404;
            return 0;
        }
    }

    /* --- AUDIT LOGS --- */
    if (c_strncmp(path, "/rest/v1/auth_audit_logs", 24) == 0 && c_strcmp(method, "POST") == 0) {
        *http_status_out = 201;
        c_strcpy(resp_out, resp_cap, "[]");
        return 1;
    }

    /* --- RPC FUNCTIONS --- */
    if (c_strcmp(path, "/rest/v1/rpc/rpc_create_product") == 0) {
        char id[68], name[84], cat[64], uid[24];
        int64_t price = 0, qty = 0, now = 0;
        json_get_string(body, "p_id", id, sizeof id);
        json_get_string(body, "p_name", name, sizeof name);
        json_get_string(body, "p_category", cat, sizeof cat);
        json_get_i64(body, "p_price_cents", &price);
        json_get_i64(body, "p_quantity", &qty);
        json_get_string(body, "p_user_id", uid, sizeof uid);
        json_get_i64(body, "p_now", &now);
        if (find_prod(mdb, id) >= 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Product ID already exists."); jw_obj_end(&w);
        } else {
            Product *p = &mdb->products[mdb->product_count++];
            c_memset(p, 0, sizeof *p);
            c_strcpy(p->id, sizeof p->id, id);
            c_strcpy(p->name, sizeof p->name, name);
            c_strcpy(p->category, sizeof p->category, cat);
            p->price_cents = price; p->quantity = qty; p->active = 1; p->created_at = now; p->updated_at = now;
            char mid[24] = "";
            if (qty > 0) {
                Movement *m = &mdb->moves[mdb->move_count++];
                c_memset(m, 0, sizeof *m);
                c_snprintf(m->id, sizeof m->id, "M%d", mdb->seq_move++);
                c_strcpy(m->product_id, sizeof m->product_id, id);
                m->delta = qty; c_strcpy(m->type, sizeof m->type, "receipt");
                c_strcpy(m->user_id, sizeof m->user_id, uid);
                c_strcpy(m->note, sizeof m->note, "Initial stock");
                m->after_quantity = qty; m->created_at = now;
                c_strcpy(mid, sizeof mid, m->id);
            }
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_str(&w, "product_id", id); jw_kv_str(&w, "movement_id", mid); jw_obj_end(&w);
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_receive_stock") == 0) {
        char id[68], uid[24], note[204];
        int64_t amt = 0, now = 0;
        json_get_string(body, "p_product_id", id, sizeof id);
        json_get_i64(body, "p_amount", &amt);
        json_get_string(body, "p_user_id", uid, sizeof uid);
        json_get_string(body, "p_note", note, sizeof note);
        json_get_i64(body, "p_now", &now);
        int idx = find_prod(mdb, id);
        if (idx < 0 || !mdb->products[idx].active) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Product not found."); jw_obj_end(&w);
        } else {
            Product *p = &mdb->products[idx];
            if (amt < 1 || p->quantity > MAX_QUANTITY - amt ||
                (p->price_cents > 0 && p->quantity + amt > MAX_PRODUCT_VALUE / p->price_cents)) {
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Quantity or value exceeds limit."); jw_obj_end(&w);
            } else {
                p->quantity += amt; p->updated_at = now;
                Movement *m = &mdb->moves[mdb->move_count++];
                c_memset(m, 0, sizeof *m);
                c_snprintf(m->id, sizeof m->id, "M%d", mdb->seq_move++);
                c_strcpy(m->product_id, sizeof m->product_id, id);
                m->delta = amt; c_strcpy(m->type, sizeof m->type, "receipt");
                c_strcpy(m->user_id, sizeof m->user_id, uid);
                c_strcpy(m->note, sizeof m->note, note);
                m->after_quantity = p->quantity; m->created_at = now;
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_i64(&w, "after_quantity", p->quantity); jw_kv_str(&w, "movement_id", m->id); jw_obj_end(&w);
            }
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_adjust_stock") == 0) {
        char id[68], uid[24], note[204];
        int64_t new_qty = 0, now = 0;
        json_get_string(body, "p_product_id", id, sizeof id);
        json_get_i64(body, "p_new_qty", &new_qty);
        json_get_string(body, "p_user_id", uid, sizeof uid);
        json_get_string(body, "p_note", note, sizeof note);
        json_get_i64(body, "p_now", &now);
        int idx = find_prod(mdb, id);
        if (idx < 0 || !mdb->products[idx].active) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Product not found."); jw_obj_end(&w);
        } else {
            Product *p = &mdb->products[idx];
            if (p->price_cents > 0 && new_qty > MAX_PRODUCT_VALUE / p->price_cents) {
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Value exceeds limit."); jw_obj_end(&w);
            } else {
                int64_t delta = new_qty - p->quantity;
                p->quantity = new_qty; p->updated_at = now;
                char mid[24] = "";
                if (delta != 0) {
                    Movement *m = &mdb->moves[mdb->move_count++];
                    c_memset(m, 0, sizeof *m);
                    c_snprintf(m->id, sizeof m->id, "M%d", mdb->seq_move++);
                    c_strcpy(m->product_id, sizeof m->product_id, id);
                    m->delta = delta; c_strcpy(m->type, sizeof m->type, "adjustment");
                    c_strcpy(m->user_id, sizeof m->user_id, uid);
                    c_strcpy(m->note, sizeof m->note, note);
                    m->after_quantity = new_qty; m->created_at = now;
                    c_strcpy(mid, sizeof mid, m->id);
                }
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_i64(&w, "delta", delta); jw_kv_i64(&w, "after_quantity", new_qty); jw_kv_str(&w, "movement_id", mid); jw_obj_end(&w);
            }
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_delete_product") == 0) {
        char id[68];
        int64_t now = 0;
        json_get_string(body, "p_product_id", id, sizeof id);
        json_get_i64(body, "p_now", &now);
        int idx = find_prod(mdb, id);
        int in_draft = 0;
        for (int i = 0; i < mdb->item_count; ++i) {
            if (c_strcmp(mdb->items[i].product_id, id) == 0) {
                for (int o = 0; o < mdb->order_count; ++o) {
                    if (c_strcmp(mdb->orders[o].id, mdb->items[i].order_id) == 0 &&
                        c_strcmp(mdb->orders[o].status, "draft") == 0) in_draft = 1;
                }
            }
        }
        if (idx < 0 || !mdb->products[idx].active) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Product not found."); jw_obj_end(&w);
        } else if (mdb->products[idx].quantity != 0 || in_draft) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Product must have zero stock and no draft orders before deletion."); jw_obj_end(&w);
        } else {
            mdb->products[idx].active = 0; mdb->products[idx].updated_at = now;
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_obj_end(&w);
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_create_draft_order") == 0) {
        char uid[24];
        int64_t now = 0, total = 0;
        const char *arr_start = NULL;
        size_t arr_len = 0, cursor = 0, el_len = 0;
        const char *el_start = NULL;
        json_get_string(body, "p_user_id", uid, sizeof uid);
        json_get_i64(body, "p_now", &now);
        json_get_raw(body, "p_items_json", &arr_start, &arr_len);

        Order *o = &mdb->orders[mdb->order_count];
        c_memset(o, 0, sizeof *o);
        c_snprintf(o->id, sizeof o->id, "O%d", mdb->seq_order++);
        c_strcpy(o->status, sizeof o->status, "draft");
        c_strcpy(o->user_id, sizeof o->user_id, uid);
        o->created_at = now;

        int first_item = mdb->item_count;
        int valid = (arr_start != NULL);
        while (valid && json_array_next(arr_start, &cursor, &el_start, &el_len)) {
            char obj[256], pid[68];
            int64_t qty = 0;
            if (el_len >= sizeof obj) el_len = sizeof obj - 1;
            c_memcpy(obj, el_start, el_len);
            obj[el_len] = 0;
            json_get_string(obj, "product_id", pid, sizeof pid);
            json_get_i64(obj, "quantity", &qty);
            int p = find_prod(mdb, pid);
            if (p < 0 || !mdb->products[p].active || qty < 1 || qty > mdb->products[p].quantity) {
                valid = 0; break;
            }
            OrderItem *it = &mdb->items[mdb->item_count++];
            c_memset(it, 0, sizeof *it);
            c_strcpy(it->order_id, sizeof it->order_id, o->id);
            c_strcpy(it->product_id, sizeof it->product_id, mdb->products[p].id);
            c_strcpy(it->product_name, sizeof it->product_name, mdb->products[p].name);
            it->quantity = qty;
            it->price_cents = mdb->products[p].price_cents;
            total += qty * it->price_cents;
        }
        if (!valid || mdb->item_count == first_item) {
            mdb->item_count = first_item;
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Use 1-20 distinct active products with positive quantities within current stock."); jw_obj_end(&w);
        } else {
            o->total_cents = total;
            mdb->order_count++;
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_str(&w, "order_id", o->id); jw_kv_i64(&w, "total_cents", total); jw_obj_end(&w);
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_complete_sale") == 0) {
        char oid[24], aid[24], role[16];
        int64_t now = 0;
        json_get_string(body, "p_order_id", oid, sizeof oid);
        json_get_string(body, "p_actor_id", aid, sizeof aid);
        json_get_string(body, "p_actor_role", role, sizeof role);
        json_get_i64(body, "p_now", &now);

        int oidx = -1;
        for (int i = 0; i < mdb->order_count; ++i) if (c_strcmp(mdb->orders[i].id, oid) == 0) oidx = i;
        if (oidx < 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Order not found."); jw_obj_end(&w);
        } else if (c_strcmp(role, "staff") == 0 && c_strcmp(mdb->orders[oidx].user_id, aid) != 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Permission denied for this order."); jw_obj_end(&w);
        } else if (c_strcmp(mdb->orders[oidx].status, "draft") != 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Only draft orders can be completed or cancelled. This order has already been processed."); jw_obj_end(&w);
        } else {
            int ok_stock = 1;
            for (int i = 0; i < mdb->item_count; ++i) {
                if (c_strcmp(mdb->items[i].order_id, oid) != 0) continue;
                int p = find_prod(mdb, mdb->items[i].product_id);
                if (p < 0 || !mdb->products[p].active || mdb->products[p].quantity < mdb->items[i].quantity) {
                    ok_stock = 0; break;
                }
            }
            if (!ok_stock) {
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Insufficient stock. No stock or order records were changed."); jw_obj_end(&w);
            } else {
                for (int i = 0; i < mdb->item_count; ++i) {
                    if (c_strcmp(mdb->items[i].order_id, oid) != 0) continue;
                    int p = find_prod(mdb, mdb->items[i].product_id);
                    mdb->products[p].quantity -= mdb->items[i].quantity;
                    mdb->products[p].updated_at = now;
                    Movement *m = &mdb->moves[mdb->move_count++];
                    c_memset(m, 0, sizeof *m);
                    c_snprintf(m->id, sizeof m->id, "M%d", mdb->seq_move++);
                    c_strcpy(m->product_id, sizeof m->product_id, mdb->products[p].id);
                    m->delta = -mdb->items[i].quantity;
                    c_strcpy(m->type, sizeof m->type, "sale");
                    c_strcpy(m->user_id, sizeof m->user_id, aid);
                    c_strcpy(m->order_id, sizeof m->order_id, oid);
                    c_strcpy(m->note, sizeof m->note, "Completed sale");
                    m->after_quantity = mdb->products[p].quantity;
                    m->created_at = now;
                }
                c_strcpy(mdb->orders[oidx].status, sizeof mdb->orders[oidx].status, "completed");
                mdb->orders[oidx].completed_at = now;
                jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_str(&w, "order_id", oid); jw_obj_end(&w);
            }
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_cancel_sale") == 0) {
        char oid[24], aid[24], role[16];
        json_get_string(body, "p_order_id", oid, sizeof oid);
        json_get_string(body, "p_actor_id", aid, sizeof aid);
        json_get_string(body, "p_actor_role", role, sizeof role);
        int oidx = -1;
        for (int i = 0; i < mdb->order_count; ++i) if (c_strcmp(mdb->orders[i].id, oid) == 0) oidx = i;
        if (oidx < 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Order not found."); jw_obj_end(&w);
        } else if (c_strcmp(role, "staff") == 0 && c_strcmp(mdb->orders[oidx].user_id, aid) != 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Permission denied for this order."); jw_obj_end(&w);
        } else if (c_strcmp(mdb->orders[oidx].status, "draft") != 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Only draft orders can be completed or cancelled. This order has already been processed."); jw_obj_end(&w);
        } else {
            c_strcpy(mdb->orders[oidx].status, sizeof mdb->orders[oidx].status, "cancelled");
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_str(&w, "order_id", oid); jw_obj_end(&w);
        }
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_create_invitation") == 0) {
        User u;
        MemoryInvitation inv;
        c_memset(&u, 0, sizeof u);
        c_memset(&inv, 0, sizeof inv);
        c_snprintf(u.id, sizeof u.id, "U%d", mdb->seq_user++);
        json_get_string(body, "p_name", u.name, sizeof u.name);
        json_get_string(body, "p_identity", u.identity, sizeof u.identity);
        json_get_string(body, "p_code_hash", u.password_hash, sizeof u.password_hash);
        json_get_string(body, "p_role", u.role, sizeof u.role);
        c_strcpy(u.status, sizeof u.status, "invited");
        u.question = -1; u.token_version = 1;
        json_get_i64(body, "p_now", &u.created_at);
        u.updated_at = u.created_at;
        mdb->users[mdb->user_count++] = u;

        c_snprintf(inv.id, sizeof inv.id, "INV%d", mdb->seq_inv++);
        c_strcpy(inv.user_id, sizeof inv.user_id, u.id);
        json_get_string(body, "p_invited_by", inv.invited_by, sizeof inv.invited_by);
        c_strcpy(inv.code_hash, sizeof inv.code_hash, u.password_hash);
        c_strcpy(inv.role, sizeof inv.role, u.role);
        c_strcpy(inv.status, sizeof inv.status, "pending");
        inv.created_at = u.created_at;
        mdb->invitations[mdb->invitation_count++] = inv;

        jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_kv_str(&w, "user_id", u.id); jw_kv_str(&w, "invitation_id", inv.id); jw_obj_end(&w);
        *http_status_out = 200;
        return 1;
    }

    if (c_strcmp(path, "/rest/v1/rpc/rpc_accept_invitation") == 0) {
        char uid[24], pwh[160], ansh[160];
        int64_t q = 0, now = 0;
        json_get_string(body, "p_user_id", uid, sizeof uid);
        json_get_string(body, "p_password_hash", pwh, sizeof pwh);
        json_get_i64(body, "p_question", &q);
        json_get_string(body, "p_answer_hash", ansh, sizeof ansh);
        json_get_i64(body, "p_now", &now);
        int idx = find_user(mdb, uid);
        if (idx < 0 || c_strcmp(mdb->users[idx].status, "invited") != 0) {
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 0); jw_kv_str(&w, "error", "Invitation invalid or unavailable."); jw_obj_end(&w);
        } else {
            User *u = &mdb->users[idx];
            c_strcpy(u->password_hash, sizeof u->password_hash, pwh);
            c_strcpy(u->answer_hash, sizeof u->answer_hash, ansh);
            u->question = (int)q;
            c_strcpy(u->status, sizeof u->status, "active");
            u->password_fails = u->answer_fails = 0;
            u->lock_until = 0; u->updated_at = now;
            for (int i = 0; i < mdb->invitation_count; ++i) {
                if (c_strcmp(mdb->invitations[i].user_id, uid) == 0 &&
                    c_strcmp(mdb->invitations[i].status, "pending") == 0) {
                    c_strcpy(mdb->invitations[i].status, sizeof mdb->invitations[i].status, "accepted");
                    mdb->invitations[i].accepted_at = now;
                }
            }
            jw_obj_begin(&w); jw_kv_bool(&w, "ok", 1); jw_obj_end(&w);
        }
        *http_status_out = 200;
        return 1;
    }

    *http_status_out = 404;
    c_strcpy(resp_out, resp_cap, "{\"error\":\"Unknown mock route\"}");
    return 0;
}
