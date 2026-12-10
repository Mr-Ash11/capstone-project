/*
 * MODULE: USER REGISTRATION IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Validates self-registration fields, ensures only manager/staff roles can
 * register, hashes password and security answer, and saves as 'pending'.
 */
#include "backend/core/registration/registration.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

Result auth_register(const char *name, const char *identity_in, const char *role,
                     const char *password, const char *confirm,
                     const char *question_text, const char *answer_in,
                     ExecutionTrace *trace)
{
    char identity[116], norm_answer[204], pw_hash[HASH_SIZE], ans_hash[HASH_SIZE];
    int64_t q = -1, now = platform_now_unix();
    int found = 0;
    User existing;

    trace_set_meta(trace, "registration/registration.c", "auth_register()",
                   "repo_user_create()", "users");

    int ok_name  = validate_label(name, 80);
    int ok_id    = validate_identity(identity_in, identity, sizeof identity);
    int ok_pw    = validate_password(password) && confirm && c_strcmp(password, confirm) == 0;
    int ok_role  = validate_staff_or_manager_role(role);
    int ok_q     = validate_integer(question_text, 4, &q);
    int ok_ans   = validate_answer(answer_in, norm_answer, sizeof norm_answer);

    trace_add_validation(trace, "Name", ok_name);
    trace_add_validation(trace, "Identity", ok_id);
    trace_add_validation(trace, "Password Match", ok_pw);
    trace_add_validation(trace, "Role (manager/staff)", ok_role);
    trace_add_validation(trace, "Security Question", ok_q);
    trace_add_validation(trace, "Security Answer", ok_ans);

    if (!ok_name || !ok_id || !ok_pw || !ok_role || !ok_q || !ok_ans) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Check your name, Gmail/mobile, matching strong passwords, role and security answer.");
    }

    if (!repo_user_find_by_identity(identity, &existing, &found)) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (found) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Identity already registered.");
        return result_fail_code(409, "This identity is unavailable.");
    }

    hash_make(password, pw_hash, sizeof pw_hash);
    hash_make(norm_answer, ans_hash, sizeof ans_hash);
    c_memset(norm_answer, 0, sizeof norm_answer);

    int saved = repo_user_create(name, identity, pw_hash, role, "pending",
                                 (int)q, ans_hash, now, NULL);
    c_memset(pw_hash, 0, sizeof pw_hash);
    c_memset(ans_hash, 0, sizeof ans_hash);

    if (!saved) {
        trace_finish(trace, 0, "Insert failed.");
        return result_fail_code(500, "Could not save account. Please try again.");
    }
    trace_finish(trace, 1, "1 pending user inserted.");
    return result_created("Registration received. An Admin must approve your account before sign-in.");
}
