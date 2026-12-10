/*
 * MODULE: STOCKROOM 2.0 NATIVE C TERMINAL ENTRYPOINT
 *
 * RESPONSIBILITY:
 * Connects directly to the shared Supabase PostgreSQL database over TLS,
 * runs the reusable role-based interactive menu loop, re-fetches live state
 * from the shared database on each screen, and exposes local Demo/Debug tools.
 */
#include <stdio.h>
#include <string.h>

#include "backend/adapters/db_adapter.h"
#include "backend/adapters/env_config.h"
#include "backend/adapters/winhttp_supabase.h"
#include "backend/core/accounts/permissions.h"
#include "backend/core/authentication/first_admin.h"
#include "backend/database/repository.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "terminal/src/auth/auth_ui.h"
#include "terminal/src/products/products_ui.h"
#include "terminal/src/inventory/inventory_ui.h"
#include "terminal/src/inventory/adjustment_requests_ui.h"
#include "terminal/src/sales/sales_ui.h"
#include "terminal/src/orders/orders_ui.h"
#include "terminal/src/stock_history/stock_history_ui.h"
#include "terminal/src/reports/reports_ui.h"
#include "terminal/src/accounts/accounts_ui.h"

static void refresh_session_from_db(AuthSession *actor, int *still_active)
{
    User live;
    int found = 0;
    *still_active = 1;
    if (!repo_user_find_by_id(actor->user_id, &live, &found)) {
        puts("[WARNING] Could not verify account access with Supabase.");
        *still_active = 0;
        return;
    }
    if (!found || strcmp(live.status, "active") != 0 || live.token_version != actor->token_version) {
        *still_active = 0;
        return;
    }
    c_strcpy(actor->name, sizeof actor->name, live.name);
    c_strcpy(actor->role, sizeof actor->role, live.role);
    actor->permission_grants = live.permission_grants;
}

static void user_menu(AuthSession *actor, int dev_trace)
{
    for (;;) {
        int active = 1;
        refresh_session_from_db(actor, &active);
        if (!active) {
            puts("\nSession ended because account status or credentials changed.");
            return;
        }


        printf("\n--- %s MENU (%s | %s) [Shared PostgreSQL] ---\n",
               actor->name, actor->role, actor->user_id);
        puts(" 1) View products (live refresh)");
        if (account_has_permission(actor, PERM_PRODUCT_WRITE)) puts(" 2) Add product");
        if (account_has_permission(actor, PERM_PRODUCT_WRITE)) puts(" 3) Edit product");
        if (account_has_permission(actor, PERM_RECEIVE_STOCK)) puts(" 4) Receive stock");
        puts(" 5) Record sale");
        puts(" 6) View orders");
        puts(" 7) Stock movement history");
        if (account_has_permission(actor, PERM_VIEW_REPORTS)) puts(" 8) Reports");
        puts(" 9) Logout");
        if (account_has_permission(actor, PERM_ADJUST_STOCK)) puts("10) Adjust stock count");
        if (account_has_permission(actor, PERM_DELETE_PRODUCT)) puts("11) Delete zero-stock product");
        if (account_has_permission(actor, PERM_MANAGE_ACCOUNTS)) {
            puts("12) Manage accounts (approve/disable/enable/unlock/invite/rename/permissions)");
        }
        puts("13) Change password");
        if (account_has_permission(actor, PERM_EDIT_MOVEMENT_NOTE)) {
            puts("14) Edit movement note");
        }
        puts("15) Demo / Debug Menu (source code map & execution trace)");
        puts("16) Stock adjustment requests");

        int choice = ask_number("Choice: ", 1, 16);
        if (terminal_input_ended || choice == 9) return;

        switch (choice) {
        case 1:  terminal_view_products_screen(actor, dev_trace); break;
        case 2:  terminal_add_product_screen(actor, dev_trace); break;
        case 3:  terminal_edit_product_screen(actor, dev_trace); break;
        case 4:  terminal_receive_stock_screen(actor, dev_trace); break;
        case 5:  terminal_record_sale_screen(actor, dev_trace); break;
        case 6:  terminal_view_orders_screen(actor, dev_trace); break;
        case 7:  terminal_stock_history_screen(actor, dev_trace); break;
        case 8:  terminal_report_screen(actor, dev_trace); break;
        case 10: if (account_has_permission(actor, PERM_ADJUST_STOCK)) terminal_adjust_stock_screen(actor, dev_trace); else puts("Invalid menu choice for your role."); break;
        case 11: if (account_has_permission(actor, PERM_DELETE_PRODUCT)) terminal_delete_product_screen(actor, dev_trace); else puts("Invalid menu choice for your role."); break;
        case 12: if (account_has_permission(actor, PERM_MANAGE_ACCOUNTS)) terminal_manage_accounts_screen(actor, dev_trace); else puts("Invalid menu choice for your role."); break;
        case 13: if (terminal_change_password_screen(actor, dev_trace)) return; break;
        case 14: if (account_has_permission(actor, PERM_EDIT_MOVEMENT_NOTE)) terminal_edit_movement_note_screen(actor, dev_trace); else puts("Invalid menu choice for your role."); break;
        case 15: demo_debug_menu(); break;
        case 16: terminal_adjustment_requests_screen(actor, dev_trace); break;
        default: puts("Invalid menu choice."); break;
        }
    }
}

int main(void)
{
    StockroomEnvConfig cfg;
    ExecutionTrace trace;
    int has_admin = 0;

    puts("=== STOCKROOM 2.0 TERMINAL SYSTEM (Shared Supabase PostgreSQL) ===");

    if (!env_config_load(&cfg)) {
        puts("\n[CONFIG ERROR] Missing valid SUPABASE_URL or SUPABASE_SERVICE_ROLE_KEY.");
        puts("Copy .env.example to .env in the project root and set your Supabase credentials.");
        puts("Press Enter to exit...");
        getchar();
        return 1;
    }

    db_adapter_set_transport(winhttp_supabase_transport, &cfg);
    printf("[CONNECTED] %s\n", cfg.supabase_url);
    printf("[DEV TRACE] %s\n", cfg.dev_trace ? "ENABLED" : "DISABLED");

    trace_init(&trace, cfg.dev_trace, "TERMINAL startup");
    if (!auth_has_admin(&has_admin, &trace)) {
        puts("[DATABASE ERROR] Could not reach Supabase PostgreSQL. Verify URL, key, and schema migrations.");
        puts("Press Enter to exit...");
        getchar();
        return 1;
    }
    if (!has_admin) {
        terminal_first_admin_screen(cfg.dev_trace);
    }

    for (;;) {
        AuthSession session;
        puts("\n1) Sign in");
        puts("2) Register Manager/Staff (pending approval)");
        puts("3) Forgot password (after 3 wrong attempts)");
        puts("4) Accept Admin invitation");
        puts("5) Demo / Debug Menu");
        puts("0) Exit");

        int choice = ask_number("Choice: ", 0, 5);
        if (terminal_input_ended || choice == 0) break;

        if (choice == 2) { terminal_register_screen(cfg.dev_trace); continue; }
        if (choice == 3) { terminal_forgot_password_screen(cfg.dev_trace); continue; }
        if (choice == 4) { terminal_accept_invitation_screen(cfg.dev_trace); continue; }
        if (choice == 5) { demo_debug_menu(); continue; }
        if (choice == 1 && terminal_login_screen(cfg.auth_secret, cfg.dev_trace, &session)) {
            user_menu(&session, cfg.dev_trace);
        }
    }

    puts("Goodbye.");
    return 0;
}
