#include "backend/adapters/db_adapter.h"
#include "backend/adapters/memory_db_adapter.h"
#include "backend/core/authentication/first_admin.h"
#include "backend/core/authentication/login.h"
#include "backend/core/authentication/forgot_password.h"
#include "backend/core/authentication/change_password.h"
#include "backend/core/registration/registration.h"
#include "backend/core/registration/accept_invitation.h"
#include "backend/core/accounts/manage_accounts.h"
#include "backend/core/products/add_product.h"
#include "backend/core/accounts/permissions.h"
#include "backend/database/repository.h"
#include "backend/core/products/view_products.h"
#include "backend/core/products/edit_product.h"
#include "backend/core/products/delete_product.h"
#include "backend/core/inventory/receive_stock.h"
#include "backend/core/inventory/adjust_stock.h"
#include "backend/core/sales/record_sale.h"
#include "backend/core/reports/reports.h"
#include <assert.h>
#include <stdio.h>

static MemoryDatabase g_mdb;
static ProductList    g_plist;
static ReportSummary  g_rep;

static AuthSession make_session(const User *u)
{
    AuthSession s;
    c_memset(&s, 0, sizeof s);
    c_strcpy(s.user_id, sizeof s.user_id, u->id);
    c_strcpy(s.name, sizeof s.name, u->name);
    c_strcpy(s.identity, sizeof s.identity, u->identity);
    c_strcpy(s.role, sizeof s.role, u->role);
    s.token_version = u->token_version;
    return s;
}

int main(void)
{
    ExecutionTrace trace;
    const char *secret = "test-secret-key-for-unit-suite-123456";
    User admin_u, mgr_u, staff_u;
    char tok[512];

    memory_db_init(&g_mdb);
    db_adapter_set_transport(memory_db_transport, &g_mdb);

    /* 1. Empty DB & First Admin */
    int has_adm = 1;
    trace_init(&trace, 1, "UNIT");
    assert(auth_has_admin(&has_adm, &trace) == 1 && has_adm == 0);

    Result r = auth_create_first_admin("Root Admin", "admin@gmail.com", "AdminPass1!", "0", "dhaka", &admin_u, &trace);
    assert(r.ok == 1);
    assert(auth_has_admin(&has_adm, &trace) == 1 && has_adm == 1);

    /* Duplicate first admin blocked */
    r = auth_create_first_admin("Second Admin", "admin2@gmail.com", "AdminPass1!", "0", "dhaka", NULL, &trace);
    assert(r.ok == 0 && r.http_status == 409);

    AuthSession admin = make_session(&admin_u);

    /* 2. Registration, Approval & Invitation */
    r = auth_register("Staff One", "01711111111", "staff", "StaffPass1!", "StaffPass1!", "1", "sunny", &trace);
    assert(r.ok == 1);
    /* Duplicate identity blocked */
    r = auth_register("Dup", "+8801711111111", "staff", "StaffPass1!", "StaffPass1!", "1", "sunny", &trace);
    assert(r.ok == 0 && r.http_status == 409);
    /* Pending login blocked */
    r = auth_login("01711111111", "StaffPass1!", secret, &staff_u, tok, sizeof tok, &trace);
    assert(r.ok == 0);

    /* Approve U2 as staff */
    r = account_action(&admin, "approve", "U2", "staff", &trace);
    assert(r.ok == 1);
    r = auth_login("01711111111", "StaffPass1!", secret, &staff_u, tok, sizeof tok, &trace);
    assert(r.ok == 1);
    AuthSession staff = make_session(&staff_u);

    /* Invite Manager & Accept */
    char inv_code[32], inv_uid[24];
    r = account_invite(&admin, "Mgr One", "mgr@gmail.com", "manager", inv_code, sizeof inv_code, inv_uid, sizeof inv_uid, &trace);
    assert(r.ok == 1 && c_strlen(inv_code) == 12);
    r = auth_accept_invitation("mgr@gmail.com", inv_code, "MgrPass1!", "MgrPass1!", "2", "turing", &trace);
    assert(r.ok == 1);
    r = auth_login("mgr@gmail.com", "MgrPass1!", secret, &mgr_u, tok, sizeof tok, &trace);
    assert(r.ok == 1);
    AuthSession manager = make_session(&mgr_u);

    /* 3. Login 3-strike lock + Recovery */
    for (int i = 0; i < 3; ++i) {
        r = auth_login("mgr@gmail.com", "WrongPass1!", secret, NULL, NULL, 0, &trace);
        assert(r.ok == 0);
    }
    r = auth_login("mgr@gmail.com", "MgrPass1!", secret, NULL, NULL, 0, &trace);
    assert(r.ok == 0 && r.http_status == 423);

    int qidx = -1; char qtxt[256], rtok[64];
    r = auth_recovery_start("mgr@gmail.com", &qidx, qtxt, sizeof qtxt, &trace);
    assert(r.ok == 1 && qidx == 2);
    r = auth_recovery_verify("mgr@gmail.com", "turing", rtok, sizeof rtok, &trace);
    assert(r.ok == 1);
    r = auth_recovery_reset("mgr@gmail.com", rtok, "MgrPass2@", "MgrPass2@", &trace);
    assert(r.ok == 1);
    r = auth_login("mgr@gmail.com", "MgrPass2@", secret, &mgr_u, tok, sizeof tok, &trace);
    assert(r.ok == 1);

    /* 4. Product CRUD & Inventory */
    Product p;
    r = product_add(&staff, "SKU-1", "Thermal Printer", "Hardware", "250.00", "3", &p, &trace);
    assert(!r.ok && r.http_status == 403);
    r = product_add(&manager, "SKU-1", "Thermal Printer", "Hardware", "250.00", "3", &p, &trace);
    assert(!r.ok && r.http_status == 403);
    r = account_set_permissions(&admin, manager.user_id, PERM_PRODUCT_WRITE | PERM_ADJUST_STOCK, &trace);
    assert(r.ok);
    r = account_set_permissions(&manager, staff.user_id, PERM_RECEIVE_STOCK, &trace);
    assert(!r.ok && r.http_status == 403);
    r = account_set_permissions(&admin, staff.user_id, PERM_DELETE_PRODUCT, &trace);
    assert(!r.ok);
    int found = 0;
    assert(repo_user_find_by_id(manager.user_id, &mgr_u, &found) && found);
    manager.permission_grants = mgr_u.permission_grants;
    r = product_add(&manager, "SKU-1", "Thermal Printer", "Hardware", "250.00", "3", &p, &trace);
    assert(r.ok == 1 && p.price_cents == 25000 && p.quantity == 3);
    /* Duplicate product ID rejected */
    r = product_add(&manager, "SKU-1", "Dup", "Hardware", "10.00", "1", &p, &trace);
    assert(r.ok == 0 && r.http_status == 409);

    int64_t after_q = 0;
    r = inventory_receive_stock(&staff, "SKU-1", "7", "Restock", &after_q, &trace);
    assert(!r.ok && r.http_status == 403);
    r = account_set_permissions(&admin, staff.user_id, PERM_RECEIVE_STOCK, &trace);
    assert(r.ok);
    assert(repo_user_find_by_id(staff.user_id, &staff_u, &found) && found);
    staff.permission_grants = staff_u.permission_grants;
    r = inventory_receive_stock(&staff, "SKU-1", "7", "Restock", &after_q, &trace);
    assert(r.ok == 1 && after_q == 10);

    /* Staff blocked from adjust_stock & delete_product */
    r = inventory_adjust_stock(&staff, "SKU-1", "8", "Audit", &after_q, &trace);
    assert(r.ok == 0 && r.http_status == 403);
    r = product_delete(&staff, "SKU-1", &trace);
    assert(r.ok == 0 && r.http_status == 403);

    /* Manager can adjust stock */
    r = inventory_adjust_stock(&manager, "SKU-1", "9", "Audit correction", &after_q, &trace);
    assert(r.ok == 1 && after_q == 9);

    /* 5. Sales & Role Restrictions */
    char oid[24];
    int64_t total_c = 0;
    /* Manager can create and cancel a draft without changing stock. */
    r = sale_create_draft(&manager, "SKU-1:1", oid, sizeof oid, &total_c, &trace);
    assert(r.ok);
    r = sale_cancel(&manager, oid, &trace);
    assert(r.ok);

    /* Insufficient stock rejected */
    r = sale_create_draft(&staff, "SKU-1:99", oid, sizeof oid, &total_c, &trace);
    assert(r.ok == 0);

    /* Valid draft & complete */
    r = sale_create_draft(&staff, "SKU-1:4", oid, sizeof oid, &total_c, &trace);
    assert(r.ok == 1 && total_c == 100000);
    r = sale_complete(&staff, oid, &trace);
    assert(r.ok == 1);
    /* Duplicate complete rejected */
    r = sale_complete(&staff, oid, &trace);
    assert(r.ok == 0 && r.http_status == 409);

    /* Check remaining stock is 5 */
    ProductFilter pf;
    c_memset(&pf, 0, sizeof pf);
    r = product_list(&admin, &pf, &g_plist, &trace);
    assert(r.ok == 1 && g_plist.count == 1 && g_plist.items[0].quantity == 5);

    /* Cannot delete product with non-zero stock */
    r = product_delete(&manager, "SKU-1", &trace);
    assert(r.ok == 0 && r.http_status == 403);
    r = product_delete(&admin, "SKU-1", &trace);
    assert(r.ok == 0 && r.http_status == 409);

    /* 6. Reports (Admin/Manager only) */
    r = report_generate(&staff, 0, 0, &g_rep, &trace);
    assert(r.ok == 0 && r.http_status == 403);
    r = report_generate(&manager, 0, 0, &g_rep, &trace);
    assert(r.ok == 1 && g_rep.total_units == 5 && g_rep.completed_orders == 1 && g_rep.completed_sales_cents == 100000);

    /* 7. Database Failure Simulation */
    memory_db_set_fail_mode(&g_mdb, 1);
    r = product_list(&admin, &pf, &g_plist, &trace);
    assert(r.ok == 0 && r.http_status == 503);
    memory_db_set_fail_mode(&g_mdb, 0);

    puts("[PASS] test_business_logic");
    return 0;
}
