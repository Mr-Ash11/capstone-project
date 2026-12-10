-- ============================================================================
-- Migration 003: Row-Level Security (RLS) & Supabase Realtime Publication
--
-- Security Design:
-- 1. All tables enable RLS. Public anon/authenticated browser keys have NO
--    direct write access and NO read access to sensitive tables (users, etc.).
-- 2. The C/WASM Cloudflare Worker & Native C Terminal use the server-side
--    SUPABASE_SERVICE_ROLE_KEY (never exposed to browser).
-- 3. Public Realtime broadcast channel / table publication only emits minimal
--    inventory change events (products, orders, stock_movements) so the UI
--    auto-refreshes via the C/WASM API when terminal or other users make edits.
-- ============================================================================

ALTER TABLE users ENABLE ROW LEVEL SECURITY;
ALTER TABLE invitations ENABLE ROW LEVEL SECURITY;
ALTER TABLE products ENABLE ROW LEVEL SECURITY;
ALTER TABLE orders ENABLE ROW LEVEL SECURITY;
ALTER TABLE order_items ENABLE ROW LEVEL SECURITY;
ALTER TABLE stock_movements ENABLE ROW LEVEL SECURITY;
ALTER TABLE auth_audit_logs ENABLE ROW LEVEL SECURITY;

-- Deny all direct browser/anon access to users, invitations, auth_audit_logs, orders, movements
-- Only allow anon SELECT on non-sensitive active products if Realtime postgres_changes
-- needs to notify connected dashboards of product catalog changes (actual mutations
-- and full queries always pass through the C/WASM Worker API).
DROP POLICY IF EXISTS "Allow anon realtime read products" ON products;
CREATE POLICY "Allow anon realtime read products"
    ON products FOR SELECT
    TO anon
    USING (active = true);

-- Enable Supabase Realtime on key operational tables
DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM pg_publication WHERE pubname = 'supabase_realtime') THEN
        ALTER PUBLICATION supabase_realtime ADD TABLE products;
    END IF;
EXCEPTION WHEN duplicate_object THEN
    NULL;
END $$;
