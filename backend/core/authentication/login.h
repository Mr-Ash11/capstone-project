/*
 * MODULE: AUTHENTICATION - LOGIN
 *
 * RESPONSIBILITY:
 * Authenticates active users, enforces 3-strike password failure locking,
 * logs security audit events, and issues HMAC-SHA256 signed session tokens.
 *
 * MAIN FUNCTION:
 * auth_login()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, session.h, repository.h, trace.h
 *
 * DATABASE:
 * users, auth_audit_logs
 */
#ifndef BACKEND_AUTH_LOGIN_H
#define BACKEND_AUTH_LOGIN_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result auth_login(const char *identity, const char *password,
                  const char *auth_secret,
                  User *user_out, char *token_out, size_t token_cap,
                  ExecutionTrace *trace);

#endif
