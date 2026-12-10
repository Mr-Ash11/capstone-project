/*
 * MODULE: FIRST ADMIN SETUP
 *
 * RESPONSIBILITY:
 * Checks whether an Admin exists and handles one-time creation of the
 * initial active Administrator account in PostgreSQL.
 *
 * MAIN FUNCTIONS:
 * auth_has_admin(), auth_create_first_admin()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, repository.h, trace.h
 *
 * DATABASE:
 * users
 */
#ifndef BACKEND_AUTH_FIRST_ADMIN_H
#define BACKEND_AUTH_FIRST_ADMIN_H

#include "backend/core/common/result.h"
#include "backend/core/common/types.h"
#include "backend/core/common/trace.h"

int    auth_has_admin(int *has_admin_out, ExecutionTrace *trace);
Result auth_create_first_admin(const char *name, const char *identity, const char *password,
                               const char *question, const char *answer,
                               User *created_out, ExecutionTrace *trace);

#endif
