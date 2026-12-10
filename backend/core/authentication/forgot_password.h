/*
 * MODULE: FORGOT PASSWORD & ACCOUNT RECOVERY
 *
 * RESPONSIBILITY:
 * Implements the 3-step account recovery workflow (start, verify security
 * answer, set new password) using stateless PostgreSQL recovery tokens.
 *
 * MAIN FUNCTIONS:
 * auth_recovery_start(), auth_recovery_verify(), auth_recovery_reset()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, questions.h, repository.h, trace.h
 *
 * DATABASE:
 * users, auth_audit_logs
 */
#ifndef BACKEND_AUTH_FORGOT_PASSWORD_H
#define BACKEND_AUTH_FORGOT_PASSWORD_H

#include "backend/core/common/result.h"
#include "backend/core/common/trace.h"
#include <stddef.h>

Result auth_recovery_start(const char *identity, int *question_index_out,
                           char *question_text_out, size_t question_cap,
                           ExecutionTrace *trace);
Result auth_recovery_verify(const char *identity, const char *answer,
                            char *recovery_token_out, size_t token_cap,
                            ExecutionTrace *trace);
Result auth_recovery_reset(const char *identity, const char *recovery_token,
                           const char *password, const char *confirm,
                           ExecutionTrace *trace);

#endif
