/*
 * MODULE: TERMINAL DEMO & DEBUG INSPECTOR IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Displays real execution traces, source file paths, SQL tables affected,
 * and quick feature traceability info during local viva demonstrations.
 */
#include "terminal/src/common/demo_debug_ui.h"
#include "terminal/src/common/input.h"
#include "backend/core/common/core_libc.h"
#include <stdio.h>

static ExecutionTrace g_last_trace;
static int g_has_last_trace = 0;

void demo_record_trace(const ExecutionTrace *trace)
{
    if (!trace) return;
    g_last_trace = *trace;
    g_has_last_trace = 1;
    if (trace->enabled) {
        demo_print_trace_summary(trace);
    }
}

void demo_print_trace_summary(const ExecutionTrace *trace)
{
    if (!trace || !trace->enabled) return;
    printf("\n[EXECUTION TRACE] %s (ts=%lld)\n", trace->request_id, (long long)trace->timestamp);
    printf("  Module     : backend/core/%s\n", trace->module);
    printf("  Function   : %s\n", trace->function_name);
    if (trace->check_count > 0) {
        printf("  Validation :");
        for (int i = 0; i < trace->check_count; ++i) {
            printf(" [%s: %s]", trace->checks[i].field,
                   trace->checks[i].passed ? "PASSED" : "FAILED");
        }
        puts("");
    }
    printf("  Repository : %s\n", trace->repository_fn);
    printf("  SQL Tables : %s\n", trace->tables);
    printf("  Result     : %s\n", trace->result_status);
    printf("  DB Effect  : %s\n", trace->db_effect);
}

void demo_debug_menu(void)
{
    for (;;) {
        puts("\n=== DEMO / DEBUG MENU (LOCAL PRESENTATION MODE) ===");
        puts("1) Show last feature's C source location");
        puts("2) Show last feature execution trace");
        puts("3) Show last database operation & SQL tables");
        puts("4) Show feature-to-file quick reference");
        puts("5) Return to main menu");

        int c = ask_number("Choice: ", 1, 5);
        if (terminal_input_ended || c == 5) return;

        switch (c) {
        case 1:
            if (!g_has_last_trace) puts("No operation executed yet in this session.");
            else {
                printf("\n[SOURCE LOCATION]\n");
                printf("  C File   : backend/core/%s\n", g_last_trace.module);
                printf("  Function : %s\n", g_last_trace.function_name);
                printf("  Repo     : backend/database/repository.c -> %s\n", g_last_trace.repository_fn);
            }
            break;
        case 2:
            if (!g_has_last_trace) puts("No operation executed yet in this session.");
            else {
                ExecutionTrace copy = g_last_trace;
                copy.enabled = 1;
                demo_print_trace_summary(&copy);
            }
            break;
        case 3:
            if (!g_has_last_trace) puts("No operation executed yet in this session.");
            else {
                printf("\n[DATABASE OPERATION]\n");
                printf("  Repository Function : %s\n", g_last_trace.repository_fn);
                printf("  Tables Affected     : %s\n", g_last_trace.tables);
                printf("  Outcome             : %s (%s)\n", g_last_trace.result_status, g_last_trace.db_effect);
            }
            break;
        case 4:
            puts("\n[FEATURE -> C SOURCE QUICK MAP]");
            puts("  Login               -> backend/core/authentication/login.c -> auth_login()");
            puts("  Register            -> backend/core/registration/registration.c -> auth_register()");
            puts("  Accept Invitation   -> backend/core/registration/accept_invitation.c -> auth_accept_invitation()");
            puts("  Forgot Password     -> backend/core/authentication/forgot_password.c -> auth_recovery_*()");
            puts("  Add Product         -> backend/core/products/add_product.c -> product_add()");
            puts("  Edit Product        -> backend/core/products/edit_product.c -> product_update()");
            puts("  View Products       -> backend/core/products/view_products.c -> product_list()");
            puts("  Delete Product      -> backend/core/products/delete_product.c -> product_delete()");
            puts("  Receive Stock       -> backend/core/inventory/receive_stock.c -> inventory_receive_stock()");
            puts("  Adjust Stock        -> backend/core/inventory/adjust_stock.c -> inventory_adjust_stock()");
            puts("  Record Sale         -> backend/core/sales/record_sale.c -> sale_create_draft() / sale_complete()");
            puts("  View Orders         -> backend/core/orders/view_orders.c -> order_get_all()");
            puts("  Stock History       -> backend/core/stock_history/stock_history.c -> stock_history_get()");
            puts("  Edit Movement Note  -> backend/core/stock_history/edit_movement_note.c -> movement_note_update()");
            puts("  Reports             -> backend/core/reports/reports.c -> report_generate()");
            puts("  Manage Accounts     -> backend/core/accounts/manage_accounts.c -> account_*()");
            break;
        default:
            puts("Invalid choice.");
            break;
        }
    }
}
