/*
 * MODULE: FIRST ADMIN SETUP IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Enforces one-time first admin setup and creates an active admin account
 * using PBKDF2-HMAC-SHA256 hashing.
 */
#include "backend/core/authentication/first_admin.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

int auth_has_admin(int *has_admin_out, ExecutionTrace *trace)
{
    trace_set_meta(trace, "authentication/first_admin.c", "auth_has_admin()",
                   "repo_has_admin()", "users");
    if (!repo_has_admin(has_admin_out)) {
        trace_finish(trace, 0, "Database query failed.");
        return 0;
    }
    trace_finish(trace, 1, *has_admin_out ? "Admin account exists." : "No admin account found.");
    return 1;
}

Result auth_create_first_admin(const char *name, const char *identity_in, const char *password,
                               const char *question_text, const char *answer_in,
                               User *created_out, ExecutionTrace *trace)
{
    char identity[116], norm_answer[204], pw_hash[HASH_SIZE], ans_hash[HASH_SIZE];
    int64_t q = -1, now = platform_now_unix();
    int admin_exists = 0, identity_found = 0;
    User existing;

    trace_set_meta(trace, "authentication/first_admin.c", "auth_create_first_admin()",
                   "repo_user_create()", "users");

    if (!repo_has_admin(&admin_exists)) {
        trace_finish(trace, 0, "Database unavailable.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (admin_exists) {
        trace_finish(trace, 0, "Setup blocked: admin already exists.");
        return result_fail_code(409, "An Admin already exists. Setup cannot run twice.");
    }

    int ok_name = validate_label(name, 80);
    int ok_id   = validate_identity(identity_in, identity, sizeof identity);
    int ok_pw   = validate_password(password);
    int ok_q    = validate_integer(question_text, 4, &q);
    int ok_ans  = validate_answer(answer_in, norm_answer, sizeof norm_answer);

    trace_add_validation(trace, "Name", ok_name);
    trace_add_validation(trace, "Identity", ok_id);
    trace_add_validation(trace, "Password", ok_pw);
    trace_add_validation(trace, "Security Question", ok_q);
    trace_add_validation(trace, "Security Answer", ok_ans);

    if (!ok_name || !ok_id || !ok_pw || !ok_q || !ok_ans) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Invalid input. Use Gmail/mobile, a strong password, question 0-4 and an answer of at least 2 characters.");
    }

    if (!repo_user_find_by_identity(identity, &existing, &identity_found)) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Database check failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (identity_found) {
        c_memset(norm_answer, 0, sizeof norm_answer);
        trace_finish(trace, 0, "Duplicate identity rejected.");
        return result_fail_code(409, "This identity is unavailable.");
    }

    hash_make(password, pw_hash, sizeof pw_hash);
    hash_make(norm_answer, ans_hash, sizeof ans_hash);
    c_memset(norm_answer, 0, sizeof norm_answer);

    int saved = repo_user_create(name, identity, pw_hash, "admin", "active",
                                 (int)q, ans_hash, now, created_out);
    c_memset(pw_hash, 0, sizeof pw_hash);
    c_memset(ans_hash, 0, sizeof ans_hash);

    if (!saved) {
        trace_finish(trace, 0, "Could not insert admin user.");
        return result_fail_code(500, "Could not securely save Admin account.");
    }
    trace_finish(trace, 1, "1 admin user inserted.");
    return result_created("Admin account created. You can now sign in.");
}
