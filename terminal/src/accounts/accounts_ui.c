#include "terminal/src/accounts/accounts_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/accounts/manage_accounts.h"
#include <stdio.h>
#include <string.h>

static UserList g_term_users;

void terminal_manage_accounts_screen(const AuthSession *actor, int dev_trace)
{
    char action[24], id[32], role[24], name[84], identity[116], code[32], uid[24];
    ExecutionTrace trace;

    trace_init(&trace, dev_trace, "TERMINAL account_list");
    Result r = account_list(actor, &g_term_users, &trace);
    if (!r.ok) {
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    puts("\nID | Name | Identity | Role | Status | Password Fails");
    puts("-------------------------------------------------------------------");
    for (int i = 0; i < g_term_users.count; ++i) {
        const User *u = &g_term_users.items[i];
        printf("%s | %s | %s | %s | %s | %d\n",
               u->id, u->name, u->identity, u->role, u->status, u->password_fails);
    }
    demo_record_trace(&trace);

    if (!ask_line("\nAction (approve/disable/enable/unlock/invite/rename): ", action, sizeof action)) {
        return;
    }

    if (strcmp(action, "rename") == 0) {
        if (!ask_line("Account ID: ", id, sizeof id) ||
            !ask_line("New display name: ", name, sizeof name)) return;
        trace_init(&trace, dev_trace, "TERMINAL account_rename");
        r = account_rename(actor, id, name, &trace);
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    if (strcmp(action, "invite") == 0) {
        if (!ask_line("Name: ", name, sizeof name) ||
            !ask_line("Gmail/mobile: ", identity, sizeof identity) ||
            !ask_line("Role (manager/staff): ", role, sizeof role)) return;
        trace_init(&trace, dev_trace, "TERMINAL account_invite");
        r = account_invite(actor, name, identity, role, code, sizeof code, uid, sizeof uid, &trace);
        if (r.ok) {
            printf("User %s invited. ONE-TIME CODE (share privately): %s\n", uid, code);
        } else {
            puts(r.message);
        }
        memset(code, 0, sizeof code);
        demo_record_trace(&trace);
        return;
    }

    if (!ask_line("Target account ID: ", id, sizeof id)) return;
    role[0] = 0;
    if (strcmp(action, "approve") == 0 &&
        !ask_line("Assign role (manager/staff): ", role, sizeof role)) return;

    trace_init(&trace, dev_trace, "TERMINAL account_action");
    r = account_action(actor, action, id, role, &trace);
    puts(r.message);
    demo_record_trace(&trace);
}
