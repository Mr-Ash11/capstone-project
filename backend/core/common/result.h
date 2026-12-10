/*
 * MODULE: OPERATION RESULT
 *
 * RESPONSIBILITY:
 * Standard return structure for C business logic modules.
 * Backend modules never print directly; they return Result{ok, http_status, message}.
 */
#ifndef BACKEND_CORE_RESULT_H
#define BACKEND_CORE_RESULT_H

#include "backend/core/common/core_libc.h"

typedef struct {
    int ok;
    int http_status;
    char message[256];
} Result;

static inline Result result_ok(const char *message)
{
    Result r;
    r.ok = 1;
    r.http_status = 200;
    c_strcpy(r.message, sizeof r.message, message ? message : "");
    return r;
}

static inline Result result_created(const char *message)
{
    Result r;
    r.ok = 1;
    r.http_status = 201;
    c_strcpy(r.message, sizeof r.message, message ? message : "");
    return r;
}

static inline Result result_fail_code(int status, const char *message)
{
    Result r;
    r.ok = 0;
    r.http_status = status;
    c_strcpy(r.message, sizeof r.message, message ? message : "");
    return r;
}

static inline Result result_fail(const char *message)
{
    return result_fail_code(400, message);
}

#endif
