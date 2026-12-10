# Feature Traceability Matrix — STOCKROOM 2.0

This document maps **every single feature** across the Website, REST API, C/WASM Backend, Native Terminal, Database Repository, PostgreSQL Tables, Validation Rules, Role Permissions, and Tests. Every path and symbol name corresponds directly to the real files in this repository.

---

## 1. First Admin Setup
- **Frontend Page:** `frontend/src/features/authentication/FirstAdminSetupPage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_first_admin_screen()`
- **API Endpoint:** `GET /api/auth/setup-status` & `POST /api/auth/first-admin`
- **C Source File:** `backend/core/authentication/first_admin.c`
- **Header File:** `backend/core/authentication/first_admin.h`
- **Main C Functions:** `auth_has_admin()`, `auth_create_first_admin()`
- **Repository Functions:** `repo_has_admin()`, `repo_user_find_by_identity()`, `repo_user_create()` (`backend/database/repository.c`)
- **SQL Tables Affected:** `users`
- **Validation Rules:** Fails if any `admin` already exists; valid name (`1-80`), valid Gmail or BD mobile (`validate_identity`), strong password (`8-128`, upper/lower/digit/special), security question `0-4`, answer `>= 2` chars.
- **Permissions:** Public (one-time setup only when zero admins exist).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 2. Registration
- **Frontend Page:** `frontend/src/features/authentication/RegisterPage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_register_screen()`
- **API Endpoint:** `POST /api/auth/register`
- **C Source File:** `backend/core/registration/registration.c`
- **Header File:** `backend/core/registration/registration.h`
- **Main C Function:** `auth_register()`
- **Repository Functions:** `repo_user_find_by_identity()`, `repo_user_create()`
- **SQL Tables Affected:** `users`
- **Validation Rules:** Valid name (`1-80`), unique normalized Gmail/BD mobile, matching strong passwords, role strictly `manager` or `staff`, question `0-4`, answer `>= 2` chars. Created in `pending` status.
- **Permissions:** Public.
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 3. Login
- **Frontend Page:** `frontend/src/features/authentication/LoginPage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_login_screen()`
- **API Endpoint:** `POST /api/auth/login`
- **C Source File:** `backend/core/authentication/login.c`, `backend/core/authentication/session.c`
- **Header Files:** `backend/core/authentication/login.h`, `backend/core/authentication/session.h`
- **Main C Functions:** `auth_login()`, `session_create_token()`
- **Repository Functions:** `repo_user_find_by_identity()`, `repo_user_update_login_state()`, `repo_audit_log()`
- **SQL Tables Affected:** `users`, `auth_audit_logs`
- **Validation Rules:** Valid identity format, `status == "active"`, `password_fails < 3`, PBKDF2-HMAC-SHA256 verification. Increments `password_fails` on mismatch; resets to `0` on success; issues HMAC-SHA256 `HttpOnly` session cookie.
- **Permissions:** Active users (`admin`, `manager`, `staff`).
- **Tests:** `tests/unit/test_hash_session.c`, `tests/integration/test_api_flows.c`

---

## 4. Logout
- **Frontend Component:** `frontend/src/layouts/AppLayout.tsx` (`handleLogout`)
- **Terminal Flow:** `terminal/src/main.c` (`user_menu` choice `9`)
- **API Endpoint:** `POST /api/auth/logout`
- **C Source File:** `backend/api/api_router.c` (`resp->clear_cookie = 1`)
- **Header File:** `backend/api/api_router.h`
- **Main C Function:** `api_handle_request()`
- **Repository Function:** None (stateless cookie invalidation)
- **SQL Tables Affected:** None
- **Validation Rules:** Clears `stockroom_session` cookie (`Max-Age=0`).
- **Permissions:** Any authenticated user.
- **Tests:** `tests/integration/test_api_flows.c`

---

## 5. Forgot Password (Account Recovery)
- **Frontend Page:** `frontend/src/features/authentication/ForgotPasswordPage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_forgot_password_screen()`
- **API Endpoints:** `POST /api/auth/recovery/start`, `POST /api/auth/recovery/verify`, `POST /api/auth/recovery/reset`
- **C Source File:** `backend/core/authentication/forgot_password.c`
- **Header File:** `backend/core/authentication/forgot_password.h`
- **Main C Functions:** `auth_recovery_start()`, `auth_recovery_verify()`, `auth_recovery_reset()`
- **Repository Functions:** `repo_user_find_by_identity()`, `repo_user_update_recovery_state()`, `repo_user_reset_password()`, `repo_audit_log()`
- **SQL Tables Affected:** `users`, `auth_audit_logs`
- **Validation Rules:** Requires active account with `password_fails >= 3` and `lock_until <= now`. 3 incorrect security answers trigger 900s (15-min) lock. Verified step issues 600s hashed `recovery_token`. Reset requires matching strong passwords and bumps `token_version`.
- **Permissions:** Public (for locked active accounts).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 6. Change Password
- **Frontend Page:** `frontend/src/pages/ProfilePage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_change_password_screen()`
- **API Endpoint:** `POST /api/auth/change-password`
- **C Source File:** `backend/core/authentication/change_password.c`
- **Header File:** `backend/core/authentication/change_password.h`
- **Main C Function:** `auth_change_password()`
- **Repository Functions:** `repo_user_find_by_id()`, `repo_user_reset_password()`, `repo_audit_log()`
- **SQL Tables Affected:** `users`, `auth_audit_logs`
- **Validation Rules:** Verifies current PBKDF2 password hash, validates matching strong new password (`8-128`), resets lock counters, increments `token_version`, and clears active session cookie.
- **Permissions:** Authenticated (`admin`, `manager`, `staff`).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 7. Invitation Acceptance
- **Frontend Page:** `frontend/src/features/authentication/AcceptInvitationPage.tsx`
- **Terminal Screen:** `terminal/src/auth/auth_ui.c` → `terminal_accept_invitation_screen()`
- **API Endpoint:** `POST /api/auth/accept-invitation`
- **C Source File:** `backend/core/registration/accept_invitation.c`
- **Header File:** `backend/core/registration/accept_invitation.h`
- **Main C Function:** `auth_accept_invitation()`
- **Repository Functions:** `repo_user_find_by_identity()`, `repo_user_update_recovery_state()`, `repo_invitation_accept()` (`rpc_accept_invitation`)
- **SQL Tables Affected:** `users`, `invitations`
- **Validation Rules:** Requires `status == "invited"`, verifies 12-char code (3 failures = 15-min lock), enforces strong matching passwords, question `0-4`, answer `>= 2` chars, activates account atomically.
- **Permissions:** Public (invited accounts).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 8. Add Product
- **Frontend Page:** `frontend/src/features/products/AddProductPage.tsx`
- **Terminal Screen:** `terminal/src/products/products_ui.c` → `terminal_add_product_screen()`
- **API Endpoint:** `POST /api/products`
- **C Source File:** `backend/core/products/add_product.c`
- **Header File:** `backend/core/products/add_product.h`
- **Main C Function:** `product_add()`
- **Repository Function:** `repo_product_create()` (`rpc_create_product`)
- **SQL Tables Affected:** `products`, `stock_movements`
- **Validation Rules:** Unique ID `[A-Za-z0-9_-]{1,64}`, name `1-80`, category `1-60`, integer-cent money (`validate_money`), quantity `0..1,000,000,000`, `price * quantity <= 9,000,000,000,000`. Records initial `'receipt'` movement if `quantity > 0`.
- **Permissions:** `admin`, `manager`, `staff`.
- **Tests:** `tests/unit/test_validation.c`, `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 9. View Products (Search, Filter, Sort)
- **Frontend Page:** `frontend/src/features/products/ProductsPage.tsx`
- **Terminal Screen:** `terminal/src/products/products_ui.c` → `terminal_view_products_screen()`
- **API Endpoint:** `GET /api/products` (and `GET /api/products/:id`)
- **C Source File:** `backend/core/products/view_products.c`
- **Header File:** `backend/core/products/view_products.h`
- **Main C Functions:** `product_list()`, `product_find()`
- **Repository Functions:** `repo_product_list_active()`, `repo_product_find_by_id()`
- **SQL Tables Affected:** `products`
- **Validation Rules:** Active products only (`active = true`); case-insensitive search, category filter, `low_stock` (`quantity < 5`), deterministic C sorting (`id`, `name`, `category`, `qty_asc/desc`, `price_asc/desc`).
- **Permissions:** `admin`, `manager`, `staff`.
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 10. Edit Product
- **Frontend Page:** `frontend/src/features/products/EditProductPage.tsx`
- **Terminal Screen:** `terminal/src/products/products_ui.c` → `terminal_edit_product_screen()`
- **API Endpoint:** `PATCH /api/products/:id`
- **C Source File:** `backend/core/products/edit_product.c`
- **Header File:** `backend/core/products/edit_product.h`
- **Main C Function:** `product_update()`
- **Repository Functions:** `repo_product_find_by_id()`, `repo_product_update()`
- **SQL Tables Affected:** `products`
- **Validation Rules:** Product must exist and be active; empty fields preserve existing values; changed fields validated (`1-80` name, `1-60` category, `validate_money`, `current_qty * new_price <= MAX_PRODUCT_VALUE`). Stock quantity cannot be directly edited here.
- **Permissions:** `admin`, `manager`, `staff`.
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 11. Delete Eligible Product
- **Frontend Component:** `frontend/src/features/products/ProductsPage.tsx` (Delete modal)
- **Terminal Screen:** `terminal/src/products/products_ui.c` → `terminal_delete_product_screen()`
- **API Endpoint:** `DELETE /api/products/:id`
- **C Source File:** `backend/core/products/delete_product.c`
- **Header File:** `backend/core/products/delete_product.h`
- **Main C Function:** `product_delete()`
- **Repository Function:** `repo_product_delete()` (`rpc_delete_product`)
- **SQL Tables Affected:** `products`, `orders`, `order_items`
- **Validation Rules:** Role must be `admin` or `manager`; product must be active, have `quantity == 0`, and have zero `draft` order references. Performs soft-delete (`active = FALSE`).
- **Permissions:** `admin`, `manager` ONLY (`staff` receives `403`).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 12. Receive Stock
- **Frontend Page:** `frontend/src/features/inventory/StockManagementPage.tsx` (Receive tab)
- **Terminal Screen:** `terminal/src/inventory/inventory_ui.c` → `terminal_receive_stock_screen()`
- **API Endpoint:** `POST /api/inventory/receive`
- **C Source File:** `backend/core/inventory/receive_stock.c`
- **Header File:** `backend/core/inventory/receive_stock.h`
- **Main C Function:** `inventory_receive_stock()`
- **Repository Function:** `repo_stock_receive()` (`rpc_receive_stock`)
- **SQL Tables Affected:** `products`, `stock_movements`
- **Validation Rules:** Valid product ID, integer amount `>= 1`, `current + amount <= MAX_QUANTITY`, total value `<= MAX_PRODUCT_VALUE`, optional note `1-200` chars (default `"Stock received"`). Atomic `FOR UPDATE` increment + `'receipt'` movement.
- **Permissions:** `admin`, `manager`, `staff`.
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 13. Adjust Stock
- **Frontend Page:** `frontend/src/features/inventory/StockManagementPage.tsx` (Adjust tab)
- **Terminal Screen:** `terminal/src/inventory/inventory_ui.c` → `terminal_adjust_stock_screen()`
- **API Endpoint:** `POST /api/inventory/adjust`
- **C Source File:** `backend/core/inventory/adjust_stock.c`
- **Header File:** `backend/core/inventory/adjust_stock.h`
- **Main C Function:** `inventory_adjust_stock()`
- **Repository Function:** `repo_stock_adjust()` (`rpc_adjust_stock`)
- **SQL Tables Affected:** `products`, `stock_movements`
- **Validation Rules:** Role must be `admin` or `manager`; counted quantity `0..MAX_QUANTITY`, value `<= MAX_PRODUCT_VALUE`, optional note `1-200` chars (default `"Stock count correction"`). Records `'adjustment'` movement if `delta != 0`.
- **Permissions:** `admin`, `manager` ONLY (`staff` receives `403`).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 14. Sales (Create Draft, Complete, Cancel)
- **Frontend Page:** `frontend/src/features/sales/SalesPage.tsx`
- **Terminal Screen:** `terminal/src/sales/sales_ui.c` → `terminal_record_sale_screen()`
- **API Endpoints:** `POST /api/sales/draft`, `POST /api/sales/:id/complete`, `POST /api/sales/:id/cancel`
- **C Source File:** `backend/core/sales/record_sale.c`
- **Header File:** `backend/core/sales/record_sale.h`
- **Main C Functions:** `sale_create_draft()`, `sale_complete()`, `sale_cancel()`
- **Repository Functions:** `repo_order_create_draft()`, `repo_order_complete()`, `repo_order_cancel()` (`rpc_create_draft_order`, `rpc_complete_sale`, `rpc_cancel_sale`)
- **SQL Tables Affected:** `orders`, `order_items`, `products`, `stock_movements`
- **Validation Rules:** Role cannot be `manager`. Draft accepts 1-20 distinct active products, positive quantities within current stock, total `<= MAX_ORDER_TOTAL`. Completion locks order & all line products `FOR UPDATE`, verifies stock for ALL items before deducting any, inserts `'sale'` movements, and sets `status = 'completed'`.
- **Permissions:** `admin`, `staff` ONLY (`manager` receives `403`).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 15. View Orders & Order Details
- **Frontend Page:** `frontend/src/features/orders/OrdersPage.tsx`
- **Terminal Screen:** `terminal/src/orders/orders_ui.c` → `terminal_view_orders_screen()`
- **API Endpoint:** `GET /api/orders`
- **C Source File:** `backend/core/orders/view_orders.c`
- **Header File:** `backend/core/orders/view_orders.h`
- **Main C Function:** `order_get_all()`
- **Repository Functions:** `repo_order_list()`, `repo_order_items_list()`
- **SQL Tables Affected:** `orders`, `order_items`
- **Validation Rules:** `admin` and `manager` receive all orders and items; `staff` receives strictly orders where `order.user_id == actor.user_id`.
- **Permissions:** `admin`, `manager` (all); `staff` (own only).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 16. Stock History
- **Frontend Page:** `frontend/src/features/stock-history/StockHistoryPage.tsx`
- **Terminal Screen:** `terminal/src/stock_history/stock_history_ui.c` → `terminal_stock_history_screen()`
- **API Endpoint:** `GET /api/stock-history`
- **C Source File:** `backend/core/stock_history/stock_history.c`
- **Header File:** `backend/core/stock_history/stock_history.h`
- **Main C Function:** `stock_history_get()`
- **Repository Function:** `repo_movement_list()`
- **SQL Tables Affected:** `stock_movements`
- **Validation Rules:** `admin` and `manager` see all movements; `staff` sees strictly movements where `movement.user_id == actor.user_id`. Supports type and product ID filtering.
- **Permissions:** `admin`, `manager` (all); `staff` (own only).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 17. Edit Movement Note
- **Frontend Page:** `frontend/src/features/stock-history/StockHistoryPage.tsx` (Edit Note modal)
- **Terminal Screen:** `terminal/src/stock_history/stock_history_ui.c` → `terminal_edit_movement_note_screen()`
- **API Endpoint:** `PATCH /api/stock-history/:id/note`
- **C Source File:** `backend/core/stock_history/edit_movement_note.c`
- **Header File:** `backend/core/stock_history/edit_movement_note.h`
- **Main C Function:** `movement_note_update()`
- **Repository Functions:** `repo_movement_find_by_id()`, `repo_movement_update_note()`
- **SQL Tables Affected:** `stock_movements`
- **Validation Rules:** Role must be `admin` or `manager`; note `1-200` valid printable chars; movement ID must exist.
- **Permissions:** `admin`, `manager` ONLY (`staff` receives `403`).
- **Tests:** `tests/integration/test_api_flows.c`

---

## 18. Reports (Summary, Date Filter, TXT Export)
- **Frontend Page:** `frontend/src/features/reports/ReportsPage.tsx`
- **Terminal Screen:** `terminal/src/reports/reports_ui.c` → `terminal_report_screen()`
- **API Endpoints:** `GET /api/reports`, `GET /api/reports/export`
- **C Source File:** `backend/core/reports/reports.c`
- **Header File:** `backend/core/reports/reports.h`
- **Main C Functions:** `report_generate()`, `report_format_text()`
- **Repository Functions:** `repo_product_list_active()`, `repo_order_list()`, `repo_movement_list()`, `repo_user_list_all()`
- **SQL Tables Affected:** `products`, `orders`, `stock_movements`, `users`
- **Validation Rules:** Role must be `admin` or `manager`; aggregates integer-cent valuations, category totals, low-stock items (`< 5`), order counts, and optional UNIX timestamp range filtering.
- **Permissions:** `admin`, `manager` ONLY (`staff` receives `403`).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`

---

## 19. Account Management
- **Frontend Page:** `frontend/src/features/accounts/AccountsPage.tsx`
- **Terminal Screen:** `terminal/src/accounts/accounts_ui.c` → `terminal_manage_accounts_screen()`
- **API Endpoints:** `GET /api/accounts`, `POST /api/accounts/invite`, `POST /api/accounts/:id/action`, `PATCH /api/accounts/:id/rename`
- **C Source File:** `backend/core/accounts/manage_accounts.c`
- **Header File:** `backend/core/accounts/manage_accounts.h`
- **Main C Functions:** `account_list()`, `account_invite()`, `account_action()`, `account_rename()`
- **Repository Functions:** `repo_user_list_all()`, `repo_invitation_create()`, `repo_user_find_by_id()`, `repo_user_update_account_fields()`
- **SQL Tables Affected:** `users`, `invitations`
- **Validation Rules:** Strictly `admin` only. Cannot disable/enable `admin` accounts; `approve` requires `pending` status + `manager`/`staff`; `enable` requires `disabled` status + `answer_hash` present; `unlock` resets fails & `lock_until`; `invite` generates CSPRNG 12-char code and stores PBKDF2 hash.
- **Permissions:** `admin` ONLY (`manager` and `staff` receive `403`).
- **Tests:** `tests/unit/test_business_logic.c`, `tests/integration/test_api_flows.c`
