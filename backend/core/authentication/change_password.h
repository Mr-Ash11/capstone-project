/*
 * MODULE: CHANGE PASSWORD
 *
 * RESPONSIBILITY:
 * Allows an authenticated user to change their own password after verifying
 * their current password, rotating token_version to invalidate old sessions.
 *
 * MAIN FUNCTION:
 * auth_change_password()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, repository.h, trace.h
 *
 * DATABASE:
 * users, auth_audit_logs
 */
#ifndef BACKEND_AUTH_CHANGE_PASSWORD_H
#define BACKEND_AUTH_CHANGE_PASSWORD_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

Result auth_change_password(const AuthSession *actor, const char *old_password,
                            const char *new_password, const char *confirm,
                            ExecutionTrace *trace);

#endif
