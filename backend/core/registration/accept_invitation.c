/*
 * MODULE: ACCEPT INVITATION IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Verifies invitation code with 3-strike 15-minute lockout protection,
 * hashes new password & security answer, and activates user + invitation atomically.
 */
#include "backend/core/registration/accept_invitation.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

Result auth_accept_invitation(const char *identity_in, const char *code,
                              const char *password, const char *confirm,
                              const char *question_text, const char *answer_in,
                              ExecutionTrace *trace)
{
    char identity[116], norm_answer[204], pw_hash[HASH_SIZE], ans_hash[HASH_SIZE];
    int64_t q = -1, now = platform_now_unix();
    int found = 0, attempts = 0;
    User user;
    DbRpcOutcome rpc;

    trace_set_meta(trace, "registration/accept_invitation.c", "auth_accept_invitation()",
                   "repo_invitation_accept()", "users, invitations");

    int ok_id = validate_identity(identity_in, identity, sizeof identity);
    trace_add_validation(trace, "Identity", ok_id);
    if (!ok_id || !code || !code[0]) {
        trace_finish(trace, 0, "Invalid identity or missing code.");
        return result_fail("Invitation invalid or unavailable.");
    }

    if (!repo_user_find_by_identity(identity, &user, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || c_strcmp(user.status, "invited") != 0) {
        trace_finish(trace, 0, "No pending invitation for identity.");
        return result_fail("Invitation invalid or unavailable.");
    }

    if (user.lock_until > now) {
        trace_finish(trace, 0, "Invitation temporarily locked.");
        return result_fail_code(429, "Invitation temporarily locked. Wait 15 minutes or ask Admin.");
    }

    attempts = user.lock_until ? 0 : user.answer_fails;
    if (!hash_check(code, user.password_hash)) {
        attempts++;
        int64_t new_lock = (attempts >= 3) ? (now + RECOVERY_LOCK_SECS) : 0;
        repo_user_update_recovery_state(user.id, attempts, new_lock, "", 0, now);
        trace_add_validation(trace, "Invitation Code", 0);
        trace_finish(trace, 0, "Incorrect invitation code recorded.");
        return result_fail_code(401, "Invitation invalid or unavailable.");
    }
    trace_add_validation(trace, "Invitation Code", 1);

    int ok_pw  = validate_password(password) && confirm && c_strcmp(password, confirm) == 0;
    int ok_q   = validate_integer(question_text, 4, &q);
    int ok_ans = validate_answer(answer_in, norm_answer, sizeof norm_answer);
    trace_add_validation(trace, "Password", ok_pw);
    trace_add_validation(trace, "Security Question", ok_q);
    trace_add_validation(trace, "Security Answer", ok_ans);

    if (!ok_pw || !ok_q || !ok_ans) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Password or security answer invalid.");
        return result_fail("Provide matching strong passwords and a security question/answer.");
    }

    hash_make(password, pw_hash, sizeof pw_hash);
    hash_make(norm_answer, ans_hash, sizeof ans_hash);
    c_memset(norm_answer, 0, sizeof norm_answer);

    int rpc_ok = repo_invitation_accept(user.id, pw_hash, (int)q, ans_hash, now, &rpc);
    c_memset(pw_hash, 0, sizeof pw_hash);
    c_memset(ans_hash, 0, sizeof ans_hash);

    if (!rpc_ok || !rpc.ok) {
        trace_finish(trace, 0, "RPC activation failed.");
        return result_fail(rpc.error[0] ? rpc.error : "Could not activate invitation.");
    }
    trace_finish(trace, 1, "User activated and invitation marked accepted.");
    return result_ok("Invitation processed. Sign in with your new password.");
}
