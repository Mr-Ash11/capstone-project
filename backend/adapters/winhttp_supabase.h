/*
 * MODULE: WINDOWS WINHTTP SUPABASE ADAPTER
 *
 * RESPONSIBILITY:
 * Connects the Native C Terminal directly to the shared Supabase PostgreSQL
 * REST/RPC API over TLS using built-in Windows WinHTTP.
 *
 * MAIN FUNCTION:
 * winhttp_supabase_transport()
 */
#ifndef BACKEND_ADAPTERS_WINHTTP_SUPABASE_H
#define BACKEND_ADAPTERS_WINHTTP_SUPABASE_H

#include "backend/adapters/env_config.h"
#include <stddef.h>

int winhttp_supabase_transport(const char *method,
                               const char *path,
                               const char *body,
                               int *http_status_out,
                               char *resp_out,
                               size_t resp_cap,
                               void *user_data);

#endif
