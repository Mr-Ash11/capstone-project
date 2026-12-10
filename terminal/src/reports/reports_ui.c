#include "terminal/src/reports/reports_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/reports/reports.h"
#include "backend/database/repository.h"
#include <stdio.h>
#include <string.h>

static ReportSummary g_term_summary;
static ProductList   g_term_rep_products;
static OrderList     g_term_rep_orders;
static MovementList  g_term_rep_moves;
static UserList      g_term_rep_users;
static char          g_term_rep_text[200000];

void terminal_report_screen(const AuthSession *actor, int dev_trace)
{
    ExecutionTrace trace;
    trace_init(&trace, dev_trace, "TERMINAL reports");
    Result r = report_generate(actor, 0, 0, &g_term_summary, &trace);
    if (!r.ok) {
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    printf("\n--- STOCKROOM INVENTORY & SALES REPORT ---\n");
    printf("Active products : %d\n", g_term_summary.active_products);
    printf("Total units     : %lld\n", (long long)g_term_summary.total_units);
    printf("Stock value     : BDT %lld.%02lld\n",
           (long long)(g_term_summary.stock_value_cents / 100),
           (long long)(g_term_summary.stock_value_cents % 100));

    puts("\nCategory | Units | Stock value (BDT)");
    for (int i = 0; i < g_term_summary.category_count; ++i) {
        printf("%s | %lld | %lld.%02lld\n",
               g_term_summary.categories[i].category,
               (long long)g_term_summary.categories[i].units,
               (long long)(g_term_summary.categories[i].value_cents / 100),
               (long long)(g_term_summary.categories[i].value_cents % 100));
    }

    printf("\nLow stock (<%d):\n", LOW_STOCK_LIMIT);
    if (g_term_summary.low_count == 0) puts("  (None)");
    for (int i = 0; i < g_term_summary.low_count; ++i) {
        const Product *p = &g_term_summary.low_stock_products[i];
        printf("  %s - %s: %lld\n", p->id, p->name, (long long)p->quantity);
    }

    printf("\nCompleted orders: %d | Draft: %d | Cancelled: %d\n",
           g_term_summary.completed_orders, g_term_summary.draft_orders, g_term_summary.cancelled_orders);
    printf("Completed sales : BDT %lld.%02lld\n",
           (long long)(g_term_summary.completed_sales_cents / 100),
           (long long)(g_term_summary.completed_sales_cents % 100));

    demo_record_trace(&trace);

    if (ask_number("\nExport full TXT report? 1) Yes  2) No: ", 1, 2) == 1) {
        char filename[256];
        if (!ask_line("Report filename (e.g. stockroom-report.txt): ", filename, sizeof filename)) return;
        if (strstr(filename, "..") || strchr(filename, '/') || strchr(filename, '\\')) {
            puts("Use a simple filename in the current folder.");
            return;
        }
        FILE *check = fopen(filename, "rb");
        if (check) {
            fclose(check);
            puts("File already exists; choose a different filename to avoid overwriting.");
            return;
        }
        repo_product_list_active(&g_term_rep_products);
        repo_order_list("", &g_term_rep_orders);
        repo_movement_list("", &g_term_rep_moves);
        repo_user_list_all(&g_term_rep_users);
        report_format_text(&g_term_summary, &g_term_rep_products, &g_term_rep_orders,
                           &g_term_rep_moves, &g_term_rep_users, g_term_rep_text, sizeof g_term_rep_text);
        FILE *out = fopen(filename, "wb");
        if (!out) { puts("Could not write report file."); return; }
        fputs(g_term_rep_text, out);
        fclose(out);
        printf("Full report exported to: %s\n", filename);
    }
}
