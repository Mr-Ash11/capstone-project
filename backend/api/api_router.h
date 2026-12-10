/*
 * MODULE: C API ROUTER
 *
 * RESPONSIBILITY:
 * Dispatches HTTP-style requests (from Cloudflare WASM or local C runner)
 * directly to the modular C business logic functions, verifies HMAC session
 * tokens against live database state, and formats JSON responses + dev traces.
 *
 * MAIN FUNCTION:
 * api_handle_request()
 */
#ifndef BACKEND_API_ROUTER_H
#define BACKEND_API_ROUTER_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char method[12];
    char path[256];
    char query[256];
    char session_token[512];
    char body[16384];
    char auth_secret[160];
    int  dev_trace;
} ApiRequest;

typedef struct {
    int  http_status;
    char content_type[64];
    char set_cookie_token[512];
    int  clear_cookie;
    char body[262144];
} ApiResponse;

void api_handle_request(const ApiRequest *req, ApiResponse *resp);

#endif
