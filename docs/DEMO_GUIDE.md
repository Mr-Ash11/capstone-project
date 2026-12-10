# Live University Presentation & Demo Guide — STOCKROOM 2.0

This guide gives you a repeatable, end-to-end live demonstration script that proves:
1. All business rules execute exclusively in C (`backend/core/`).
2. The Web App (Cloudflare Worker + WASM) and Native C Terminal share **one Supabase PostgreSQL database**.
3. You can immediately jump to the exact C function, SQL table, and real execution trace for any operation your teacher requests.

---

## Pre-Demo Checklist (2 Minutes Before Presenting)
1. Ensure `.env` (and `cloudflare/.dev.vars` + `frontend/.env`) point to your Supabase project with `DEV_TRACE=1`.
2. Start the Web stack by double-clicking `scripts\run-local-dev.bat` (starts Worker on `http://localhost:8787` and React UI on `http://localhost:5173`).
3. Keep `terminal\run-terminal.bat` ready in a side-by-side window, plus Supabase Table Editor open in a browser tab.

---

## Part 1: Master 13-Step Live Synchronization Scenario

1. **Log in as Admin (Website):**
   - Open `http://localhost:5173/login`, enter Admin credentials, click **Sign In**.
   - Open the **C Trace Inspector** button in the top-right header to show `authentication/login.c` → `auth_login()` ran in WASM.
2. **Add a Product through the Website:**
   - Click **Add Product** in the sidebar.
   - Enter ID `DEMO-101`, Category `Hardware`, Name `USB Barcode Scanner`, Price `450.00`, Initial Stock `10`. Click **Save Product**.
   - **Point out in C Trace Inspector:** `products/add_product.c` → `product_add()` validated ID, price in cents (`45000`), and inserted into `products` + `stock_movements`.
3. **Verify in Supabase:**
   - Refresh the `products` and `stock_movements` tables in Supabase Table Editor — show `DEMO-101` (`quantity = 10`, `price_cents = 45000`) and movement `M...` (`Initial stock`).
4. **Verify in the Native C Terminal:**
   - Double-click `terminal\run-terminal.bat`, choose `1) Sign in` as Admin, then choose `1) View products (live refresh)`.
   - `DEMO-101` immediately appears with `Qty: 10 | Price: 450.00`.
5. **Edit Product Information through the Terminal:**
   - In Terminal menu choose `3) Edit product`.
   - Enter ID `DEMO-101`, new name `USB-C Laser Scanner`, press Enter to keep category, enter new price `495.00`.
   - Choose `15) Demo / Debug Menu` → `2) Show last feature execution trace` to prove `products/edit_product.c` → `product_update()` ran.
6. **Verify the Update on the Website:**
   - Return to the Website **Products** page (Realtime auto-refreshes or click **Sync**). `DEMO-101` now shows `USB-C Laser Scanner` at `BDT 495.00`.
7. **Receive Stock (Website or Terminal):**
   - Go to **Stock Management** on the Website, select `DEMO-101`, enter `5`, note `Supplier shipment #88`, click **Record Stock Receipt**.
   - Quantity becomes `15`.
8. **Record a Sale (Website POS):**
   - Go to **Sales POS**, add `DEMO-101` (qty `3`), click **Create Draft Order** (`total = BDT 1485.00`), then click **Complete Sale**.
9. **View Updated Stock:**
   - Check **Products** (`DEMO-101` is now `12`), **Orders** (`completed`), and **Stock History** (`+10` initial, `+5` receipt, `-3` sale).
   - Refresh in Terminal (`1) View products`) → shows `12`!
10. **Open the Relevant C Source Code:**
    - Open `backend/core/sales/record_sale.c` in VS Code and show `sale_create_draft()` and `sale_complete()`.
11. **Explain the Execution Flow:**
    - Trace: `SalesPage.tsx` → `POST /api/sales/:id/complete` → `cloudflare/runtime-adapter/wasm-bridge.ts` → `backend/api/api_router.c` → `backend/core/sales/record_sale.c` (`sale_complete()`) → `backend/database/repository.c` (`repo_order_complete()`) → PostgreSQL `rpc_complete_sale`.
12. **Show the Relevant SQL Table:**
    - Show `orders`, `order_items`, and `stock_movements` in Supabase (`database/migrations/002_rpc_transactions.sql`).
13. **Demonstrate Role Restrictions:**
    - Sign in as a **Manager** (via Website or Terminal) → try **Sales POS** (hidden in nav; calling API returns `403: Sales actions are available to Admin and Staff.`).
    - Sign in as **Staff** → try **Adjust Stock**, **Delete Product**, **Reports**, **Edit Movement Note**, or **Manage Accounts** → blocked with `403` by C backend; **Orders** and **Stock History** show only Staff's own rows!

---

## Part 2: Quick Reference Per Operation (A–H Breakdown)

### Operation: Add Product
- **A. Website:** Sidebar → **Add Product** → fill ID, name, category, price, quantity → **Save Product**.
- **B. Terminal:** Main Menu → `2) Add product` → enter fields.
- **C. API Request:** `POST /api/products`
- **D. C Function:** `product_add()`
- **E. C Source File:** `backend/core/products/add_product.c`
- **F. SQL Tables:** `products`, `stock_movements`
- **G. DB Change:** 1 row inserted in `products`; if `quantity > 0`, 1 `'receipt'` row inserted in `stock_movements`.
- **H. Verify:** Visible on Website Products table, Terminal `1) View products`, and Supabase `products` table.

### Operation: Receive Stock
- **A. Website:** Sidebar → **Stock Management** → **Receive Stock** tab → pick SKU, quantity, note → **Record Stock Receipt**.
- **B. Terminal:** Main Menu → `4) Receive stock`.
- **C. API Request:** `POST /api/inventory/receive`
- **D. C Function:** `inventory_receive_stock()`
- **E. C Source File:** `backend/core/inventory/receive_stock.c`
- **F. SQL Tables:** `products`, `stock_movements`
- **G. DB Change:** `products.quantity` incremented atomically via `FOR UPDATE`; 1 `'receipt'` row added to `stock_movements`.
- **H. Verify:** Check **Products** quantity and **Stock History** delta (`+qty`).

### Operation: Adjust Stock Count (Admin/Manager Only)
- **A. Website:** Sidebar → **Stock Management** → **Adjust Count** tab → enter counted quantity & note → **Apply Stock Adjustment**.
- **B. Terminal:** Main Menu → `10) Adjust stock count`.
- **C. API Request:** `POST /api/inventory/adjust`
- **D. C Function:** `inventory_adjust_stock()`
- **E. C Source File:** `backend/core/inventory/adjust_stock.c`
- **F. SQL Tables:** `products`, `stock_movements`
- **G. DB Change:** `products.quantity` overwritten; if changed, `'adjustment'` movement inserted with signed `delta`.
- **H. Verify:** Check **Stock History** for `'adjustment'` entry.

### Operation: Record Sale (Admin/Staff Only)
- **A. Website:** Sidebar → **Sales POS** → add products → **Create Draft Order** → **Complete Sale** (or **Cancel Draft**).
- **B. Terminal:** Main Menu → `5) Record sale` → enter `ID:QTY,ID:QTY` → `1) Complete sale`.
- **C. API Requests:** `POST /api/sales/draft`, `POST /api/sales/:id/complete` (or `/cancel`).
- **D. C Functions:** `sale_create_draft()`, `sale_complete()`, `sale_cancel()`.
- **E. C Source File:** `backend/core/sales/record_sale.c`
- **F. SQL Tables:** `orders`, `order_items`, `products`, `stock_movements`
- **G. DB Change:** Draft inserts `orders` + `order_items`; Complete deducts `products.quantity` and inserts `'sale'` movements atomically.
- **H. Verify:** Check **Orders** status (`completed`) and **Stock History** (`-qty`).

### Operation: Delete Zero-Stock Product (Admin/Manager Only)
- **A. Website:** **Products** → **Delete** button on row → **Confirm Delete**.
- **B. Terminal:** Main Menu → `11) Delete zero-stock product`.
- **C. API Request:** `DELETE /api/products/:id`
- **D. C Function:** `product_delete()`
- **E. C Source File:** `backend/core/products/delete_product.c`
- **F. SQL Tables:** `products`, `orders`, `order_items`
- **G. DB Change:** Sets `products.active = FALSE` only when `quantity = 0` and not in any `draft` order.
- **H. Verify:** Product disappears from active catalog while preserving historical order/movement foreign keys.

### Operation: Generate Reports (Admin/Manager Only)
- **A. Website:** Sidebar → **Reports** → optionally pick dates → **Apply Filter** / **Export TXT Report**.
- **B. Terminal:** Main Menu → `8) Reports` → optionally export TXT file.
- **C. API Requests:** `GET /api/reports`, `GET /api/reports/export`
- **D. C Functions:** `report_generate()`, `report_format_text()`
- **E. C Source File:** `backend/core/reports/reports.c`
- **F. SQL Tables:** `products`, `orders`, `stock_movements`, `users`
- **G. DB Change:** Read-only aggregation in C.
- **H. Verify:** Totals match `SUM(quantity * price_cents)` in Supabase.

### Operation: Manage Accounts & Invitations (Admin Only)
- **A. Website:** Sidebar → **Accounts** → **Invite User** / **Approve** / **Disable** / **Enable** / **Unlock** / **Rename**.
- **B. Terminal:** Main Menu → `12) Manage accounts`.
- **C. API Requests:** `GET /api/accounts`, `POST /api/accounts/invite`, `POST /api/accounts/:id/action`, `PATCH /api/accounts/:id/rename`.
- **D. C Functions:** `account_list()`, `account_invite()`, `account_action()`, `account_rename()`.
- **E. C Source File:** `backend/core/accounts/manage_accounts.c`
- **F. SQL Tables:** `users`, `invitations`
- **G. DB Change:** Updates `users` status/role/lockout or creates invited user + `invitations` row.
- **H. Verify:** Log in (or accept invite) with the updated account on Website or Terminal.
