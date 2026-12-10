#include "terminal/src/auth/auth_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/common/questions.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/authentication/first_admin.h"
#include "backend/core/authentication/login.h"
#include "backend/core/authentication/forgot_password.h"
#include "backend/core/authentication/change_password.h"
#include "backend/core/registration/registration.h"
#include "backend/core/registration/accept_invitation.h"
#include <stdio.h>
#include <string.h>

static void show_security_questions(void)
{
    puts("Security questions:");
    for (int i = 0; i < security_question_count(); ++i) {
        printf("  %d) %s\n", i, security_question(i));
    }
}

void terminal_first_admin_screen(int dev_trace)
{
    char name[84], id[116], pw[132], cf[132], q[16], ans[204];
    ExecutionTrace trace;
    User created;

    puts("\n=== FIRST ADMIN SETUP ===");
    puts("Create the first Admin account. Strong password required.");
    show_security_questions();

    if (ask_line("Name: ", name, sizeof name) &&
        ask_line("Gmail/mobile: ", id, sizeof id) &&
        ask_secret("Password: ", pw, sizeof pw) &&
        ask_secret("Confirm: ", cf, sizeof cf) &&
        strcmp(pw, cf) == 0 &&
        ask_line("Question (0-4): ", q, sizeof q) &&
        ask_secret("Answer: ", ans, sizeof ans)) {
        trace_init(&trace, dev_trace, "TERMINAL first_admin");
        Result r = auth_create_first_admin(name, id, pw, q, ans, &created, &trace);
        puts(r.message);
        demo_record_trace(&trace);
    } else {
        puts("Admin setup cancelled.");
    }
    memset(pw, 0, sizeof pw);
    memset(cf, 0, sizeof cf);
    memset(ans, 0, sizeof ans);
}

int terminal_login_screen(const char *auth_secret, int dev_trace, AuthSession *session_out)
{
    char id[116], pw[132], token[512];
    User user;
    ExecutionTrace trace;

    puts("\n--- SIGN IN ---");
    if (!ask_line("Gmail/mobile: ", id, sizeof id) || !ask_secret("Password: ", pw, sizeof pw)) {
        return 0;
    }

    trace_init(&trace, dev_trace, "TERMINAL login");
    Result r = auth_login(id, pw, auth_secret, &user, token, sizeof token, &trace);
    memset(pw, 0, sizeof pw);
    puts(r.message);
    demo_record_trace(&trace);

    if (!r.ok) return 0;

    c_memset(session_out, 0, sizeof *session_out);
    c_strcpy(session_out->user_id, sizeof session_out->user_id, user.id);
    c_strcpy(session_out->name, sizeof session_out->name, user.name);
    c_strcpy(session_out->identity, sizeof session_out->identity, user.identity);
    c_strcpy(session_out->role, sizeof session_out->role, user.role);
    session_out->permission_grants = user.permission_grants;
    session_out->token_version = user.token_version;
    return 1;
}

void terminal_register_screen(int dev_trace)
{
    char name[84], id[116], role[24], pw[132], cf[132], q[16], ans[204];
    ExecutionTrace trace;

    puts("\n--- REGISTER (Admin approval required) ---");
    if (!ask_line("Full name: ", name, sizeof name) ||
        !ask_line("Gmail/mobile: ", id, sizeof id) ||
        !ask_line("Role (manager/staff): ", role, sizeof role) ||
        !ask_secret("Password: ", pw, sizeof pw) ||
        !ask_secret("Confirm password: ", cf, sizeof cf)) {
        return;
    }
    show_security_questions();
    if (!ask_line("Question number 0-4: ", q, sizeof q) ||
        !ask_secret("Answer: ", ans, sizeof ans)) {
        memset(pw, 0, sizeof pw);
        memset(cf, 0, sizeof cf);
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL register");
    Result r = auth_register(name, id, role, pw, cf, q, ans, &trace);
    memset(pw, 0, sizeof pw);
    memset(cf, 0, sizeof cf);
    memset(ans, 0, sizeof ans);
    puts(r.message);
    demo_record_trace(&trace);
}

void terminal_forgot_password_screen(int dev_trace)
{
    char id[116], qtext[256], ans[204], rtoken[64], pw[132], cf[132];
    int qidx = -1;
    ExecutionTrace trace;
    Result r;

    puts("\n--- ACCOUNT RECOVERY ---");
    if (!ask_line("Gmail/mobile: ", id, sizeof id)) return;

    trace_init(&trace, dev_trace, "TERMINAL recovery_start");
    r = auth_recovery_start(id, &qidx, qtext, sizeof qtext, &trace);
    demo_record_trace(&trace);
    if (!r.ok) { puts(r.message); return; }

    printf("Security question: %s\n", qtext);
    if (!ask_secret("Answer: ", ans, sizeof ans)) return;

    trace_init(&trace, dev_trace, "TERMINAL recovery_verify");
    r = auth_recovery_verify(id, ans, rtoken, sizeof rtoken, &trace);
    memset(ans, 0, sizeof ans);
    demo_record_trace(&trace);
    if (!r.ok) { puts(r.message); return; }

    if (!ask_secret("New password: ", pw, sizeof pw) ||
        !ask_secret("Confirm new password: ", cf, sizeof cf)) {
        memset(rtoken, 0, sizeof rtoken);
        return;
    }
    trace_init(&trace, dev_trace, "TERMINAL recovery_reset");
    r = auth_recovery_reset(id, rtoken, pw, cf, &trace);
    memset(rtoken, 0, sizeof rtoken);
    memset(pw, 0, sizeof pw);
    memset(cf, 0, sizeof cf);
    puts(r.message);
    demo_record_trace(&trace);
}

void terminal_accept_invitation_screen(int dev_trace)
{
    char id[116], code[40], pw[132], cf[132], q[16], ans[204];
    ExecutionTrace trace;

    puts("\n--- ACCEPT INVITATION ---");
    if (!ask_line("Gmail/mobile: ", id, sizeof id) ||
        !ask_line("Invitation code: ", code, sizeof code) ||
        !ask_secret("New password: ", pw, sizeof pw) ||
        !ask_secret("Confirm password: ", cf, sizeof cf)) {
        return;
    }
    show_security_questions();
    if (!ask_line("Question 0-4: ", q, sizeof q) ||
        !ask_secret("Security answer: ", ans, sizeof ans)) {
        memset(pw, 0, sizeof pw);
        memset(cf, 0, sizeof cf);
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL accept_invitation");
    Result r = auth_accept_invitation(id, code, pw, cf, q, ans, &trace);
    memset(code, 0, sizeof code);
    memset(pw, 0, sizeof pw);
    memset(cf, 0, sizeof cf);
    memset(ans, 0, sizeof ans);
    puts(r.message);
    demo_record_trace(&trace);
}

int terminal_change_password_screen(const AuthSession *actor, int dev_trace)
{
    char old_pw[132], pw[132], cf[132];
    ExecutionTrace trace;

    puts("\n--- CHANGE PASSWORD ---");
    if (!ask_secret("Current password: ", old_pw, sizeof old_pw) ||
        !ask_secret("New password: ", pw, sizeof pw) ||
        !ask_secret("Confirm new password: ", cf, sizeof cf)) {
        memset(old_pw, 0, sizeof old_pw);
        return 0;
    }

    trace_init(&trace, dev_trace, "TERMINAL change_password");
    Result r = auth_change_password(actor, old_pw, pw, cf, &trace);
    memset(old_pw, 0, sizeof old_pw);
    memset(pw, 0, sizeof pw);
    memset(cf, 0, sizeof cf);
    puts(r.message);
    demo_record_trace(&trace);
    return r.ok;
}
