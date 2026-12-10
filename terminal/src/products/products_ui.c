#include "terminal/src/products/products_ui.h"
#include "terminal/src/common/input.h"
#include "terminal/src/common/demo_debug_ui.h"
#include "backend/core/products/view_products.h"
#include "backend/core/products/add_product.h"
#include "backend/core/products/edit_product.h"
#include "backend/core/products/delete_product.h"
#include <stdio.h>

static ProductList g_term_products;

void terminal_view_products_screen(const AuthSession *actor, int dev_trace)
{
    ProductFilter filter;
    ExecutionTrace trace;
    c_memset(&filter, 0, sizeof filter);

    trace_init(&trace, dev_trace, "TERMINAL view_products");
    Result r = product_list(actor, &filter, &g_term_products, &trace);
    if (!r.ok) {
        puts(r.message);
        demo_record_trace(&trace);
        return;
    }

    puts("\nID | Product | Category | Qty | Price (BDT) | Status");
    puts("----------------------------------------------------------------");
    if (g_term_products.count == 0) {
        puts("(No active products in shared database)");
    }
    for (int i = 0; i < g_term_products.count; ++i) {
        const Product *p = &g_term_products.items[i];
        printf("%s | %s | %s | %lld | %lld.%02lld | %s\n",
               p->id, p->name, p->category, (long long)p->quantity,
               (long long)(p->price_cents / 100), (long long)(p->price_cents % 100),
               p->quantity < LOW_STOCK_LIMIT ? "LOW STOCK" : "In stock");
    }
    demo_record_trace(&trace);
}

void terminal_add_product_screen(const AuthSession *actor, int dev_trace)
{
    char id[68], name[84], category[64], price[32], qty[32];
    Product created;
    ExecutionTrace trace;

    puts("\n--- ADD PRODUCT ---");
    if (!ask_line("Product ID (letters/digits/_/-): ", id, sizeof id) ||
        !ask_line("Product name: ", name, sizeof name) ||
        !ask_line("Category: ", category, sizeof category) ||
        !ask_line("Unit price (BDT, e.g. 12.50): ", price, sizeof price) ||
        !ask_optional("Initial stock quantity (default 0): ", qty, sizeof qty)) {
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL add_product");
    Result r = product_add(actor, id, name, category, price, qty, &created, &trace);
    puts(r.message);
    demo_record_trace(&trace);
}

void terminal_edit_product_screen(const AuthSession *actor, int dev_trace)
{
    char id[68], name[84], category[64], price[32];
    Product updated;
    ExecutionTrace trace;

    puts("\n--- EDIT PRODUCT ---");
    if (!ask_line("Product ID to edit: ", id, sizeof id) ||
        !ask_optional("New name (Enter to keep current): ", name, sizeof name) ||
        !ask_optional("New category (Enter to keep current): ", category, sizeof category) ||
        !ask_optional("New unit price BDT (Enter to keep current): ", price, sizeof price)) {
        return;
    }

    trace_init(&trace, dev_trace, "TERMINAL edit_product");
    Result r = product_update(actor, id, name, category, price, &updated, &trace);
    puts(r.message);
    demo_record_trace(&trace);
}

void terminal_delete_product_screen(const AuthSession *actor, int dev_trace)
{
    char id[68];
    ExecutionTrace trace;

    puts("\n--- DELETE ZERO-STOCK PRODUCT ---");
    if (!ask_line("Product ID to delete: ", id, sizeof id)) return;

    trace_init(&trace, dev_trace, "TERMINAL delete_product");
    Result r = product_delete(actor, id, &trace);
    puts(r.message);
    demo_record_trace(&trace);
}
