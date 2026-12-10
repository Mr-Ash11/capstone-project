-- ============================================================================
-- STOCKROOM 2.0 - COMPLETE SUPABASE POSTGRESQL SCHEMA
-- Single source of truth shared by Cloudflare C/WASM Worker & Native C Terminal
-- ============================================================================

CREATE EXTENSION IF NOT EXISTS pgcrypto;

-- Sequences for human-readable IDs matching legacy format (U1, O1, M1, INV1)
CREATE SEQUENCE IF NOT EXISTS seq_user_id START 1;
CREATE SEQUENCE IF NOT EXISTS seq_order_id START 1;
CREATE SEQUENCE IF NOT EXISTS seq_movement_id START 1;
CREATE SEQUENCE IF NOT EXISTS seq_invitation_id START 1;

-- 1. USERS
CREATE TABLE IF NOT EXISTS users (
    id                  TEXT PRIMARY KEY DEFAULT ('U' || nextval('seq_user_id')),
    name                TEXT NOT NULL CHECK (char_length(name) BETWEEN 1 AND 80),
    identity            TEXT NOT NULL UNIQUE CHECK (char_length(identity) BETWEEN 3 AND 112),
    password_hash       TEXT NOT NULL,
    role                TEXT NOT NULL CHECK (role IN ('admin', 'manager', 'staff')),
    status              TEXT NOT NULL CHECK (status IN ('pending', 'active', 'disabled', 'invited')),
    question            INTEGER NOT NULL DEFAULT -1 CHECK (question BETWEEN -1 AND 4),
    answer_hash         TEXT NOT NULL DEFAULT '',
    password_fails      INTEGER NOT NULL DEFAULT 0 CHECK (password_fails >= 0),
    answer_fails        INTEGER NOT NULL DEFAULT 0 CHECK (answer_fails >= 0),
    lock_until          BIGINT NOT NULL DEFAULT 0,
    recovery_token_hash TEXT NOT NULL DEFAULT '',
    recovery_expires_at BIGINT NOT NULL DEFAULT 0,
    token_version       INTEGER NOT NULL DEFAULT 1,
    created_at          BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT),
    updated_at          BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT)
);

CREATE INDEX IF NOT EXISTS idx_users_identity ON users(identity);
CREATE INDEX IF NOT EXISTS idx_users_role_status ON users(role, status);

-- 2. INVITATIONS
CREATE TABLE IF NOT EXISTS invitations (
    id          TEXT PRIMARY KEY DEFAULT ('INV' || nextval('seq_invitation_id')),
    user_id     TEXT NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    invited_by  TEXT NOT NULL REFERENCES users(id),
    code_hash   TEXT NOT NULL,
    role        TEXT NOT NULL CHECK (role IN ('manager', 'staff')),
    status      TEXT NOT NULL CHECK (status IN ('pending', 'accepted', 'revoked')),
    created_at  BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT),
    accepted_at BIGINT NOT NULL DEFAULT 0
);

CREATE INDEX IF NOT EXISTS idx_invitations_user_id ON invitations(user_id);

-- 3. PRODUCTS
CREATE TABLE IF NOT EXISTS products (
    id          TEXT PRIMARY KEY CHECK (id ~ '^[A-Za-z0-9_-]{1,64}$'),
    name        TEXT NOT NULL CHECK (char_length(name) BETWEEN 1 AND 80),
    category    TEXT NOT NULL CHECK (char_length(category) BETWEEN 1 AND 60),
    quantity    BIGINT NOT NULL CHECK (quantity >= 0 AND quantity <= 1000000000),
    price_cents BIGINT NOT NULL CHECK (price_cents >= 0 AND price_cents <= 100000000099),
    active      BOOLEAN NOT NULL DEFAULT TRUE,
    created_at  BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT),
    updated_at  BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT),
    CONSTRAINT chk_product_value CHECK (price_cents = 0 OR quantity <= 9000000000000 / price_cents)
);

CREATE INDEX IF NOT EXISTS idx_products_active_cat ON products(active, category);
CREATE INDEX IF NOT EXISTS idx_products_low_stock ON products(active, quantity);

-- 4. ORDERS
CREATE TABLE IF NOT EXISTS orders (
    id           TEXT PRIMARY KEY DEFAULT ('O' || nextval('seq_order_id')),
    status       TEXT NOT NULL CHECK (status IN ('draft', 'completed', 'cancelled')),
    user_id      TEXT NOT NULL REFERENCES users(id),
    created_at   BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT),
    total_cents  BIGINT NOT NULL CHECK (total_cents >= 0 AND total_cents <= 9000000000000000),
    completed_at BIGINT NOT NULL DEFAULT 0
);

CREATE INDEX IF NOT EXISTS idx_orders_user_created ON orders(user_id, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_orders_status ON orders(status);

-- 5. ORDER ITEMS
CREATE TABLE IF NOT EXISTS order_items (
    id           BIGSERIAL PRIMARY KEY,
    order_id     TEXT NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    product_id   TEXT NOT NULL REFERENCES products(id),
    product_name TEXT NOT NULL CHECK (char_length(product_name) BETWEEN 1 AND 80),
    quantity     BIGINT NOT NULL CHECK (quantity >= 1 AND quantity <= 1000000000),
    price_cents  BIGINT NOT NULL CHECK (price_cents >= 0),
    UNIQUE (order_id, product_id)
);

CREATE INDEX IF NOT EXISTS idx_order_items_order ON order_items(order_id);
CREATE INDEX IF NOT EXISTS idx_order_items_product ON order_items(product_id);

-- 6. STOCK MOVEMENTS
CREATE TABLE IF NOT EXISTS stock_movements (
    id             TEXT PRIMARY KEY DEFAULT ('M' || nextval('seq_movement_id')),
    product_id     TEXT NOT NULL REFERENCES products(id),
    delta          BIGINT NOT NULL,
    type           TEXT NOT NULL CHECK (type IN ('receipt', 'adjustment', 'sale')),
    user_id        TEXT NOT NULL REFERENCES users(id),
    order_id       TEXT NULL REFERENCES orders(id),
    note           TEXT NOT NULL CHECK (char_length(note) BETWEEN 1 AND 200),
    after_quantity BIGINT NOT NULL CHECK (after_quantity >= 0),
    created_at     BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT)
);

CREATE INDEX IF NOT EXISTS idx_movements_created ON stock_movements(created_at DESC);
CREATE INDEX IF NOT EXISTS idx_movements_user ON stock_movements(user_id);
CREATE INDEX IF NOT EXISTS idx_movements_product ON stock_movements(product_id);

-- 7. AUTHENTICATION & SECURITY RATE-LIMIT / AUDIT METADATA
CREATE TABLE IF NOT EXISTS auth_audit_logs (
    id         BIGSERIAL PRIMARY KEY,
    identity   TEXT NOT NULL,
    event_type TEXT NOT NULL,
    ip_hint    TEXT NOT NULL DEFAULT '',
    created_at BIGINT NOT NULL DEFAULT (EXTRACT(EPOCH FROM NOW())::BIGINT)
);

CREATE INDEX IF NOT EXISTS idx_auth_audit_identity_time ON auth_audit_logs(identity, created_at DESC);
