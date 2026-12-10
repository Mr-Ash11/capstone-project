# Legacy to Stockroom 2.0 Migration Guide

This document explains how every part of the original terminal-only `stockroom_simple` C application was migrated into **STOCKROOM 2.0** while preserving all business rules, validation constraints, integer-cent financial math, and role-based permissions.

---

## 1. Persistence Layer Migration (`data/*.txt` -> Supabase PostgreSQL)

| Original TXT File (`backend/storage/storage.c`) | New PostgreSQL Table (`database/schema.sql`) | Key Improvements |
|---|---|---|
| `data/users.txt` (`\|`-delimited) | `users` | Primary key `id`, `UNIQUE` normalized `identity`, `CHECK` constraints on `role`/`status`/`question`, PBKDF2-HMAC-SHA256 password & answer hashes, stateless `recovery_token_hash` & `token_version` |
| Embedded `status = "invited"` in `users.txt` | `invitations` + `users` | Explicit `invitations` audit table linked via `FK user_id -> users(id)` and `invited_by -> users(id)` |
| `data/products.txt` | `products` | `CHECK` constraint on ID pattern (`^[A-Za-z0-9_-]{1,64}$`), `quantity >= 0`, `price_cents >= 0`, overflow protection `chk_product_value`, `active` soft-delete flag, index on `category` and `active` |
| `data/orders.txt` | `orders` | `FK user_id -> users(id)`, `CHECK` on `status` (`draft`, `completed`, `cancelled`), `total_cents` upper bound |
| `data/order_items.txt` | `order_items` | `FK order_id -> orders(id) ON DELETE CASCADE`, `FK product_id -> products(id)`, `UNIQUE(order_id, product_id)`, snapshotted `product_name` and `price_cents` |
| `data/movements.txt` | `stock_movements` | `FK product_id -> products(id)`, `FK user_id -> users(id)`, nullable `FK order_id -> orders(id)`, `CHECK` on `type` (`receipt`, `adjustment`, `sale`) |
| N/A | `auth_audit_logs` | Security event timestamps for rate limiting and auditability |

### Concurrency & Transaction Improvements
- Original `storage_save_all()` rewrote all 5 text files on every mutation and relied on single-process in-memory arrays (`MAX_USERS=200`, etc.).
- New `backend/database/repository.c` + `database/migrations/002_rpc_transactions.sql` executes multi-step operations (`rpc_create_product`, `rpc_receive_stock`, `rpc_adjust_stock`, `rpc_create_draft_order`, `rpc_complete_sale`, `rpc_cancel_sale`) inside PostgreSQL `ACID` transactions with `SELECT ... FOR UPDATE` row-level locks.
- Both the Web App (Cloudflare Worker -> C/WASM) and the Native Terminal (`stockroom.exe` -> WinHTTP) read and mutate this single shared PostgreSQL database.

---

## 2. Cryptographic & Security Upgrades

| Area | Original Implementation | New Implementation |
|---|---|---|
| Password & Answer Hashing | `backend/common/hash.c`: 2000-round salted FNV-1a + `rand()` | `backend/core/common/hash.c` + `sha256.c`: **PBKDF2-HMAC-SHA256** (10,000 iterations, 16-byte CSPRNG salt, constant-time comparison) |
| Randomness (`salt`, `invite code`) | `srand((unsigned)time(NULL))` + `rand()` | OS/Platform CSPRNG (`BCryptGenRandom` on Windows native, `crypto.getRandomValues` via WASM host import in Cloudflare) |
| Web Session Management | In-memory `int user` index | `backend/core/authentication/session.c`: **HMAC-SHA256** signed stateless session token stored in `HttpOnly; Secure; SameSite=Lax` cookie, validated exclusively in C |
| Forgot Password Flow | Process-global `static int pending, verified` | Stateless `recovery_token_hash` + `recovery_expires_at` persisted in PostgreSQL `users` table (works across serverless Worker isolates and Terminal) |
| Delimiter Restriction | `validate_label` banned `'\|'` for TXT file safety | Preserved `validate_label` printable ASCII rules (without breaking legacy validation expectations) |

---

## 3. Feature-by-Feature Module Mapping

| Original Module (`stockroom_simple`) | New C Core Module (`stockroom`) | Preserved Business Rules |
|---|---|---|
| `backend/first_admin/first_admin.c` | `backend/core/authentication/first_admin.c` | Fails if any `admin` exists; creates active `admin` |
| `backend/registration/registration.c` | `backend/core/registration/registration.c` | Only `manager`/`staff`; `pending` status; normalized Gmail/BD mobile; strong password |
| `backend/login/login.c` | `backend/core/authentication/login.c` | Active status required; locks login at `password_fails >= 3`; resets fails on success |
| `backend/forgot_password/forgot_password.c` | `backend/core/authentication/forgot_password.c` | Requires active account with `password_fails >= 3`; 15-min lock after 3 wrong answers |
| `backend/accept_invitation/accept_invitation.c` | `backend/core/registration/accept_invitation.c` | Requires `invited` status; 15-min lock after 3 wrong invite codes; sets password, Q&A, `active` |
| `backend/change_password/change_password.c` | `backend/core/authentication/change_password.c` | Verifies old password; sets new strong password; resets fail counters & bumps `token_version` |
| `backend/add_product/add_product.c` | `backend/core/products/add_product.c` | Unique ID `[A-Za-z0-9_-]{1,64}`; integer cents; `quantity * price <= MAX_PRODUCT_VALUE`; initial `receipt` movement |
| `backend/view_products/view_products.c` | `backend/core/products/view_products.c` | Returns active products; supports search, category/low-stock filter, sort |
| `backend/edit_product/edit_product.c` | `backend/core/products/edit_product.c` | Partial field updates; validates `quantity * new_price <= MAX_PRODUCT_VALUE` |
| `backend/delete_product/delete_product.c` | `backend/core/products/delete_product.c` | Admin/Manager only; `quantity == 0` and not in any `draft` order; soft delete (`active = false`) |
| `backend/receive_stock/receive_stock.c` | `backend/core/inventory/receive_stock.c` | `amount >= 1`; overflow checks; increments stock + adds `receipt` movement |
| `backend/adjust_stock/adjust_stock.c` | `backend/core/inventory/adjust_stock.c` | Admin/Manager only; sets counted quantity + adds `adjustment` movement if changed |
| `backend/record_sale/record_sale.c` | `backend/core/sales/record_sale.c` | Admin/Staff only (Manager blocked); 1-20 distinct items; draft -> complete/cancel; atomic stock deduction |
| `backend/view_orders/view_orders.c` | `backend/core/orders/view_orders.c` | Admin/Manager see all orders; Staff sees only own orders (`user_id == actor.id`) |
| `backend/stock_history/stock_history.c` | `backend/core/stock_history/stock_history.c` | Admin/Manager see all movements; Staff sees only own movements (`user_id == actor.id`) |
| `backend/edit_movement_note/edit_movement_note.c` | `backend/core/stock_history/edit_movement_note.c` | Admin/Manager only; updates movement note (1-200 chars) |
| `backend/reports/reports.c` | `backend/core/reports/reports.c` | Admin/Manager only; inventory totals, category breakdown, low stock (`< 5`), completed sales, date filtering & TXT export |
| `backend/manage_accounts/manage_accounts.c` | `backend/core/accounts/manage_accounts.c` | Admin only; list, rename, invite (12-char code), approve, disable, enable (requires answer set), unlock |
