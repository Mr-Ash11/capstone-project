/*
 * MODULE: BACKEND NATIVE DIAGNOSTIC ENTRYPOINT
 *
 * RESPONSIBILITY:
 * Provides a standalone native C binary entry point for verifying the C backend,
 * testing Supabase connectivity, or inspecting a live execution trace.
 */
#include "backend/api/api_router.h"
#include "backend/adapters/db_adapter.h"
#include "backend/adapters/env_config.h"
#include "backend/adapters/winhttp_supabase.h"
#include "backend/adapters/memory_db_adapter.h"
#include "backend/core/common/core_libc.h"
#include <stdio.h>

static ApiRequest  g_req;
static ApiResponse g_resp;
static MemoryDatabase g_mem_db;

int main(int argc, char **argv)
{
    StockroomEnvConfig cfg;
    int configured = env_config_load(&cfg);

    if (argc > 1 && c_strcmp(argv[1], "--mock-health") == 0) {
        memory_db_init(&g_mem_db);
        db_adapter_set_transport(memory_db_transport, &g_mem_db);
    } else if (configured) {
        db_adapter_set_transport(winhttp_supabase_transport, &cfg);
    } else {
        memory_db_init(&g_mem_db);
        db_adapter_set_transport(memory_db_transport, &g_mem_db);
        puts("[INFO] .env not configured with live Supabase credentials; running with in-memory adapter.");
    }

    c_memset(&g_req, 0, sizeof g_req);
    c_strcpy(g_req.method, sizeof g_req.method, "GET");
    c_strcpy(g_req.path, sizeof g_req.path, "/api/health");
    c_strcpy(g_req.auth_secret, sizeof g_req.auth_secret, cfg.auth_secret);
    g_req.dev_trace = 1;

    api_handle_request(&g_req, &g_resp);
    printf("HTTP %d\n%s\n", g_resp.http_status, g_resp.body);
    return g_resp.http_status == 200 ? 0 : 1;
}
