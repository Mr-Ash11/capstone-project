/*
 * MODULE: ACCOUNT MANAGEMENT
 *
 * RESPONSIBILITY:
 * Admin-only account administration: list users, rename accounts,
 * generate 12-char one-time invitations, approve pending users,
 * disable/enable non-admin accounts, and unlock locked accounts.
 *
 * MAIN FUNCTIONS:
 * account_list(), account_rename(), account_invite(), account_action()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, repository.h, trace.h
 *
 * DATABASE:
 * users, invitations
 */
#ifndef BACKEND_ACCOUNTS_MANAGE_ACCOUNTS_H
#define BACKEND_ACCOUNTS_MANAGE_ACCOUNTS_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"
#include "backend/database/database_types.h"

Result account_list(const AuthSession *actor, UserList *out_users, ExecutionTrace *trace);
Result account_set_permissions(const AuthSession *actor, const char *target_id,
                               int64_t requested, ExecutionTrace *trace);
Result account_rename(const AuthSession *actor, const char *target_id, const char *new_name,
                      ExecutionTrace *trace);
Result account_invite(const AuthSession *actor, const char *name, const char *identity,
                      const char *role, char *code_out, size_t code_cap,
                      char *user_id_out, size_t user_id_cap, ExecutionTrace *trace);
Result account_action(const AuthSession *actor, const char *action, const char *target_id,
                      const char *assign_role, ExecutionTrace *trace);

#endif
