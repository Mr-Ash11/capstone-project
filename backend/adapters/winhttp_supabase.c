/*
 * MODULE: WINDOWS WINHTTP SUPABASE ADAPTER IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Performs synchronous TLS HTTPS calls to Supabase PostgREST/RPC endpoints
 * using WinHTTP so the native terminal requires zero external DLLs.
 */
#include "backend/adapters/winhttp_supabase.h"
#include "backend/core/common/core_libc.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>
#include <stdio.h>

static int parse_supabase_url(const char *url, wchar_t *host_out, size_t host_cap,
                              INTERNET_PORT *port_out, int *use_tls_out)
{
    const char *p = url;
    *use_tls_out = 1;
    *port_out = INTERNET_DEFAULT_HTTPS_PORT;

    if (c_strncmp(p, "https://", 8) == 0) {
        p += 8;
        *use_tls_out = 1;
        *port_out = INTERNET_DEFAULT_HTTPS_PORT;
    } else if (c_strncmp(p, "http://", 7) == 0) {
        p += 7;
        *use_tls_out = 0;
        *port_out = INTERNET_DEFAULT_HTTP_PORT;
    } else {
        return 0;
    }

    char host_ascii[256];
    size_t i = 0;
    while (p[i] && p[i] != '/' && p[i] != ':' && i + 1 < sizeof host_ascii) {
        host_ascii[i] = p[i];
        i++;
    }
    host_ascii[i] = 0;
    if (!host_ascii[0]) return 0;

    if (p[i] == ':') {
        int port_num = c_atoi(p + i + 1);
        if (port_num > 0 && port_num <= 65535) *port_out = (INTERNET_PORT)port_num;
    }

    int wlen = MultiByteToWideChar(CP_UTF8, 0, host_ascii, -1, host_out, (int)host_cap);
    return wlen > 0;
}

int winhttp_supabase_transport(const char *method,
                               const char *path,
                               const char *body,
                               int *http_status_out,
                               char *resp_out,
                               size_t resp_cap,
                               void *user_data)
{
    const StockroomEnvConfig *cfg = (const StockroomEnvConfig *)user_data;
    wchar_t host[256], wmethod[16], wpath[2048], headers[2048];
    INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    int use_tls = 1;
    HINTERNET hSession = NULL, hConnect = NULL, hRequest = NULL;
    DWORD status_code = 0, status_size = sizeof status_code;
    size_t total_read = 0;
    int ok = 0;

    if (resp_out && resp_cap > 0) resp_out[0] = 0;
    if (http_status_out) *http_status_out = 0;
    if (!cfg || !parse_supabase_url(cfg->supabase_url, host, 256, &port, &use_tls)) {
        return 0;
    }

    MultiByteToWideChar(CP_UTF8, 0, method ? method : "GET", -1, wmethod, 16);
    MultiByteToWideChar(CP_UTF8, 0, path ? path : "/", -1, wpath, 2048);

    hSession = WinHttpOpen(L"StockroomTerminal/2.0",
                           WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                           WINHTTP_NO_PROXY_NAME,
                           WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) goto cleanup;

    WinHttpSetTimeouts(hSession, 8000, 8000, 12000, 15000);

    hConnect = WinHttpConnect(hSession, host, port, 0);
    if (!hConnect) goto cleanup;

    hRequest = WinHttpOpenRequest(hConnect, wmethod, wpath, NULL,
                                  WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES,
                                  use_tls ? WINHTTP_FLAG_SECURE : 0);
    if (!hRequest) goto cleanup;

    char hdr_ascii[2048];
    c_snprintf(hdr_ascii, sizeof hdr_ascii,
               "apikey: %s\r\n"
               "Authorization: Bearer %s\r\n"
               "Content-Type: application/json\r\n"
               "Prefer: return=representation\r\n",
               cfg->supabase_service_key, cfg->supabase_service_key);
    MultiByteToWideChar(CP_UTF8, 0, hdr_ascii, -1, headers, 2048);

    DWORD body_len = (body && body[0]) ? (DWORD)c_strlen(body) : 0;
    LPVOID body_ptr = body_len > 0 ? (LPVOID)body : WINHTTP_NO_REQUEST_DATA;

    if (!WinHttpSendRequest(hRequest, headers, (DWORD)-1L, body_ptr, body_len, body_len, 0)) {
        goto cleanup;
    }
    if (!WinHttpReceiveResponse(hRequest, NULL)) {
        goto cleanup;
    }

    WinHttpQueryHeaders(hRequest,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &status_code, &status_size, WINHTTP_NO_HEADER_INDEX);
    if (http_status_out) *http_status_out = (int)status_code;

    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(hRequest, &avail)) break;
        if (avail == 0) break;
        DWORD space = (total_read + 1 < resp_cap) ? (DWORD)(resp_cap - 1 - total_read) : 0;
        if (space == 0) {
            char discard[1024];
            DWORD got = 0;
            if (!WinHttpReadData(hRequest, discard, sizeof discard, &got) || got == 0) break;
            continue;
        }
        DWORD to_read = avail < space ? avail : space;
        DWORD got = 0;
        if (!WinHttpReadData(hRequest, resp_out + total_read, to_read, &got) || got == 0) break;
        total_read += got;
    }
    if (resp_out && resp_cap > 0) {
        resp_out[total_read < resp_cap ? total_read : resp_cap - 1] = 0;
    }
    ok = (status_code >= 200 && status_code < 300) ? 1 : 0;

cleanup:
    if (hRequest) WinHttpCloseHandle(hRequest);
    if (hConnect) WinHttpCloseHandle(hConnect);
    if (hSession) WinHttpCloseHandle(hSession);
    return ok;
}
#else
int winhttp_supabase_transport(const char *method,
                               const char *path,
                               const char *body,
                               int *http_status_out,
                               char *resp_out,
                               size_t resp_cap,
                               void *user_data)
{
    (void)method; (void)path; (void)body; (void)user_data;
    if (http_status_out) *http_status_out = 501;
    if (resp_out && resp_cap > 0) resp_out[0] = 0;
    return 0;
}
#endif
