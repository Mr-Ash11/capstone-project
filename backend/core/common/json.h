/*
 * MODULE: JSON WRITER & PARSER
 *
 * RESPONSIBILITY:
 * Zero-heap-allocation JSON serialization and safe JSON field extraction
 * for API payloads, Cloudflare WASM transport, and Supabase PostgREST responses.
 *
 * MAIN FUNCTIONS:
 * jw_init(), jw_kv_str(), jw_kv_i64(), json_get_string(), json_get_i64(), json_array_next()
 */
#ifndef BACKEND_CORE_JSON_H
#define BACKEND_CORE_JSON_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char  *buf;
    size_t cap;
    size_t len;
    int    need_comma[16];
    int    depth;
} JsonWriter;

void jw_init(JsonWriter *w, char *buf, size_t cap);
void jw_obj_begin(JsonWriter *w);
void jw_obj_end(JsonWriter *w);
void jw_arr_begin(JsonWriter *w);
void jw_arr_end(JsonWriter *w);
void jw_key(JsonWriter *w, const char *key);
void jw_str(JsonWriter *w, const char *val);
void jw_i64(JsonWriter *w, int64_t val);
void jw_bool(JsonWriter *w, int val);
void jw_null(JsonWriter *w);
void jw_raw(JsonWriter *w, const char *raw_json);

void jw_kv_str(JsonWriter *w, const char *key, const char *val);
void jw_kv_i64(JsonWriter *w, const char *key, int64_t val);
void jw_kv_bool(JsonWriter *w, const char *key, int val);
void jw_kv_null(JsonWriter *w, const char *key);

/* Parsing helpers (operate on a single JSON object or iterate JSON arrays) */
int json_get_string(const char *obj_json, const char *key, char *out, size_t cap);
int json_get_i64(const char *obj_json, const char *key, int64_t *out);
int json_get_bool(const char *obj_json, const char *key, int *out);
int json_get_raw(const char *obj_json, const char *key, const char **start, size_t *len);
int json_array_next(const char *arr_json, size_t *cursor, const char **elem_start, size_t *elem_len);

#endif
