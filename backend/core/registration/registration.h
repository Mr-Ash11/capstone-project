/*
 * MODULE: USER REGISTRATION
 *
 * RESPONSIBILITY:
 * Handles self-registration for Manager and Staff accounts in 'pending' status
 * awaiting Administrator approval.
 *
 * MAIN FUNCTION:
 * auth_register()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, repository.h, trace.h
 *
 * DATABASE:
 * users
 */
#ifndef BACKEND_REGISTRATION_REGISTRATION_H
#define BACKEND_REGISTRATION_REGISTRATION_H

#include "backend/core/common/result.h"
#include "backend/core/common/trace.h"

Result auth_register(const char *name, const char *identity, const char *role,
                     const char *password, const char *confirm,
                     const char *question, const char *answer,
                     ExecutionTrace *trace);

#endif
