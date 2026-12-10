/*
 * MODULE: WEBASSEMBLY ENTRYPOINT FOR CLOUDFLARE WORKERS
 *
 * RESPONSIBILITY:
 * Exposes static WASM memory buffers and start/resume entry points for the
 * Cloudflare Worker runtime adapter. Implements replay-safe platform_random_bytes
 * and platform_now_unix backed by per-request entropy supplied by the adapter.
 *
 * MAIN FUNCTIONS:
 * wasm_api_start(), wasm_api_resume()
 */
#include "backend/api/api_router.h"
#include "backend/adapters/db_adapter.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/common/json.h"
#include "backend/core/common/sha256.h"

#ifdef __wasm__
#define WASM_EXPORT __attribute__((visibility("default")))
#else
#define WASM_EXPORT
#endif

/* Internal functions from repository.c */
int db_replay_prng_bytes(uint8_t *out, size_t len);
int db_replay_now_unix(int64_t *out);

static char        g_wasm_in_buf[32768];
static char        g_wasm_db_resp_buf[DB_MAX_RESPONSE_BYTES];
static char        g_wasm_out_buf[270000];
static ApiRequest  g_wasm_req;
static ApiResponse g_wasm_resp;

static const char *g_need_method = "";
static const char *g_need_path   = "";
static const char *g_need_body   = "";

#ifdef __wasm__
void platform_random_bytes(uint8_t *out, size_t len)
{
    if (!db_replay_prng_bytes(out, len)) {
        c_memset(out, 0, len);
    }
}

int64_t platform_now_unix(void)
{
    int64_t t = 0;
    return db_replay_now_unix(&t) ? t : 0;
}
#endif

WASM_EXPORT char *wasm_get_input_ptr(void) { return g_wasm_in_buf; }
WASM_EXPORT int   wasm_get_input_cap(void) { return (int)sizeof g_wasm_in_buf; }

WASM_EXPORT char *wasm_get_db_resp_ptr(void) { return g_wasm_db_resp_buf; }
WASM_EXPORT int   wasm_get_db_resp_cap(void) { return (int)sizeof g_wasm_db_resp_buf; }

WASM_EXPORT const char *wasm_get_output_ptr(void) { return g_wasm_out_buf; }
WASM_EXPORT int         wasm_get_output_len(void) { return (int)c_strlen(g_wasm_out_buf); }

WASM_EXPORT const char *wasm_get_db_method_ptr(void) { return g_need_method; }
WASM_EXPORT const char *wasm_get_db_path_ptr(void)   { return g_need_path; }
WASM_EXPORT const char *wasm_get_db_body_ptr(void)   { return g_need_body; }

static int run_pass(void)
{
    JsonWriter w;
    db_adapter_replay_begin_pass();
    api_handle_request(&g_wasm_req, &g_wasm_resp);

    if (db_adapter_replay_needs_io(&g_need_method, &g_need_path, &g_need_body)) {
        return 1; /* NEED_DB */
    }

    jw_init(&w, g_wasm_out_buf, sizeof g_wasm_out_buf);
    jw_obj_begin(&w);
    jw_kv_i64(&w, "http_status", g_wasm_resp.http_status);
    jw_kv_str(&w, "content_type", g_wasm_resp.content_type);
    jw_kv_str(&w, "set_cookie_token", g_wasm_resp.set_cookie_token);
    jw_kv_bool(&w, "clear_cookie", g_wasm_resp.clear_cookie);
    jw_kv_str(&w, "body", g_wasm_resp.body);
    jw_obj_end(&w);
    return 0; /* DONE */
}

WASM_EXPORT int wasm_api_start(int input_len)
{
    char seed_hex[80];
    uint8_t seed[32];
    size_t seed_len = 0;
    int64_t now_unix = 0;

    if (input_len < 0 || input_len >= (int)sizeof g_wasm_in_buf) return -1;
    g_wasm_in_buf[input_len] = 0;

    c_memset(&g_wasm_req, 0, sizeof g_wasm_req);
    json_get_string(g_wasm_in_buf, "method", g_wasm_req.method, sizeof g_wasm_req.method);
    json_get_string(g_wasm_in_buf, "path", g_wasm_req.path, sizeof g_wasm_req.path);
    json_get_string(g_wasm_in_buf, "query", g_wasm_req.query, sizeof g_wasm_req.query);
    json_get_string(g_wasm_in_buf, "session_token", g_wasm_req.session_token, sizeof g_wasm_req.session_token);
    json_get_string(g_wasm_in_buf, "body", g_wasm_req.body, sizeof g_wasm_req.body);
    json_get_string(g_wasm_in_buf, "auth_secret", g_wasm_req.auth_secret, sizeof g_wasm_req.auth_secret);
    int dt = 0;
    if (json_get_bool(g_wasm_in_buf, "dev_trace", &dt)) g_wasm_req.dev_trace = dt;
    json_get_i64(g_wasm_in_buf, "now_unix", &now_unix);

    c_memset(seed, 0, sizeof seed);
    if (json_get_string(g_wasm_in_buf, "entropy_hex", seed_hex, sizeof seed_hex)) {
        hex_to_bytes(seed_hex, seed, sizeof seed, &seed_len);
    }

    db_adapter_enable_replay_mode(1);
    db_adapter_replay_begin_request(seed, now_unix);
    return run_pass();
}

WASM_EXPORT int wasm_api_resume(int http_status, int resp_len)
{
    if (resp_len < 0 || resp_len >= (int)sizeof g_wasm_db_resp_buf) return -1;
    g_wasm_db_resp_buf[resp_len] = 0;
    db_adapter_replay_push_response(http_status, g_wasm_db_resp_buf);
    return run_pass();
}
