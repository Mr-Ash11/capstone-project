/*
 * MODULE: FORGOT PASSWORD & ACCOUNT RECOVERY IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Preserves original 3-incorrect-login requirement, 15-minute answer lockout,
 * and stateless recovery token verification across Web & Terminal.
 */
#include "backend/core/authentication/forgot_password.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/core/common/questions.h"
#include "backend/database/repository.h"

Result auth_recovery_start(const char *identity_in, int *question_index_out,
                           char *question_text_out, size_t question_cap,
                           ExecutionTrace *trace)
{
    char identity[116];
    int64_t now = platform_now_unix();
    int found = 0;
    User u;

    trace_set_meta(trace, "authentication/forgot_password.c", "auth_recovery_start()",
                   "repo_user_find_by_identity()", "users");

    int ok_id = validate_identity(identity_in, identity, sizeof identity);
    trace_add_validation(trace, "Identity", ok_id);
    if (!ok_id) {
        trace_finish(trace, 0, "Invalid identity.");
        return result_fail("Recovery is unavailable. It becomes available after three incorrect login passwords for an active account.");
    }

    if (!repo_user_find_by_identity(identity, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || c_strcmp(u.status, "active") != 0 || u.password_fails < 3) {
        trace_finish(trace, 0, "Recovery prerequisites not met.");
        return result_fail("Recovery is unavailable. It becomes available after three incorrect login passwords for an active account.");
    }
    if (u.lock_until > now) {
        trace_finish(trace, 0, "Recovery currently locked.");
        return result_fail_code(429, "Recovery is locked for 15 minutes. You can also ask an Admin to unlock it.");
    }

    if (question_index_out) *question_index_out = u.question;
    if (question_text_out && question_cap > 0) {
        c_strcpy(question_text_out, question_cap, security_question(u.question));
    }
    trace_finish(trace, 1, "Security question retrieved.");
    return result_ok("Security question ready.");
}

Result auth_recovery_verify(const char *identity_in, const char *answer_in,
                            char *recovery_token_out, size_t token_cap,
                            ExecutionTrace *trace)
{
    char identity[116], norm_answer[204], token[40], token_hash[80];
    int64_t now = platform_now_unix();
    int found = 0;
    User u;

    trace_set_meta(trace, "authentication/forgot_password.c", "auth_recovery_verify()",
                   "repo_user_update_recovery_state()", "users");

    if (!validate_identity(identity_in, identity, sizeof identity)) {
        trace_finish(trace, 0, "Invalid identity.");
        return result_fail("Recovery denied.");
    }
    if (!repo_user_find_by_identity(identity, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || c_strcmp(u.status, "active") != 0 || u.password_fails < 3 || u.lock_until > now) {
        trace_finish(trace, 0, "Recovery ineligible or locked.");
        return result_fail("Recovery denied.");
    }

    int attempts = (u.lock_until > 0 && u.lock_until <= now) ? 0 : u.answer_fails;
    int ok_ans = validate_answer(answer_in, norm_answer, sizeof norm_answer) &&
                 hash_check(norm_answer, u.answer_hash);
    c_memset(norm_answer, 0, sizeof norm_answer);
    trace_add_validation(trace, "Security Answer", ok_ans);

    if (!ok_ans) {
        attempts++;
        int64_t new_lock = (attempts >= 3) ? (now + RECOVERY_LOCK_SECS) : 0;
        repo_user_update_recovery_state(u.id, attempts, new_lock, "", 0, now);
        repo_audit_log(identity, "recovery_answer_failed", now);
        trace_finish(trace, 0, "Answer failed; failure count updated.");
        return result_fail_code(attempts >= 3 ? 429 : 401,
                                attempts >= 3 ? "Recovery locked for 15 minutes."
                                              : "Incorrect security answer. Recovery denied.");
    }

    random_code(token, 32);
    sha256_hex(token, token_hash, sizeof token_hash);
    if (!repo_user_update_recovery_state(u.id, 0, 0, token_hash, now + 600, now)) {
        c_memset(token, 0, sizeof token);
        trace_finish(trace, 0, "Could not save recovery token.");
        return result_fail_code(500, "Could not verify recovery.");
    }

    if (recovery_token_out && token_cap > 0) c_strcpy(recovery_token_out, token_cap, token);
    c_memset(token, 0, sizeof token);
    trace_finish(trace, 1, "Security answer verified; recovery token issued.");
    return result_ok("Security answer verified. Set your new password.");
}

Result auth_recovery_reset(const char *identity_in, const char *recovery_token,
                           const char *password, const char *confirm,
                           ExecutionTrace *trace)
{
    char identity[116], token_hash[80], pw_hash[HASH_SIZE];
    int64_t now = platform_now_unix();
    int found = 0;
    User u;

    trace_set_meta(trace, "authentication/forgot_password.c", "auth_recovery_reset()",
                   "repo_user_reset_password()", "users, auth_audit_logs");

    if (!validate_identity(identity_in, identity, sizeof identity) ||
        !recovery_token || !recovery_token[0]) {
        trace_finish(trace, 0, "Missing identity or recovery token.");
        return result_fail("Recovery denied.");
    }

    int ok_pw = validate_password(password) && confirm && c_strcmp(password, confirm) == 0;
    trace_add_validation(trace, "New Password", ok_pw);
    if (!ok_pw) {
        trace_finish(trace, 0, "Password validation failed.");
        return result_fail("Use matching strong passwords, 8-128 characters.");
    }

    if (!repo_user_find_by_identity(identity, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || !u.recovery_token_hash[0] || u.recovery_expires_at < now) {
        trace_finish(trace, 0, "Recovery token missing or expired.");
        return result_fail_code(401, "Recovery denied.");
    }

    sha256_hex(recovery_token, token_hash, sizeof token_hash);
    if (c_strcmp(token_hash, u.recovery_token_hash) != 0) {
        trace_add_validation(trace, "Recovery Token", 0);
        trace_finish(trace, 0, "Recovery token mismatch.");
        return result_fail_code(401, "Recovery denied.");
    }
    trace_add_validation(trace, "Recovery Token", 1);

    hash_make(password, pw_hash, sizeof pw_hash);
    int saved = repo_user_reset_password(u.id, pw_hash, u.token_version + 1, now);
    c_memset(pw_hash, 0, sizeof pw_hash);
    if (!saved) {
        trace_finish(trace, 0, "Database update failed.");
        return result_fail_code(500, "Could not save password.");
    }
    repo_audit_log(identity, "password_reset", now);
    trace_finish(trace, 1, "Password updated, locks cleared, sessions rotated.");
    return result_ok("Password reset. Sign in with your new password.");
}
