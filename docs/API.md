# REST API Reference — STOCKROOM 2.0

All endpoints are served by the C11/WASM router (`backend/api/api_router.c`) behind the Cloudflare Worker transport adapter (`cloudflare/worker/index.ts`).

**Standard JSON Envelope:**
```json
{
  "ok": true,
  "message": "Human-readable status message",
  "data": { ... },
  "trace": { "request_id": "...", "module": "...", "function": "..." }
}
```
*(Note: `trace` is only included when `DEV_TRACE=1`.)*

---

## 1. Public & Authentication Endpoints

| Method | Path | Role | C Function | Description |
|---|---|---|---|---|
| `GET` | `/api/health` | Public | `api_handle_request()` | Returns C/WASM engine status & low-stock limit |
| `GET` | `/api/auth/questions` | Public | `security_question()` | Lists canonical security questions `0..4` |
| `GET` | `/api/auth/setup-status` | Public | `auth_has_admin()` | Checks whether an Admin account already exists |
| `POST` | `/api/auth/first-admin` | Public (1x) | `auth_create_first_admin()` | Creates first active Admin if none exists |
| `POST` | `/api/auth/register` | Public | `auth_register()` | Registers `manager`/`staff` in `pending` status |
| `POST` | `/api/auth/accept-invitation` | Public | `auth_accept_invitation()` | Redeems 12-char invite code and activates user |
| `POST` | `/api/auth/login` | Public | `auth_login()` | Verifies credentials, issues `HttpOnly` HMAC cookie |
| `POST` | `/api/auth/logout` | Any | `api_handle_request()` | Clears `stockroom_session` cookie |
| `POST` | `/api/auth/recovery/start` | Public | `auth_recovery_start()` | Starts recovery if active & `password_fails >= 3` |
| `POST` | `/api/auth/recovery/verify` | Public | `auth_recovery_verify()` | Verifies security answer; issues 10-min recovery token |
| `POST` | `/api/auth/recovery/reset` | Public | `auth_recovery_reset()` | Sets new strong password and resets lockouts |
| `GET` | `/api/auth/me` | Authenticated | `authenticate_request()` | Returns live authenticated user profile |
| `POST` | `/api/auth/change-password` | Authenticated | `auth_change_password()` | Rotates password & invalidates old sessions |

---

## 2. Products & Inventory Endpoints

| Method | Path | Role | C Function | Description |
|---|---|---|---|---|
| `GET` | `/api/products` | Any Auth | `product_list()` | Lists active products (`?search=&category=&low_stock=&sort=`) |
| `GET` | `/api/products/:id` | Any Auth | `product_find()` | Fetches single active product |
| `POST` | `/api/products` | Any Auth | `product_add()` | Creates product + optional initial `'receipt'` movement |
| `PATCH` | `/api/products/:id` | Any Auth | `product_update()` | Updates name, category, and/or unit price |
| `DELETE` | `/api/products/:id` | Admin, Manager | `product_delete()` | Soft-deletes zero-stock product outside draft orders |
| `POST` | `/api/inventory/receive` | Any Auth | `inventory_receive_stock()` | Adds positive stock + `'receipt'` movement |
| `POST` | `/api/inventory/adjust` | Admin, Manager | `inventory_adjust_stock()` | Sets physical count + `'adjustment'` movement |

---

## 3. Sales, Orders, Stock History, Reports & Accounts

| Method | Path | Role | C Function | Description |
|---|---|---|---|---|
| `POST` | `/api/sales/draft` | Admin, Staff | `sale_create_draft()` | Creates draft order from `items_spec` (`ID:QTY,...`) or `items[]` |
| `POST` | `/api/sales/:id/complete` | Admin, Staff | `sale_complete()` | Atomically deducts stock & marks order completed |
| `POST` | `/api/sales/:id/cancel` | Admin, Staff | `sale_cancel()` | Cancels draft order without changing stock |
| `GET` | `/api/orders` | Any Auth | `order_get_all()` | All orders for Admin/Manager; own orders only for Staff |
| `GET` | `/api/stock-history` | Any Auth | `stock_history_get()` | All movements for Admin/Manager; own only for Staff |
| `PATCH` | `/api/stock-history/:id/note` | Admin, Manager | `movement_note_update()` | Updates movement note (`1-200` chars) |
| `GET` | `/api/reports` | Admin, Manager | `report_generate()` | Returns inventory, category, low-stock, sales & movement summary (`?from=&to=`) |
| `GET` | `/api/reports/export` | Admin, Manager | `report_format_text()` | Downloads formatted plain-text inventory & sales report |
| `GET` | `/api/accounts` | Admin | `account_list()` | Lists all user accounts |
| `POST` | `/api/accounts/invite` | Admin | `account_invite()` | Creates invited user & returns 12-char code once |
| `POST` | `/api/accounts/:id/action` | Admin | `account_action()` | Performs `approve`, `disable`, `enable`, or `unlock` |
| `PATCH` | `/api/accounts/:id/rename` | Admin | `account_rename()` | Updates user display name (`1-80` chars) |
