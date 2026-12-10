/*
 * MODULE: STATELESS HMAC-SHA256 SESSION TOKENS
 *
 * RESPONSIBILITY:
 * Creates and cryptographically verifies signed session tokens inside C
 * so authentication and authorization decisions remain strictly in C.
 *
 * MAIN FUNCTIONS:
 * session_create_token(), session_verify_token()
 */
#ifndef BACKEND_CORE_SESSION_H
#define BACKEND_CORE_SESSION_H

#include "backend/core/common/types.h"
#include <stddef.h>

#define SESSION_TOKEN_CAP 512

int session_create_token(const User *user, const char *secret, int64_t now_unix,
                         char *token_out, size_t token_cap);
int session_verify_token(const char *token, const char *secret, int64_t now_unix,
                         AuthSession *session_out);

#endif
