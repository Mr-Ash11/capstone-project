/*
 * MODULE: ENVIRONMENT CONFIGURATION LOADER
 *
 * RESPONSIBILITY:
 * Loads SUPABASE_URL, SUPABASE_SERVICE_ROLE_KEY, AUTH_SECRET, and DEV_TRACE
 * from OS environment variables or a local .env file without embedding secrets.
 *
 * MAIN FUNCTION:
 * env_config_load()
 */
#ifndef BACKEND_ADAPTERS_ENV_CONFIG_H
#define BACKEND_ADAPTERS_ENV_CONFIG_H

typedef struct {
    char supabase_url[256];
    char supabase_service_key[512];
    char auth_secret[256];
    int  dev_trace;
} StockroomEnvConfig;

int env_config_load(StockroomEnvConfig *out);

#endif
