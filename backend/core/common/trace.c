/*
 * MODULE: DEVELOPMENT EXECUTION TRACING IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Populates structured execution trace records and formats them as JSON.
 * Never logs passwords, security answers, secrets, or session tokens.
 */
#include "backend/core/common/trace.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/common/json.h"

void trace_init(ExecutionTrace *t, int enabled, const char *endpoint)
{
    uint8_t rnd[8];
    c_memset(t, 0, sizeof *t);
    t->enabled = enabled;
    t->timestamp = platform_now_unix();
    c_strcpy(t->endpoint, sizeof t->endpoint, endpoint ? endpoint : "");
    c_strcpy(t->result_status, sizeof t->result_status, "PENDING");

    platform_random_bytes(rnd, sizeof rnd);
    c_snprintf(t->request_id, sizeof t->request_id,
               "req_%02x%02x%02x%02x%02x%02x",
               rnd[0], rnd[1], rnd[2], rnd[3], rnd[4], rnd[5]);
}

void trace_set_meta(ExecutionTrace *t, const char *module, const char *function_name,
                    const char *repository_fn, const char *tables)
{
    if (!t) return;
    if (module) c_strcpy(t->module, sizeof t->module, module);
    if (function_name) c_strcpy(t->function_name, sizeof t->function_name, function_name);
    if (repository_fn) c_strcpy(t->repository_fn, sizeof t->repository_fn, repository_fn);
    if (tables) c_strcpy(t->tables, sizeof t->tables, tables);
}

void trace_add_validation(ExecutionTrace *t, const char *field, int passed)
{
    if (!t || !field || t->check_count >= 12) return;
    TraceCheck *c = &t->checks[t->check_count++];
    c_strcpy(c->field, sizeof c->field, field);
    c->passed = passed ? 1 : 0;
}

void trace_finish(ExecutionTrace *t, int ok, const char *db_effect)
{
    if (!t) return;
    c_strcpy(t->result_status, sizeof t->result_status, ok ? "SUCCESS" : "FAILED");
    c_strcpy(t->db_effect, sizeof t->db_effect, db_effect ? db_effect : "None");
}

void trace_to_json(const ExecutionTrace *t, char *out, size_t cap)
{
    JsonWriter w;
    if (!t || !out || cap == 0) return;
    jw_init(&w, out, cap);
    jw_obj_begin(&w);
    jw_kv_str(&w, "request_id", t->request_id);
    jw_kv_i64(&w, "timestamp", t->timestamp);
    jw_kv_str(&w, "endpoint", t->endpoint);
    jw_kv_str(&w, "module", t->module);
    jw_kv_str(&w, "function", t->function_name);
    jw_kv_str(&w, "repository", t->repository_fn);
    jw_kv_str(&w, "tables", t->tables);
    jw_kv_str(&w, "result", t->result_status);
    jw_kv_str(&w, "db_effect", t->db_effect);

    jw_key(&w, "validations");
    jw_arr_begin(&w);
    for (int i = 0; i < t->check_count; ++i) {
        jw_obj_begin(&w);
        jw_kv_str(&w, "field", t->checks[i].field);
        jw_kv_str(&w, "status", t->checks[i].passed ? "PASSED" : "FAILED");
        jw_obj_end(&w);
    }
    jw_arr_end(&w);
    jw_obj_end(&w);
}
