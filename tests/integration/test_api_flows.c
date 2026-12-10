#include "backend/api/api_router.h"
#include "backend/adapters/db_adapter.h"
#include "backend/adapters/memory_db_adapter.h"
#include "backend/core/common/core_libc.h"
#include "backend/core/common/json.h"
#include <assert.h>
#include <stdio.h>

static MemoryDatabase g_mdb;
static ApiRequest     g_req;
static ApiResponse    g_resp;

static void call_api(const char *method, const char *path, const char *token,
                     const char *body, int dev_trace)
{
    c_memset(&g_req, 0, sizeof g_req);
    c_strcpy(g_req.method, sizeof g_req.method, method);
    c_strcpy(g_req.path, sizeof g_req.path, path);
    if (token) c_strcpy(g_req.session_token, sizeof g_req.session_token, token);
    if (body) c_strcpy(g_req.body, sizeof g_req.body, body);
    c_strcpy(g_req.auth_secret, sizeof g_req.auth_secret, "integration-secret-key-9876543210");
    g_req.dev_trace = dev_trace;
    api_handle_request(&g_req, &g_resp);
}

int main(void)
{
    char admin_tok[512], staff1_tok[512], staff2_tok[512];
    int ok = 0;

    memory_db_init(&g_mdb);
    db_adapter_set_transport(memory_db_transport, &g_mdb);

    /* Unauthenticated access blocked */
    call_api("GET", "/api/products", "", "", 1);
    assert(g_resp.http_status == 401);

    /* Create Admin & Login */
    call_api("POST", "/api/auth/first-admin", "",
             "{\"name\":\"Admin\",\"identity\":\"adm@gmail.com\",\"password\":\"AdminPass1!\",\"question\":\"0\",\"answer\":\"dhaka\"}", 1);
    assert(g_resp.http_status == 201);
    assert(c_strstr(g_resp.body, "\"trace\":") != NULL);

    call_api("POST", "/api/auth/login", "",
             "{\"identity\":\"adm@gmail.com\",\"password\":\"AdminPass1!\"}", 0);
    assert(g_resp.http_status == 200 && g_resp.set_cookie_token[0] != 0);
    assert(c_strstr(g_resp.body, "\"trace\":") == NULL); /* dev_trace=0 must omit trace */
    c_strcpy(admin_tok, sizeof admin_tok, g_resp.set_cookie_token);

    /* Register & Approve two Staff users to test IDOR isolation */
    call_api("POST", "/api/auth/register", "",
             "{\"name\":\"Staff A\",\"identity\":\"01710000001\",\"role\":\"staff\",\"password\":\"StaffPass1!\",\"confirm\":\"StaffPass1!\",\"question\":\"0\",\"answer\":\"cat\"}", 0);
    assert(g_resp.http_status == 201);
    call_api("POST", "/api/auth/register", "",
             "{\"name\":\"Staff B\",\"identity\":\"01710000002\",\"role\":\"staff\",\"password\":\"StaffPass1!\",\"confirm\":\"StaffPass1!\",\"question\":\"0\",\"answer\":\"dog\"}", 0);
    assert(g_resp.http_status == 201);

    call_api("POST", "/api/accounts/U2/action", admin_tok, "{\"action\":\"approve\",\"role\":\"staff\"}", 0);
    assert(g_resp.http_status == 200);
    call_api("POST", "/api/accounts/U3/action", admin_tok, "{\"action\":\"approve\",\"role\":\"staff\"}", 0);
    assert(g_resp.http_status == 200);

    call_api("POST", "/api/auth/login", "", "{\"identity\":\"01710000001\",\"password\":\"StaffPass1!\"}", 0);
    c_strcpy(staff1_tok, sizeof staff1_tok, g_resp.set_cookie_token);
    call_api("POST", "/api/auth/login", "", "{\"identity\":\"01710000002\",\"password\":\"StaffPass1!\"}", 0);
    c_strcpy(staff2_tok, sizeof staff2_tok, g_resp.set_cookie_token);

    /* Admin adds product, Staff A creates draft & completes sale */
    call_api("POST", "/api/products", admin_tok,
             "{\"id\":\"P-100\",\"name\":\"Barcode Reader\",\"category\":\"Hardware\",\"price\":\"100.00\",\"quantity\":\"10\"}", 1);
    assert(g_resp.http_status == 201);
    assert(c_strstr(g_resp.body, "products/add_product.c") != NULL);

    call_api("POST", "/api/sales/draft", staff1_tok, "{\"items_spec\":\"P-100:2\"}", 0);
    assert(g_resp.http_status == 201);

    /* Staff B cannot complete Staff A's order (IDOR protection) */
    call_api("POST", "/api/sales/O1/complete", staff2_tok, "{}", 0);
    assert(g_resp.http_status == 403);

    /* Staff B sees 0 orders, Staff A sees O1 */
    call_api("GET", "/api/orders", staff2_tok, "", 0);
    assert(g_resp.http_status == 200 && c_strstr(g_resp.body, "\"O1\"") == NULL);
    call_api("GET", "/api/orders", staff1_tok, "", 0);
    assert(g_resp.http_status == 200 && c_strstr(g_resp.body, "\"O1\"") != NULL);

    /* Staff A completes O1 */
    call_api("POST", "/api/sales/O1/complete", staff1_tok, "{}", 0);
    assert(g_resp.http_status == 200);

    /* Staff cannot edit movement note; Admin can */
    call_api("PATCH", "/api/stock-history/M1/note", staff1_tok, "{\"note\":\"Attempt\"}", 0);
    assert(g_resp.http_status == 403);
    call_api("PATCH", "/api/stock-history/M1/note", admin_tok, "{\"note\":\"Verified opening stock\"}", 0);
    assert(g_resp.http_status == 200 && json_get_bool(g_resp.body, "ok", &ok) && ok == 1);

    /* Grants are restricted by role and take effect on the existing session. */
    const char *receipt = "{\"product_id\":\"P-100\",\"quantity\":\"1\",\"note\":\"Supplier delivery\"}";
    call_api("POST", "/api/inventory/receive", staff1_tok, receipt, 0);
    assert(g_resp.http_status == 403);
    call_api("PATCH", "/api/accounts/U2/permissions", staff1_tok, "{\"grants\":2}", 0);
    assert(g_resp.http_status == 403);
    call_api("PATCH", "/api/accounts/U2/permissions", admin_tok, "{\"grants\":4}", 0);
    assert(g_resp.http_status == 400);
    call_api("PATCH", "/api/accounts/U2/permissions", admin_tok, "{\"grants\":2}", 0);
    assert(g_resp.http_status == 200);
    call_api("POST", "/api/inventory/receive", staff1_tok, receipt, 0);
    assert(g_resp.http_status == 200);
    call_api("PATCH", "/api/accounts/U2/permissions", admin_tok, "{\"grants\":0}", 0);
    assert(g_resp.http_status == 200);
    call_api("POST", "/api/inventory/receive", staff1_tok, receipt, 0);
    assert(g_resp.http_status == 403);

    call_api("PATCH", "/api/accounts/U2/permissions", admin_tok, "{\"grants\":2}", 0);
    assert(g_resp.http_status == 200);
    call_api("POST", "/api/accounts/U2/action", admin_tok, "{\"action\":\"role\",\"role\":\"manager\"}", 0);
    assert(g_resp.http_status == 200);
    call_api("GET", "/api/auth/me", staff1_tok, "", 0);
    assert(g_resp.http_status == 200);
    assert(c_strstr(g_resp.body, "\"role\":\"manager\"") != NULL);
    assert(c_strstr(g_resp.body, "\"permission_grants\":0") != NULL);

    /* Reports & TXT Export */
    call_api("GET", "/api/reports/export", admin_tok, "", 0);
    assert(g_resp.http_status == 200 && c_strstr(g_resp.body, "STOCKROOM 2.0") != NULL);

    /* Logout clears cookie */
    call_api("POST", "/api/auth/logout", admin_tok, "{}", 0);
    assert(g_resp.http_status == 200 && g_resp.clear_cookie == 1);

    puts("[PASS] test_api_flows");
    return 0;
}
