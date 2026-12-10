/*
 * MODULE: JSON WRITER & PARSER IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Implements safe JSON escaping, nested object/array writing, and
 * structural JSON scanning without dynamic memory allocation.
 */
#include "backend/core/common/json.h"
#include "backend/core/common/core_libc.h"

static void jw_put(JsonWriter *w, char c)
{
    if (w->len + 1 < w->cap) w->buf[w->len] = c;
    w->len++;
    if (w->cap > 0) w->buf[w->len < w->cap ? w->len : w->cap - 1] = 0;
}

static void jw_puts(JsonWriter *w, const char *s)
{
    while (*s) jw_put(w, *s++);
}

static void jw_comma_if_needed(JsonWriter *w)
{
    if (w->depth > 0 && w->need_comma[w->depth - 1]) {
        jw_put(w, ',');
    }
    if (w->depth > 0) w->need_comma[w->depth - 1] = 1;
}

void jw_init(JsonWriter *w, char *buf, size_t cap)
{
    w->buf = buf;
    w->cap = cap;
    w->len = 0;
    w->depth = 0;
    c_memset(w->need_comma, 0, sizeof w->need_comma);
    if (cap > 0) buf[0] = 0;
}

void jw_obj_begin(JsonWriter *w)
{
    jw_comma_if_needed(w);
    jw_put(w, '{');
    if (w->depth < 16) w->need_comma[w->depth++] = 0;
}

void jw_obj_end(JsonWriter *w)
{
    if (w->depth > 0) w->depth--;
    jw_put(w, '}');
}

void jw_arr_begin(JsonWriter *w)
{
    jw_comma_if_needed(w);
    jw_put(w, '[');
    if (w->depth < 16) w->need_comma[w->depth++] = 0;
}

void jw_arr_end(JsonWriter *w)
{
    if (w->depth > 0) w->depth--;
    jw_put(w, ']');
}

static void jw_write_escaped(JsonWriter *w, const char *s)
{
    jw_put(w, '"');
    if (s) {
        for (; *s; ++s) {
            unsigned char c = (unsigned char)*s;
            if (c == '"') jw_puts(w, "\\\"");
            else if (c == '\\') jw_puts(w, "\\\\");
            else if (c == '\n') jw_puts(w, "\\n");
            else if (c == '\r') jw_puts(w, "\\r");
            else if (c == '\t') jw_puts(w, "\\t");
            else if (c < 0x20) {
                char esc[8];
                c_snprintf(esc, sizeof esc, "\\u%04x", c);
                jw_puts(w, esc);
            } else {
                jw_put(w, (char)c);
            }
        }
    }
    jw_put(w, '"');
}

void jw_key(JsonWriter *w, const char *key)
{
    jw_comma_if_needed(w);
    jw_write_escaped(w, key);
    jw_put(w, ':');
    if (w->depth > 0) w->need_comma[w->depth - 1] = 0;
}

void jw_str(JsonWriter *w, const char *val)
{
    jw_comma_if_needed(w);
    jw_write_escaped(w, val);
}

void jw_i64(JsonWriter *w, int64_t val)
{
    char tmp[32];
    jw_comma_if_needed(w);
    c_snprintf(tmp, sizeof tmp, "%lld", (long long)val);
    jw_puts(w, tmp);
}

void jw_bool(JsonWriter *w, int val)
{
    jw_comma_if_needed(w);
    jw_puts(w, val ? "true" : "false");
}

void jw_null(JsonWriter *w)
{
    jw_comma_if_needed(w);
    jw_puts(w, "null");
}

void jw_raw(JsonWriter *w, const char *raw_json)
{
    jw_comma_if_needed(w);
    jw_puts(w, raw_json ? raw_json : "null");
}

void jw_kv_str(JsonWriter *w, const char *key, const char *val) { jw_key(w, key); jw_str(w, val); }
void jw_kv_i64(JsonWriter *w, const char *key, int64_t val)     { jw_key(w, key); jw_i64(w, val); }
void jw_kv_bool(JsonWriter *w, const char *key, int val)        { jw_key(w, key); jw_bool(w, val); }
void jw_kv_null(JsonWriter *w, const char *key)                 { jw_key(w, key); jw_null(w); }

/* --- JSON Parser Helpers --- */

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static const char *skip_string(const char *p)
{
    if (*p != '"') return NULL;
    p++;
    while (*p) {
        if (*p == '\\') {
            p++;
            if (!*p) return NULL;
            p++;
        } else if (*p == '"') {
            return p + 1;
        } else {
            p++;
        }
    }
    return NULL;
}

static const char *skip_value(const char *p)
{
    p = skip_ws(p);
    if (!*p) return NULL;
    if (*p == '"') return skip_string(p);
    if (*p == '{' || *p == '[') {
        char open = *p, close = (open == '{') ? '}' : ']';
        int depth = 1;
        p++;
        while (*p && depth > 0) {
            if (*p == '"') {
                p = skip_string(p);
                if (!p) return NULL;
                continue;
            }
            if (*p == open) depth++;
            else if (*p == close) depth--;
            p++;
        }
        return depth == 0 ? p : NULL;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
        p++;
    }
    return p;
}

static int decode_json_string(const char *start, const char *end, char *out, size_t cap)
{
    size_t used = 0;
    const char *p = start + 1;
    if (*start != '"' || end <= start + 1) return 0;
    while (p < end - 1) {
        char ch = *p++;
        if (ch == '\\' && p < end - 1) {
            char esc = *p++;
            if (esc == '"' || esc == '\\' || esc == '/') ch = esc;
            else if (esc == 'n') ch = '\n';
            else if (esc == 'r') ch = '\r';
            else if (esc == 't') ch = '\t';
            else if (esc == 'b') ch = '\b';
            else if (esc == 'f') ch = '\f';
            else ch = esc;
        }
        if (used + 1 < cap) out[used++] = ch;
    }
    if (cap > 0) out[used] = 0;
    return 1;
}

static int find_obj_value(const char *obj_json, const char *key, const char **val_start, const char **val_end)
{
    const char *p;
    size_t key_len;
    if (!obj_json || !key) return 0;
    p = skip_ws(obj_json);
    if (*p != '{') return 0;
    p = skip_ws(p + 1);
    key_len = c_strlen(key);

    while (*p && *p != '}') {
        if (*p != '"') return 0;
        const char *k_end = skip_string(p);
        if (!k_end) return 0;
        char kbuf[128];
        decode_json_string(p, k_end, kbuf, sizeof kbuf);
        p = skip_ws(k_end);
        if (*p != ':') return 0;
        p = skip_ws(p + 1);
        const char *v_end = skip_value(p);
        if (!v_end) return 0;

        if (c_strlen(kbuf) == key_len && c_strcmp(kbuf, key) == 0) {
            *val_start = p;
            *val_end = v_end;
            return 1;
        }
        p = skip_ws(v_end);
        if (*p == ',') p = skip_ws(p + 1);
    }
    return 0;
}

int json_get_string(const char *obj_json, const char *key, char *out, size_t cap)
{
    const char *vs, *ve;
    if (out && cap > 0) out[0] = 0;
    if (!find_obj_value(obj_json, key, &vs, &ve)) return 0;
    if (c_strncmp(vs, "null", 4) == 0) return 0;
    if (*vs != '"') return 0;
    return decode_json_string(vs, ve, out, cap);
}

int json_get_i64(const char *obj_json, const char *key, int64_t *out)
{
    const char *vs, *ve;
    char buf[40];
    if (!find_obj_value(obj_json, key, &vs, &ve)) return 0;
    if (c_strncmp(vs, "null", 4) == 0) return 0;
    if (*vs == '"') {
        if (!decode_json_string(vs, ve, buf, sizeof buf)) return 0;
    } else {
        size_t len = (size_t)(ve - vs);
        if (len == 0 || len >= sizeof buf) return 0;
        c_memcpy(buf, vs, len);
        buf[len] = 0;
    }
    if (!buf[0]) return 0;
    const char *p = buf;
    if (*p == '-') p++;
    if (!*p) return 0;
    for (; *p; ++p) if (!c_isdigit((unsigned char)*p)) return 0;
    *out = c_atoll(buf);
    return 1;
}

int json_get_bool(const char *obj_json, const char *key, int *out)
{
    const char *vs, *ve;
    if (!find_obj_value(obj_json, key, &vs, &ve)) return 0;
    if (c_strncmp(vs, "true", 4) == 0) { *out = 1; return 1; }
    if (c_strncmp(vs, "false", 5) == 0) { *out = 0; return 1; }
    return 0;
}

int json_get_raw(const char *obj_json, const char *key, const char **start, size_t *len)
{
    const char *vs, *ve;
    if (!find_obj_value(obj_json, key, &vs, &ve)) return 0;
    *start = vs;
    *len = (size_t)(ve - vs);
    return 1;
}

int json_array_next(const char *arr_json, size_t *cursor, const char **elem_start, size_t *elem_len)
{
    const char *p;
    if (!arr_json || !cursor) return 0;
    if (*cursor == 0) {
        p = skip_ws(arr_json);
        if (*p != '[') return 0;
        p = skip_ws(p + 1);
    } else {
        p = skip_ws(arr_json + *cursor);
        if (*p == ',') p = skip_ws(p + 1);
    }
    if (!*p || *p == ']') return 0;
    const char *end = skip_value(p);
    if (!end) return 0;
    *elem_start = p;
    *elem_len = (size_t)(end - p);
    *cursor = (size_t)(end - arr_json);
    return 1;
}
