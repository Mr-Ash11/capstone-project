/*
 * MODULE: ENVIRONMENT CONFIGURATION LOADER IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Reads configuration from process environment first, then checks
 * ./.env and ../.env so both root and terminal/ launches find config.
 */
#include "backend/adapters/env_config.h"
#include "backend/core/common/core_libc.h"
#include <stdio.h>
#include <stdlib.h>

static void trim_ws(char *s)
{
    size_t len = c_strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                       s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = 0;
    }
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) c_memmove(s, start, c_strlen(start) + 1);
    len = c_strlen(s);
    if (len >= 2 && ((s[0] == '"' && s[len - 1] == '"') || (s[0] == '\'' && s[len - 1] == '\''))) {
        s[len - 1] = 0;
        c_memmove(s, s + 1, len - 1);
    }
}

static void parse_env_file(const char *path, StockroomEnvConfig *cfg)
{
    FILE *f = fopen(path, "r");
    char line[1024];
    if (!f) return;
    while (fgets(line, (int)sizeof line, f)) {
        trim_ws(line);
        if (!line[0] || line[0] == '#') continue;
        char *eq = (char *)c_strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *key = line;
        char *val = eq + 1;
        trim_ws(key);
        trim_ws(val);

        if (c_strcmp(key, "SUPABASE_URL") == 0 && !cfg->supabase_url[0]) {
            c_strcpy(cfg->supabase_url, sizeof cfg->supabase_url, val);
        } else if (c_strcmp(key, "SUPABASE_SERVICE_ROLE_KEY") == 0 && !cfg->supabase_service_key[0]) {
            c_strcpy(cfg->supabase_service_key, sizeof cfg->supabase_service_key, val);
        } else if (c_strcmp(key, "AUTH_SECRET") == 0 && !cfg->auth_secret[0]) {
            c_strcpy(cfg->auth_secret, sizeof cfg->auth_secret, val);
        } else if (c_strcmp(key, "DEV_TRACE") == 0) {
            cfg->dev_trace = (c_strcmp(val, "1") == 0 || c_strcmp(val, "true") == 0);
        }
    }
    fclose(f);
}

int env_config_load(StockroomEnvConfig *out)
{
    const char *v;
    c_memset(out, 0, sizeof *out);
    out->dev_trace = 1;

    if ((v = getenv("SUPABASE_URL")) != NULL && v[0]) {
        c_strcpy(out->supabase_url, sizeof out->supabase_url, v);
    }
    if ((v = getenv("SUPABASE_SERVICE_ROLE_KEY")) != NULL && v[0]) {
        c_strcpy(out->supabase_service_key, sizeof out->supabase_service_key, v);
    }
    if ((v = getenv("AUTH_SECRET")) != NULL && v[0]) {
        c_strcpy(out->auth_secret, sizeof out->auth_secret, v);
    }
    if ((v = getenv("DEV_TRACE")) != NULL && v[0]) {
        out->dev_trace = (c_strcmp(v, "1") == 0 || c_strcmp(v, "true") == 0);
    }

    parse_env_file(".env", out);
    parse_env_file("../.env", out);
    parse_env_file("cloudflare/.dev.vars", out);
    parse_env_file("../cloudflare/.dev.vars", out);

    if (!out->auth_secret[0]) {
        c_strcpy(out->auth_secret, sizeof out->auth_secret, "local-terminal-fallback-secret-change-in-env");
    }

    /* Strip trailing slash from SUPABASE_URL */
    size_t ulen = c_strlen(out->supabase_url);
    while (ulen > 0 && out->supabase_url[ulen - 1] == '/') {
        out->supabase_url[--ulen] = 0;
    }

    return out->supabase_url[0] && out->supabase_service_key[0] &&
           c_strstr(out->supabase_url, "your-project-ref") == NULL;
}
