# Viva Defense Questions & Answers — STOCKROOM 2.0

Prepared for live university presentation and defense. Every answer reflects the actual implemented architecture and exact source files.

---

### 1. What is Stockroom?
- **Short Answer:** STOCKROOM 2.0 is a full-stack stock, inventory, and sales management system with both a web interface and a native C terminal interface sharing one PostgreSQL database.
- **Technical Explanation:** It preserves all business rules from our C terminal project (`stockroom_simple`) while upgrading persistence to Supabase PostgreSQL and exposing the C11 business engine to a React web app via WebAssembly on Cloudflare Workers.
- **Source:** `README.md`, `backend/core/`, `frontend/src/App.tsx`

### 2. What problem does it solve?
- **Short Answer:** It prevents stock discrepancies, unauthorized inventory edits, and stale data across multiple staff members and terminals.
- **Technical Explanation:** Replaces single-machine text files (`data/*.txt`) with ACID-transactional PostgreSQL storage, role-based access control, atomic stock deductions, and real-time audit trails (`stock_movements`).
- **Source:** `docs/MIGRATION.md`, `database/migrations/002_rpc_transactions.sql`

### 3. What is the project architecture?
- **Short Answer:** A React frontend talks to a Cloudflare Worker, which executes our C11 backend compiled to WebAssembly against Supabase PostgreSQL; our native C terminal runs the exact same C11 logic against the exact same database.
- **Technical Explanation:** Three layers—Presentation (`frontend/` and `terminal/src/`), C11 Business Core (`backend/core/` + `backend/api/`), and Data/Adapters (`backend/database/repository.c` + `wasm-bridge.ts` / `winhttp_supabase.c` → Supabase PostgreSQL).
- **Source:** `docs/ARCHITECTURE.md`

### 4. Why is the backend written in C?
- **Short Answer:** To keep the original C business logic authoritative, fast, deterministic, and identical across both the website and the native terminal.
- **Technical Explanation:** Writing all validation, password hashing, RBAC, and inventory math once in C11 eliminates logic drift between the web server and the terminal application.
- **Source:** `backend/core/`

### 5. What is WebAssembly?
- **Short Answer:** WebAssembly (WASM) is a portable binary instruction format that allows languages like C to run safely inside web servers and browsers at near-native speed.
- **Technical Explanation:** Using `clang --target=wasm32 -nostdlib`, our C11 source files compile into `cloudflare/wasm/stockroom_core.wasm` (~85 KB) with linear memory buffers and exported entry points.
- **Source:** `cloudflare/wasm/build-wasm.bat`, `backend/api/wasm_entry.c`

### 6. Why is WASM required for Cloudflare?
- **Short Answer:** Cloudflare Workers run JavaScript/V8 isolates rather than native `.exe` binaries, so compiling our C code to WASM lets C execute natively inside Cloudflare Workers.
- **Technical Explanation:** Cloudflare Workers cannot execute OS-specific native binaries. `wasm-bridge.ts` instantiates `stockroom_core.wasm` per request, forwards raw HTTP metadata into WASM memory, and fulfills Supabase `fetch()` calls requested by C.
- **Source:** `cloudflare/runtime-adapter/wasm-bridge.ts`, `cloudflare/worker/index.ts`

### 7. What is Supabase?
- **Short Answer:** Supabase is a managed cloud platform built around PostgreSQL that provides database hosting, a REST/RPC API, Row-Level Security, and Realtime WebSocket updates.
- **Technical Explanation:** Both our Cloudflare Worker and our Windows C terminal communicate with Supabase's PostgREST `/rest/v1/` and `/rest/v1/rpc/` HTTPS endpoints using the server-side service role key.
- **Source:** `database/schema.sql`, `backend/database/repository.c`

### 8. Why PostgreSQL?
- **Short Answer:** PostgreSQL provides strict data integrity, foreign keys, `CHECK` constraints, row-level locking, and ACID transactions.
- **Technical Explanation:** Inventory operations like completing a multi-item sale require locking multiple product rows (`SELECT ... FOR UPDATE`) and committing stock deductions + movement logs atomically so concurrent sales never create negative stock.
- **Source:** `database/schema.sql`, `database/migrations/002_rpc_transactions.sql`

### 9. What is the difference between frontend and backend?
- **Short Answer:** The frontend handles user interface and display; the backend enforces security, validation, permissions, and database operations.
- **Technical Explanation:** Our React frontend (`frontend/src/`) renders dark-mode dashboards and forms, while the C11 backend (`backend/core/`) is the sole authority for authentication, authorization, and state mutations.
- **Source:** `frontend/src/App.tsx`, `backend/api/api_router.c`

### 10. What is a REST API?
- **Short Answer:** A REST API lets the frontend and backend communicate over standard HTTP methods (`GET`, `POST`, `PATCH`, `DELETE`) using structured JSON.
- **Technical Explanation:** Routes like `GET /api/products` and `POST /api/products` are parsed in `backend/api/api_router.c`, dispatched to C business functions, and return consistent `{ ok, message, data, trace }` JSON envelopes.
- **Source:** `docs/API.md`, `backend/api/api_router.c`

### 11. What is CRUD?
- **Short Answer:** CRUD stands for Create, Read, Update, and Delete—the four basic operations on persistent data.
- **Technical Explanation:** For Products: Create = `product_add()` (`POST /api/products`), Read = `product_list()` (`GET /api/products`), Update = `product_update()` (`PATCH /api/products/:id`), Delete = `product_delete()` (`DELETE /api/products/:id`, soft-delete).
- **Source:** `backend/core/products/`

### 12. What is authentication?
- **Short Answer:** Authentication verifies *who* a user is (for example, checking their email/phone and password at sign-in).
- **Technical Explanation:** `auth_login()` validates the normalized identity, verifies the PBKDF2-HMAC-SHA256 password hash, and calls `session_create_token()` to sign an HMAC-SHA256 token stored in an `HttpOnly` cookie.
- **Source:** `backend/core/authentication/login.c`, `backend/core/authentication/session.c`

### 13. What is authorization?
- **Short Answer:** Authorization checks *what* an authenticated user is allowed to do based on their role.
- **Technical Explanation:** Even if someone bypasses the React UI and sends raw HTTP requests, C backend functions (like `inventory_adjust_stock()`, `sale_create_draft()`, `account_invite()`) verify `actor->role` and return HTTP `403` when unauthorized.
- **Source:** `backend/core/inventory/adjust_stock.c`, `backend/core/sales/record_sale.c`

### 14. How does role-based access control work?
- **Short Answer:** Each user has one role (`admin`, `manager`, or `staff`) stored in PostgreSQL, and every C module enforces that role's permissions.
- **Technical Explanation:** Admin has full access; Manager can manage products/stock/notes/reports and view all orders but cannot record sales; Staff can manage products, receive stock, and record sales, and sees only their own orders and movements.
- **Source:** `backend/core/orders/view_orders.c`, `backend/core/stock_history/stock_history.c`, `frontend/src/utils/permissions.ts`

### 15. How are passwords stored?
- **Short Answer:** Passwords are never stored in plain text; they are hashed with a random salt using PBKDF2-HMAC-SHA256.
- **Technical Explanation:** `hash_make()` generates a 16-byte CSPRNG salt (`BCryptGenRandom` on Windows, `crypto.getRandomValues` in Cloudflare), runs 10,000 iterations of HMAC-SHA256, and verifies hashes with constant-time comparison (`constant_time_eq`).
- **Source:** `backend/core/common/hash.c`, `backend/core/common/sha256.c`

### 16. How does product creation work?
- **Short Answer:** The C backend validates the unique ID, name, category, price in cents, and initial stock, then inserts the product and initial movement atomically.
- **Technical Explanation:** `product_add()` validates all fields and `quantity * price_cents <= MAX_PRODUCT_VALUE`, then calls `repo_product_create()` → PostgreSQL `rpc_create_product` to insert into `products` and (if `quantity > 0`) `stock_movements`.
- **Source:** `backend/core/products/add_product.c`, `database/migrations/002_rpc_transactions.sql`

### 17. How does stock receiving work?
- **Short Answer:** Receiving stock adds a positive quantity to an existing active product and logs a `receipt` movement in the audit history.
- **Technical Explanation:** `inventory_receive_stock()` validates `amount >= 1` and optional note, then `rpc_receive_stock` locks the product row `FOR UPDATE`, checks overflow limits, increments `quantity`, and inserts a `'receipt'` row into `stock_movements`.
- **Source:** `backend/core/inventory/receive_stock.c`

### 18. How is stock adjusted?
- **Short Answer:** An Admin or Manager enters the actual counted stock quantity, and the system records the positive or negative difference as an `adjustment`.
- **Technical Explanation:** `inventory_adjust_stock()` blocks Staff (`403`), validates the new quantity, and calls `rpc_adjust_stock`, which computes `delta = new_qty - old_qty` inside a `FOR UPDATE` transaction and logs `'adjustment'` if `delta != 0`.
- **Source:** `backend/core/inventory/adjust_stock.c`

### 19. How does a sale affect inventory?
- **Short Answer:** Creating a draft reserves nothing yet; completing the sale deducts stock for all items in one transaction and records `sale` movements.
- **Technical Explanation:** `sale_create_draft()` snapshots product names and prices into `orders` + `order_items` (`status='draft'`). `sale_complete()` triggers `rpc_complete_sale`, which locks the order and all items' products, verifies sufficient stock for every line first, deducts quantities, and inserts `-quantity` `'sale'` movements.
- **Source:** `backend/core/sales/record_sale.c`, `database/migrations/002_rpc_transactions.sql`

### 20. How are duplicate sales prevented?
- **Short Answer:** Each product can appear only once per order, and an order can only transition from `draft` to `completed` once under a database row lock.
- **Technical Explanation:** `sale_create_draft()` rejects duplicate product IDs in the item list (`seen[]`), `order_items` has `UNIQUE(order_id, product_id)`, and `rpc_complete_sale` locks the order row `FOR UPDATE` and rejects any order whose status is no longer `'draft'`.
- **Source:** `backend/core/sales/record_sale.c`, `database/schema.sql`

### 21. What are database transactions?
- **Short Answer:** A transaction groups multiple SQL changes into an all-or-nothing unit so partial failures never corrupt inventory data.
- **Technical Explanation:** In PL/pgSQL RPCs like `rpc_complete_sale`, if the 3rd item lacks stock or fails a constraint, PostgreSQL rolls back the entire transaction so earlier items are not deducted.
- **Source:** `database/migrations/002_rpc_transactions.sql`

### 22. What are foreign keys?
- **Short Answer:** Foreign keys link rows across tables (such as `order_items.product_id` referencing `products.id`) so orphaned or invalid references cannot exist.
- **Technical Explanation:** Because `order_items` and `stock_movements` have foreign keys to `products(id)` and `users(id)`, deleting products uses soft deletion (`active = FALSE`) rather than breaking historical audit integrity.
- **Source:** `database/schema.sql`

### 23. What is database normalization?
- **Short Answer:** Normalization organizes data into separate related tables (like `orders` and `order_items`) to eliminate redundancy and update anomalies.
- **Technical Explanation:** Instead of storing repeated product arrays inside `orders`, line items live in `order_items` with a foreign key to `orders(id)` and snapshot columns (`product_name`, `price_cents`) for historical billing accuracy.
- **Source:** `database/schema.sql`

### 24. How does the terminal share website data?
- **Short Answer:** Both the terminal and the website read and write directly to the same Supabase PostgreSQL database over HTTPS—no local files are used.
- **Technical Explanation:** The terminal uses `winhttp_supabase.c` and the website uses `wasm-bridge.ts` to call the exact same PostgREST and RPC endpoints on Supabase, while the terminal refreshes from DB on every menu/screen and the website subscribes to Supabase Realtime.
- **Source:** `backend/adapters/winhttp_supabase.c`, `frontend/src/hooks/useRealtimeSync.ts`

### 25. How does the application prevent unauthorized access?
- **Short Answer:** By verifying HMAC-signed `HttpOnly` session cookies in C, checking live user status/token version in PostgreSQL, and enforcing Row-Level Security in Supabase.
- **Technical Explanation:** Every protected route calls `authenticate_request()` in C, which checks signature + expiration + DB `status='active'` + `token_version`. Supabase RLS denies direct anonymous mutations, and `SUPABASE_SERVICE_ROLE_KEY` never reaches the browser.
- **Source:** `backend/api/api_router.c`, `database/migrations/003_rls_and_realtime.sql`

### 26. How is input validation implemented?
- **Short Answer:** All inputs are validated in `backend/core/validation/validate.c` before any database operation runs.
- **Technical Explanation:** Dedicated functions check Gmail/BD mobile normalization (`validate_identity`), strong password complexity (`validate_password`), integer bounds (`validate_integer`), exact cent parsing (`validate_money`), product ID charset (`validate_product_id`), and printable labels (`validate_label`), backed by SQL `CHECK` constraints.
- **Source:** `backend/core/validation/validate.c`, `database/schema.sql`

### 27. What happens when the database connection fails?
- **Short Answer:** The C backend catches the transport failure, rolls back no partial changes, logs the trace result as `FAILED`, and returns HTTP `503` with a clear message.
- **Technical Explanation:** Neither the website nor the terminal crashes or falls back to fake local files; `api_router.c` returns `503 Database connection failed` and the React UI displays an `ErrorState` with a Retry button.
- **Source:** `backend/database/repository.c`, `frontend/src/components/ErrorState.tsx`

### 28. How are errors handled?
- **Short Answer:** Every C business function returns a `Result` struct containing `{ ok, http_status, message }`, keeping error reporting consistent without exposing internal stack traces.
- **Technical Explanation:** Validation errors return `400`, auth failures `401`, RBAC violations `403`, missing records `404`, conflicts `409`, rate/lockouts `423`/`429`, and DB errors `503`.
- **Source:** `backend/core/common/result.h`, `backend/api/api_router.c`

### 29. What is the purpose of header files?
- **Short Answer:** Header files (`.h`) declare a module's public functions and data types while hiding internal helper implementation details inside `.c` files.
- **Technical Explanation:** Using include guards (`#ifndef ... #define ... #endif`) prevents duplicate declarations and avoids circular dependencies across our modular backend.
- **Source:** `backend/core/products/add_product.h`

### 30. Why is the project modular?
- **Short Answer:** Keeping one feature per `.c`/`.h` file makes bugs easy to isolate, tests easy to write, and source code immediately navigable during presentations.
- **Technical Explanation:** Separation of concerns divides UI (`frontend/`, `terminal/`), routing (`backend/api/`), domain logic (`backend/core/`), and persistence (`backend/database/`, `backend/adapters/`).
- **Source:** `docs/CODEBASE_MAP.md`

### 31. How is the application deployed?
- **Short Answer:** The PostgreSQL schema runs on Supabase, the React frontend deploys to Cloudflare Pages, and the C/WASM API runs on Cloudflare Workers.
- **Technical Explanation:** `frontend/dist` is uploaded to Cloudflare Pages, `cloudflare/worker/index.ts` + `stockroom_core.wasm` deploy via `wrangler deploy`, and secrets (`SUPABASE_URL`, `SUPABASE_SERVICE_ROLE_KEY`, `AUTH_SECRET`) are stored via `wrangler secret put`.
- **Source:** `docs/DEPLOYMENT.md`, `cloudflare/wrangler.toml`

### 32. How do you test the backend?
- **Short Answer:** We run C unit tests for validation/hashing/logic, C integration tests for API & role flows, Node tests against the compiled `.wasm` binary, and E2E verification.
- **Technical Explanation:** `memory_db_adapter.c` emulates PostgreSQL tables and RPCs so C unit/integration tests verify valid/invalid inputs, duplicate IDs, insufficient stock, DB failure handling, and RBAC offline, complemented by `test_wasm_bridge.mjs` exercising the real WASM binary.
- **Source:** `tests/unit/`, `tests/integration/`, `docs/TESTING.md`
