/*
 * MODULE: AUTHENTICATION - LOGIN IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Verifies credentials against PostgreSQL, enforces active status and
 * 3-failure recovery lock, and issues signed session tokens strictly in C.
 */
#include "backend/core/authentication/login.h"
#include "backend/core/authentication/session.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

Result auth_login(const char *identity_in, const char *password,
                  const char *auth_secret,
                  User *user_out, char *token_out, size_t token_cap,
                  ExecutionTrace *trace)
{
    char identity[116];
    int64_t now = platform_now_unix();
    int found = 0;
    User u;

    trace_set_meta(trace, "authentication/login.c", "auth_login()",
                   "repo_user_find_by_identity()", "users, auth_audit_logs");

    int ok_id = validate_identity(identity_in, identity, sizeof identity);
    trace_add_validation(trace, "Identity", ok_id);
    if (!ok_id || !password || !password[0]) {
        trace_finish(trace, 0, "Invalid identity or empty password.");
        return result_fail_code(401, "Credentials invalid or account not approved.");
    }

    if (!repo_user_find_by_identity(identity, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || c_strcmp(u.status, "active") != 0) {
        trace_add_validation(trace, "Active Account", 0);
        trace_finish(trace, 0, "Account missing or not active.");
        return result_fail_code(401, "Credentials invalid or account not approved.");
    }
    trace_add_validation(trace, "Active Account", 1);

    if (u.password_fails >= 3) {
        trace_add_validation(trace, "Lock Check", 0);
        trace_finish(trace, 0, "Account locked for recovery after 3 failures.");
        return result_fail_code(423, "Account recovery required after three incorrect passwords.");
    }
    trace_add_validation(trace, "Lock Check", 1);

    if (!hash_check(password, u.password_hash)) {
        int next_fails = u.password_fails + 1;
        repo_user_update_login_state(u.id, next_fails, now);
        repo_audit_log(identity, "login_failed", now);
        trace_add_validation(trace, "Password Hash", 0);
        trace_finish(trace, 0, "password_fails incremented.");
        return result_fail_code(next_fails >= 3 ? 423 : 401,
                                next_fails >= 3
                                    ? "Account recovery required after three incorrect passwords."
                                    : "Credentials invalid or account not approved.");
    }
    trace_add_validation(trace, "Password Hash", 1);

    if (u.password_fails != 0) {
        repo_user_update_login_state(u.id, 0, now);
        u.password_fails = 0;
    }
    repo_audit_log(identity, "login_success", now);

    if (token_out && token_cap > 0) {
        if (!session_create_token(&u, auth_secret, now, token_out, token_cap)) {
            trace_finish(trace, 0, "Session token signing failed.");
            return result_fail_code(500, "Could not issue session token.");
        }
    }
    if (user_out) *user_out = u;

    trace_finish(trace, 1, "Authenticated; session issued.");
    return result_ok("Welcome!");
}
