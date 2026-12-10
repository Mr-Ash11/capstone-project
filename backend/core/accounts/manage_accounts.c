/*
 * MODULE: ACCOUNT MANAGEMENT IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Enforces Admin-only RBAC and preserves all original account status
 * transition rules (pending->active, disable, enable with security answer, unlock).
 */
#include "backend/core/accounts/manage_accounts.h"
#include "backend/core/validation/validate.h"
#include "backend/core/common/hash.h"
#include "backend/database/repository.h"

#define ADMIN_ONLY_MSG "Admin permission required."

static int is_admin_session(const AuthSession *actor)
{
    return actor && actor->user_id[0] && c_strcmp(actor->role, "admin") == 0;
}

Result account_list(const AuthSession *actor, UserList *out_users, ExecutionTrace *trace)
{
    char msg[128];
    trace_set_meta(trace, "accounts/manage_accounts.c", "account_list()",
                   "repo_user_list_all()", "users");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int admin_ok = is_admin_session(actor);
    trace_add_validation(trace, "Role (Admin)", admin_ok);
    if (!admin_ok) {
        trace_finish(trace, 0, "Non-admin blocked from listing accounts.");
        return result_fail_code(403, ADMIN_ONLY_MSG);
    }

    if (!repo_user_list_all(out_users)) {
        trace_finish(trace, 0, "Database query failed.");
        return result_fail_code(503, "Database connection failed.");
    }

    c_snprintf(msg, sizeof msg, "%d account(s) loaded.", out_users->count);
    trace_finish(trace, 1, msg);
    return result_ok("Accounts loaded.");
}

Result account_rename(const AuthSession *actor, const char *target_id, const char *new_name,
                      ExecutionTrace *trace)
{
    User u;
    int found = 0;
    int64_t now = platform_now_unix();

    trace_set_meta(trace, "accounts/manage_accounts.c", "account_rename()",
                   "repo_user_update_account_fields()", "users");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int admin_ok = is_admin_session(actor);
    trace_add_validation(trace, "Role (Admin)", admin_ok);
    if (!admin_ok) {
        trace_finish(trace, 0, "Non-admin blocked from renaming accounts.");
        return result_fail_code(403, "Only Admin can change account names.");
    }

    int ok_name = validate_label(new_name, 80);
    trace_add_validation(trace, "Display Name", ok_name);
    if (!target_id || !target_id[0] || !ok_name) {
        trace_finish(trace, 0, "Invalid ID or name.");
        return result_fail("Provide only an account ID and a name of 1-80 characters.");
    }

    if (!repo_user_find_by_id(target_id, &u, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found) {
        trace_finish(trace, 0, "Account not found.");
        return result_fail_code(404, "Account not found.");
    }

    if (!repo_user_update_account_fields(u.id, new_name, "", "", u.password_fails,
                                         u.answer_fails, u.lock_until, now)) {
        trace_finish(trace, 0, "Database update failed.");
        return result_fail_code(500, "Could not save the account name.");
    }

    trace_finish(trace, 1, "1 user display name updated.");
    return result_ok("Account name updated.");
}

Result account_invite(const AuthSession *actor, const char *name, const char *identity_in,
                      const char *role, char *code_out, size_t code_cap,
                      char *user_id_out, size_t user_id_cap, ExecutionTrace *trace)
{
    char identity[116], code[16], code_hash[HASH_SIZE];
    int found = 0;
    User existing;
    DbRpcOutcome rpc;
    int64_t now = platform_now_unix();

    trace_set_meta(trace, "accounts/manage_accounts.c", "account_invite()",
                   "repo_invitation_create()", "users, invitations");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int admin_ok = is_admin_session(actor);
    trace_add_validation(trace, "Role (Admin)", admin_ok);
    if (!admin_ok) {
        trace_finish(trace, 0, "Non-admin blocked from inviting.");
        return result_fail_code(403, ADMIN_ONLY_MSG);
    }

    int ok_name = validate_label(name, 80);
    int ok_id   = validate_identity(identity_in, identity, sizeof identity);
    int ok_role = validate_staff_or_manager_role(role);
    trace_add_validation(trace, "Name", ok_name);
    trace_add_validation(trace, "Identity", ok_id);
    trace_add_validation(trace, "Role (manager/staff)", ok_role);

    if (!ok_name || !ok_id || !ok_role) {
        trace_finish(trace, 0, "Validation failed.");
        return result_fail("Enter a name, Gmail/mobile and Manager or Staff role.");
    }

    if (!repo_user_find_by_identity(identity, &existing, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (found) {
        trace_finish(trace, 0, "Identity unavailable.");
        return result_fail_code(409, "Identity is unavailable.");
    }

    random_code(code, 12);
    hash_make(code, code_hash, sizeof code_hash);

    int rpc_ok = repo_invitation_create(name, identity, code_hash, role, actor->user_id, now, &rpc);
    c_memset(code_hash, 0, sizeof code_hash);
    if (!rpc_ok || !rpc.ok) {
        c_memset(code, 0, sizeof code);
        trace_finish(trace, 0, rpc.error[0] ? rpc.error : "Invitation RPC failed.");
        return result_fail_code(500, "Could not create invitation.");
    }

    if (code_out && code_cap > 0) c_strcpy(code_out, code_cap, code);
    if (user_id_out && user_id_cap > 0) c_strcpy(user_id_out, user_id_cap, rpc.id);
    c_memset(code, 0, sizeof code);

    trace_finish(trace, 1, "1 invited user and 1 invitation record created.");
    return result_created("Share this one-time invitation privately. The user must set a password and security answer.");
}

Result account_action(const AuthSession *actor, const char *action, const char *target_id,
                      const char *assign_role, ExecutionTrace *trace)
{
    User user;
    int found = 0;
    int64_t now = platform_now_unix();

    trace_set_meta(trace, "accounts/manage_accounts.c", "account_action()",
                   "repo_user_update_account_fields()", "users");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    int admin_ok = is_admin_session(actor);
    trace_add_validation(trace, "Role (Admin)", admin_ok);
    if (!admin_ok) {
        trace_finish(trace, 0, "Non-admin blocked from account actions.");
        return result_fail_code(403, ADMIN_ONLY_MSG);
    }

    if (!target_id || !target_id[0] || !action || !action[0]) {
        trace_finish(trace, 0, "Missing action or account ID.");
        return result_fail("Account not found.");
    }

    if (!repo_user_find_by_id(target_id, &user, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found) {
        trace_finish(trace, 0, "Account not found.");
        return result_fail_code(404, "Account not found.");
    }

    const char *new_role = "";
    const char *new_status = "";
    int pw_fails = user.password_fails;
    int ans_fails = user.answer_fails;
    int64_t lock_until = user.lock_until;

    if (c_strcmp(action, "unlock") == 0) {
        pw_fails = 0;
        ans_fails = 0;
        lock_until = 0;
    } else if (c_strcmp(action, "approve") == 0 &&
               c_strcmp(user.status, "pending") == 0 &&
               validate_staff_or_manager_role(assign_role)) {
        new_status = "active";
        new_role = assign_role;
    } else if (c_strcmp(action, "disable") == 0 &&
               c_strcmp(user.role, "admin") != 0) {
        new_status = "disabled";
    } else if (c_strcmp(action, "enable") == 0 &&
               c_strcmp(user.status, "disabled") == 0 &&
               c_strcmp(user.role, "admin") != 0 &&
               user.answer_hash[0] != 0) {
        new_status = "active";
    } else {
        trace_add_validation(trace, "Action Eligibility", 0);
        trace_finish(trace, 0, "Account action invalid for current role/status.");
        return result_fail("This account action is unavailable.");
    }

    trace_add_validation(trace, "Action Eligibility", 1);

    if (!repo_user_update_account_fields(user.id, "", new_role, new_status,
                                         pw_fails, ans_fails, lock_until, now)) {
        trace_finish(trace, 0, "Database update failed.");
        return result_fail_code(500, "Could not update account.");
    }

    trace_finish(trace, 1, "Account status/role/lock state updated.");
    return result_ok("Account updated.");
}
