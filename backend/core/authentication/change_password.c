/*
 * MODULE: CHANGE PASSWORD IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Verifies current password hash, enforces strong password rules, and updates
 * password_hash and token_version in PostgreSQL.
 */
#include "backend/core/authentication/change_password.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

Result auth_change_password(const AuthSession *actor, const char *old_password,
                            const char *new_password, const char *confirm,
                            ExecutionTrace *trace)
{
    User u;
    int found = 0;
    int64_t now = platform_now_unix();
    char pw_hash[HASH_SIZE];

    trace_set_meta(trace, "authentication/change_password.c", "auth_change_password()",
                   "repo_user_reset_password()", "users");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    int ok_new = validate_password(new_password) && confirm && c_strcmp(new_password, confirm) == 0;
    trace_add_validation(trace, "New Password", ok_new);
    if (!ok_new || !old_password || !old_password[0]) {
        trace_finish(trace, 0, "Invalid new password or missing current password.");
        return result_fail("Check your current password and matching strong new passwords.");
    }

    if (!repo_user_find_by_id(actor->user_id, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || !hash_check(old_password, u.password_hash)) {
        trace_add_validation(trace, "Current Password", 0);
        trace_finish(trace, 0, "Current password mismatch.");
        return result_fail("Check your current password and matching strong new passwords.");
    }
    trace_add_validation(trace, "Current Password", 1);

    hash_make(new_password, pw_hash, sizeof pw_hash);
    int saved = repo_user_reset_password(u.id, pw_hash, u.token_version + 1, now);
    c_memset(pw_hash, 0, sizeof pw_hash);

    if (!saved) {
        trace_finish(trace, 0, "Password update failed.");
        return result_fail_code(500, "Could not save password.");
    }
    repo_audit_log(u.identity, "password_changed", now);
    trace_finish(trace, 1, "Password updated; old tokens invalidated.");
    return result_ok("Password changed. Sign in again.");
}
