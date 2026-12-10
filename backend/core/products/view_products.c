/*
 * MODULE: VIEW PRODUCTS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Queries active products from PostgreSQL and performs case-insensitive
 * search, category filtering, low-stock checks, and sorting in C.
 */
#include "backend/core/products/view_products.h"
#include "backend/database/repository.h"

static int contains_icase(const char *haystack, const char *needle)
{
    size_t nlen;
    if (!needle || !needle[0]) return 1;
    if (!haystack) return 0;
    nlen = c_strlen(needle);
    for (size_t i = 0; haystack[i]; ++i) {
        size_t j = 0;
        while (j < nlen && haystack[i + j] &&
               c_tolower((unsigned char)haystack[i + j]) == c_tolower((unsigned char)needle[j])) {
            j++;
        }
        if (j == nlen) return 1;
    }
    return 0;
}

static int compare_products(const Product *a, const Product *b, const char *sort_by)
{
    if (!sort_by || !sort_by[0] || c_strcmp(sort_by, "id") == 0) {
        return c_strcmp(a->id, b->id);
    }
    if (c_strcmp(sort_by, "name") == 0) return c_strcmp(a->name, b->name);
    if (c_strcmp(sort_by, "category") == 0) return c_strcmp(a->category, b->category);
    if (c_strcmp(sort_by, "qty_asc") == 0) return (a->quantity > b->quantity) - (a->quantity < b->quantity);
    if (c_strcmp(sort_by, "qty_desc") == 0) return (b->quantity > a->quantity) - (b->quantity < a->quantity);
    if (c_strcmp(sort_by, "price_asc") == 0) return (a->price_cents > b->price_cents) - (a->price_cents < b->price_cents);
    if (c_strcmp(sort_by, "price_desc") == 0) return (b->price_cents > a->price_cents) - (b->price_cents < a->price_cents);
    return c_strcmp(a->id, b->id);
}

static void sort_products(ProductList *list, const char *sort_by)
{
    for (int i = 1; i < list->count; ++i) {
        Product key = list->items[i];
        int j = i - 1;
        while (j >= 0 && compare_products(&list->items[j], &key, sort_by) > 0) {
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = key;
    }
}

static ProductList g_raw_products;

Result product_list(const AuthSession *actor, const ProductFilter *filter,
                    ProductList *out_list, ExecutionTrace *trace)
{
    char msg[128];

    trace_set_meta(trace, "products/view_products.c", "product_list()",
                   "repo_product_list_active()", "products");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }

    if (!repo_product_list_active(&g_raw_products)) {
        trace_finish(trace, 0, "Database query failed.");
        return result_fail_code(503, "Database connection failed.");
    }

    out_list->count = 0;
    for (int i = 0; i < g_raw_products.count; ++i) {
        const Product *p = &g_raw_products.items[i];
        if (!p->active) continue;
        if (filter) {
            if (filter->low_stock_only && p->quantity >= LOW_STOCK_LIMIT) continue;
            if (filter->category[0] && c_strcmp(p->category, filter->category) != 0) continue;
            if (filter->search[0] &&
                !contains_icase(p->id, filter->search) &&
                !contains_icase(p->name, filter->search) &&
                !contains_icase(p->category, filter->search)) {
                continue;
            }
        }
        out_list->items[out_list->count++] = *p;
    }

    if (filter && filter->sort_by[0]) {
        sort_products(out_list, filter->sort_by);
    }

    c_snprintf(msg, sizeof msg, "%d active product(s) returned.", out_list->count);
    trace_finish(trace, 1, msg);
    return result_ok("Products loaded.");
}

Result product_find(const AuthSession *actor, const char *id,
                    Product *out_product, ExecutionTrace *trace)
{
    int found = 0;
    trace_set_meta(trace, "products/view_products.c", "product_find()",
                   "repo_product_find_by_id()", "products");

    if (!actor || !actor->user_id[0]) {
        trace_finish(trace, 0, "Authentication required.");
        return result_fail_code(401, "Authentication required.");
    }
    if (!id || !id[0]) {
        trace_finish(trace, 0, "Missing product ID.");
        return result_fail("Product not found.");
    }
    if (!repo_product_find_by_id(id, out_product, &found)) {
        trace_finish(trace, 0, "Database lookup failed.");
        return result_fail_code(503, "Database connection failed.");
    }
    if (!found || !out_product->active) {
        trace_finish(trace, 0, "Product not found or deleted.");
        return result_fail_code(404, "Product not found.");
    }
    trace_finish(trace, 1, "1 product loaded.");
    return result_ok("Product loaded.");
}
