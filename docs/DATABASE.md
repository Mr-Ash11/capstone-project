# Database Design — STOCKROOM 2.0 (Supabase PostgreSQL)

## 1. Entity-Relationship Overview

```
users (id PK, identity UNIQUE)
  ├──< invitations (user_id FK -> users.id, invited_by FK -> users.id)
  ├──< orders (user_id FK -> users.id)
  │       └──< order_items (order_id FK -> orders.id, product_id FK -> products.id)
  └──< stock_movements (user_id FK -> users.id, product_id FK -> products.id, order_id FK -> orders.id)

products (id PK)
  ├──< order_items
  └──< stock_movements

auth_audit_logs (id BIGSERIAL PK)
```

---

## 2. Tables & Integrity Constraints (`database/schema.sql`)

| Table | Primary Key | Key Constraints | Purpose |
|---|---|---|---|
| `users` | `id` (`'U' \|\| nextval('seq_user_id')`) | `identity UNIQUE`, `role IN ('admin','manager','staff')`, `status IN ('pending','active','disabled','invited')`, `question BETWEEN -1 AND 4` | Stores user accounts, PBKDF2 hashes, fail counters, lockouts, and recovery token hashes |
| `invitations` | `id` (`'INV' \|\| nextval('seq_invitation_id')`) | `FK user_id -> users(id)`, `FK invited_by -> users(id)`, `status IN ('pending','accepted','revoked')` | Tracks Admin-issued invitations and acceptance timestamps |
| `products` | `id` (`^[A-Za-z0-9_-]{1,64}$`) | `quantity BETWEEN 0 AND 1000000000`, `price_cents >= 0`, `chk_product_value` (`quantity * price_cents <= 9000000000000`) | Active and soft-deleted (`active=false`) inventory SKUs |
| `orders` | `id` (`'O' \|\| nextval('seq_order_id')`) | `FK user_id -> users(id)`, `status IN ('draft','completed','cancelled')`, `total_cents <= 9000000000000000` | Sales order headers |
| `order_items` | `id` (`BIGSERIAL`) | `FK order_id -> orders(id) ON DELETE CASCADE`, `FK product_id -> products(id)`, `UNIQUE(order_id, product_id)`, `quantity >= 1` | Snapshots `product_name` and `price_cents` at draft creation |
| `stock_movements` | `id` (`'M' \|\| nextval('seq_movement_id')`) | `FK product_id -> products(id)`, `FK user_id -> users(id)`, `FK order_id -> orders(id)`, `type IN ('receipt','adjustment','sale')`, `after_quantity >= 0` | Immutable-delta audit ledger of every stock change |
| `auth_audit_logs` | `id` (`BIGSERIAL`) | `NOT NULL identity, event_type, created_at` | Records login/recovery security events without secrets |

---

## 3. ACID Transactional RPCs (`database/migrations/002_rpc_transactions.sql`)

| RPC Function | Tables Modified | Concurrency Protection |
|---|---|---|
| `rpc_create_product` | `products`, `stock_movements` | Atomic single transaction inserts product + initial `'receipt'` movement |
| `rpc_receive_stock` | `products`, `stock_movements` | `SELECT ... FOR UPDATE` locks product row before incrementing quantity |
| `rpc_adjust_stock` | `products`, `stock_movements` | `SELECT ... FOR UPDATE` locks product row and records `'adjustment'` delta |
| `rpc_delete_product` | `products` | `SELECT ... FOR UPDATE` verifies `quantity = 0` and no `draft` order references |
| `rpc_create_draft_order` | `orders`, `order_items` | Locks each product `FOR UPDATE`, verifies active + stock, snapshots prices |
| `rpc_complete_sale` | `orders`, `products`, `stock_movements` | Locks order + all line-item products (`ORDER BY product_id` prevents deadlocks), verifies all stock before deducting any row |
| `rpc_cancel_sale` | `orders` | `SELECT ... FOR UPDATE` verifies `'draft'` status |
| `rpc_create_invitation` | `users`, `invitations` | Atomically creates invited user and invitation audit row |
| `rpc_accept_invitation` | `users`, `invitations` | Atomically activates user and marks invitation `'accepted'` |

---

## 4. Row-Level Security & Realtime (`database/migrations/003_rls_and_realtime.sql`)
- RLS is enabled on **all 7 tables**.
- Browser `anon` keys cannot read `users`, `invitations`, `orders`, `stock_movements`, or `auth_audit_logs`, and cannot write to any table.
- `products` is added to `supabase_realtime` publication so the web UI refreshes live whenever the Native Terminal or another browser modifies inventory.
