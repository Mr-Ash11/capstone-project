/*
 * MODULE: DATABASE TRANSPORT ADAPTER INTERFACE
 *
 * RESPONSIBILITY:
 * Abstracts HTTP/Supabase transport so the C repository layer runs identically
 * over Windows WinHTTP (Native Terminal), In-Memory Mock (Unit Tests),
 * and Cloudflare Worker Fetch Bridge (WebAssembly).
 *
 * MAIN FUNCTIONS:
 * db_adapter_request(), db_adapter_was_yielded(), db_adapter_reset_request()
 */
#ifndef BACKEND_ADAPTERS_DB_ADAPTER_H
#define BACKEND_ADAPTERS_DB_ADAPTER_H

#include <stddef.h>
#include <stdint.h>

#define DB_MAX_RESPONSE_BYTES 262144  /* 256 KB buffer for list queries */
#define DB_MAX_BODY_BYTES     32768
#define DB_MAX_PATH_BYTES     1024

typedef int (*DbTransportFn)(const char *method,
                             const char *path,
                             const char *body,
                             int *http_status_out,
                             char *resp_out,
                             size_t resp_cap,
                             void *user_data);

void db_adapter_set_transport(DbTransportFn fn, void *user_data);
int  db_adapter_request(const char *method,
                        const char *path,
                        const char *body,
                        int *http_status_out,
                        char *resp_out,
                        size_t resp_cap);

/* Async/Replay support for WASM execution */
void db_adapter_enable_replay_mode(int enabled);
void db_adapter_replay_begin_request(const uint8_t seed[32], int64_t now_unix);
void db_adapter_replay_begin_pass(void);
void db_adapter_replay_push_response(int http_status, const char *resp_body);
int  db_adapter_replay_needs_io(const char **method_out,
                                const char **path_out,
                                const char **body_out);

#endif
