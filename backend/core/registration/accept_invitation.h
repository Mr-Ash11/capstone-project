/*
 * MODULE: ACCEPT INVITATION
 *
 * RESPONSIBILITY:
 * Allows an invited user to verify their one-time 12-character code,
 * set a permanent password and security Q&A, and activate their account.
 *
 * MAIN FUNCTION:
 * auth_accept_invitation()
 *
 * DEPENDENCIES:
 * validate.h, hash.h, repository.h, trace.h
 *
 * DATABASE:
 * users, invitations
 */
#ifndef BACKEND_REGISTRATION_ACCEPT_INVITATION_H
#define BACKEND_REGISTRATION_ACCEPT_INVITATION_H

#include "backend/core/common/result.h"
#include "backend/core/common/trace.h"

Result auth_accept_invitation(const char *identity, const char *code,
                              const char *password, const char *confirm,
                              const char *question, const char *answer,
                              ExecutionTrace *trace);

#endif
