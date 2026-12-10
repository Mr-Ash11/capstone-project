-- ============================================================================
-- Migration 002: Transaction-Safe PostgreSQL RPC Functions
-- Guarantees ACID atomicity and row-level concurrency locking (FOR UPDATE)
-- across both Cloudflare C/WASM Workers and Native C Terminal.
-- ============================================================================

-- 1. Create product + optional initial stock movement atomically
CREATE OR REPLACE FUNCTION rpc_create_product(
    p_id TEXT,
    p_name TEXT,
    p_category TEXT,
    p_price_cents BIGINT,
    p_quantity BIGINT,
    p_user_id TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_mov_id TEXT;
BEGIN
    IF EXISTS (SELECT 1 FROM products WHERE id = p_id) THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product ID already exists.');
    END IF;

    INSERT INTO products (id, name, category, quantity, price_cents, active, created_at, updated_at)
    VALUES (p_id, p_name, p_category, p_quantity, p_price_cents, TRUE, p_now, p_now);

    IF p_quantity > 0 THEN
        v_mov_id := 'M' || nextval('seq_movement_id');
        INSERT INTO stock_movements (id, product_id, delta, type, user_id, order_id, note, after_quantity, created_at)
        VALUES (v_mov_id, p_id, p_quantity, 'receipt', p_user_id, NULL, 'Initial stock', p_quantity, p_now);
    END IF;

    RETURN jsonb_build_object('ok', true, 'product_id', p_id, 'movement_id', COALESCE(v_mov_id, ''));
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', SQLERRM);
END;
$$;

-- 2. Receive stock atomically with row lock
CREATE OR REPLACE FUNCTION rpc_receive_stock(
    p_product_id TEXT,
    p_amount BIGINT,
    p_user_id TEXT,
    p_note TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_prod RECORD;
    v_new_qty BIGINT;
    v_mov_id TEXT;
BEGIN
    SELECT * INTO v_prod FROM products WHERE id = p_product_id FOR UPDATE;
    IF NOT FOUND OR NOT v_prod.active THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product not found.');
    END IF;

    IF p_amount < 1 OR v_prod.quantity > 1000000000 - p_amount THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Quantity exceeds maximum limit.');
    END IF;

    v_new_qty := v_prod.quantity + p_amount;
    IF v_prod.price_cents > 0 AND v_new_qty > 9000000000000 / v_prod.price_cents THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Total product stock value exceeds limit.');
    END IF;

    UPDATE products SET quantity = v_new_qty, updated_at = p_now WHERE id = p_product_id;

    v_mov_id := 'M' || nextval('seq_movement_id');
    INSERT INTO stock_movements (id, product_id, delta, type, user_id, order_id, note, after_quantity, created_at)
    VALUES (v_mov_id, p_product_id, p_amount, 'receipt', p_user_id, NULL, p_note, v_new_qty, p_now);

    RETURN jsonb_build_object('ok', true, 'after_quantity', v_new_qty, 'movement_id', v_mov_id);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', SQLERRM);
END;
$$;

-- 3. Adjust stock count atomically with row lock
CREATE OR REPLACE FUNCTION rpc_adjust_stock(
    p_product_id TEXT,
    p_new_qty BIGINT,
    p_user_id TEXT,
    p_note TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_prod RECORD;
    v_delta BIGINT;
    v_mov_id TEXT := '';
BEGIN
    SELECT * INTO v_prod FROM products WHERE id = p_product_id FOR UPDATE;
    IF NOT FOUND OR NOT v_prod.active THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product not found.');
    END IF;

    IF p_new_qty < 0 OR p_new_qty > 1000000000 THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Invalid stock quantity.');
    END IF;

    IF v_prod.price_cents > 0 AND p_new_qty > 9000000000000 / v_prod.price_cents THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Total product stock value exceeds limit.');
    END IF;

    v_delta := p_new_qty - v_prod.quantity;
    UPDATE products SET quantity = p_new_qty, updated_at = p_now WHERE id = p_product_id;

    IF v_delta <> 0 THEN
        v_mov_id := 'M' || nextval('seq_movement_id');
        INSERT INTO stock_movements (id, product_id, delta, type, user_id, order_id, note, after_quantity, created_at)
        VALUES (v_mov_id, p_product_id, v_delta, 'adjustment', p_user_id, NULL, p_note, p_new_qty, p_now);
    END IF;

    RETURN jsonb_build_object('ok', true, 'delta', v_delta, 'after_quantity', p_new_qty, 'movement_id', v_mov_id);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', SQLERRM);
END;
$$;

-- 4. Delete eligible zero-stock product atomically
CREATE OR REPLACE FUNCTION rpc_delete_product(
    p_product_id TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_prod RECORD;
BEGIN
    SELECT * INTO v_prod FROM products WHERE id = p_product_id FOR UPDATE;
    IF NOT FOUND OR NOT v_prod.active THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product not found.');
    END IF;

    IF v_prod.quantity <> 0 THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product must have zero stock and no draft orders before deletion.');
    END IF;

    IF EXISTS (
        SELECT 1 FROM order_items oi
        JOIN orders o ON o.id = oi.order_id
        WHERE oi.product_id = p_product_id AND o.status = 'draft'
    ) THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Product must have zero stock and no draft orders before deletion.');
    END IF;

    UPDATE products SET active = FALSE, updated_at = p_now WHERE id = p_product_id;
    RETURN jsonb_build_object('ok', true);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', SQLERRM);
END;
$$;

-- 5. Create draft sale order atomically (p_items_json: [{"product_id":"P1","quantity":2}, ...])
CREATE OR REPLACE FUNCTION rpc_create_draft_order(
    p_user_id TEXT,
    p_items_json JSONB,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_order_id TEXT;
    v_item JSONB;
    v_prod RECORD;
    v_qty BIGINT;
    v_total BIGINT := 0;
    v_count INTEGER := 0;
BEGIN
    IF jsonb_typeof(p_items_json) <> 'array' OR jsonb_array_length(p_items_json) < 1 OR jsonb_array_length(p_items_json) > 20 THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Use 1-20 distinct active products with positive quantities within current stock.');
    END IF;

    v_order_id := 'O' || nextval('seq_order_id');
    INSERT INTO orders (id, status, user_id, created_at, total_cents, completed_at)
    VALUES (v_order_id, 'draft', p_user_id, p_now, 0, 0);

    FOR v_item IN SELECT * FROM jsonb_array_elements(p_items_json) LOOP
        v_qty := (v_item->>'quantity')::BIGINT;
        SELECT * INTO v_prod FROM products WHERE id = (v_item->>'product_id') FOR UPDATE;
        IF NOT FOUND OR NOT v_prod.active OR v_qty < 1 OR v_qty > v_prod.quantity THEN
            RAISE EXCEPTION 'INVALID_ITEMS';
        END IF;
        IF v_prod.price_cents > 0 AND v_qty > 9000000000000000 / v_prod.price_cents THEN
            RAISE EXCEPTION 'INVALID_ITEMS';
        END IF;
        IF v_total > 9000000000000000 - (v_qty * v_prod.price_cents) THEN
            RAISE EXCEPTION 'INVALID_ITEMS';
        END IF;
        v_total := v_total + (v_qty * v_prod.price_cents);

        INSERT INTO order_items (order_id, product_id, product_name, quantity, price_cents)
        VALUES (v_order_id, v_prod.id, v_prod.name, v_qty, v_prod.price_cents);
        v_count := v_count + 1;
    END LOOP;

    UPDATE orders SET total_cents = v_total WHERE id = v_order_id;
    RETURN jsonb_build_object('ok', true, 'order_id', v_order_id, 'total_cents', v_total, 'item_count', v_count);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', 'Use 1-20 distinct active products with positive quantities within current stock.');
END;
$$;

-- 6. Complete draft sale atomically: lock order + all products, check stock, deduct, record movements
CREATE OR REPLACE FUNCTION rpc_complete_sale(
    p_order_id TEXT,
    p_actor_id TEXT,
    p_actor_role TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_order RECORD;
    v_item RECORD;
    v_prod RECORD;
    v_mov_id TEXT;
    v_new_qty BIGINT;
BEGIN
    SELECT * INTO v_order FROM orders WHERE id = p_order_id FOR UPDATE;
    IF NOT FOUND THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Order not found.');
    END IF;

    IF p_actor_role = 'staff' AND v_order.user_id <> p_actor_id THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Permission denied for this order.');
    END IF;

    IF v_order.status <> 'draft' THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Only draft orders can be completed or cancelled. This order has already been processed.');
    END IF;

    -- Lock and verify ALL line items before modifying any stock
    FOR v_item IN SELECT * FROM order_items WHERE order_id = p_order_id ORDER BY product_id LOOP
        SELECT * INTO v_prod FROM products WHERE id = v_item.product_id FOR UPDATE;
        IF NOT FOUND OR NOT v_prod.active OR v_prod.quantity < v_item.quantity THEN
            RETURN jsonb_build_object('ok', false, 'error', 'Insufficient stock. No stock or order records were changed.');
        END IF;
    END LOOP;

    -- Deduct stock and insert stock movements
    FOR v_item IN SELECT * FROM order_items WHERE order_id = p_order_id ORDER BY product_id LOOP
        SELECT * INTO v_prod FROM products WHERE id = v_item.product_id FOR UPDATE;
        v_new_qty := v_prod.quantity - v_item.quantity;
        UPDATE products SET quantity = v_new_qty, updated_at = p_now WHERE id = v_item.product_id;

        v_mov_id := 'M' || nextval('seq_movement_id');
        INSERT INTO stock_movements (id, product_id, delta, type, user_id, order_id, note, after_quantity, created_at)
        VALUES (v_mov_id, v_item.product_id, -v_item.quantity, 'sale', p_actor_id, p_order_id, 'Completed sale', v_new_qty, p_now);
    END LOOP;

    UPDATE orders SET status = 'completed', completed_at = p_now WHERE id = p_order_id;
    RETURN jsonb_build_object('ok', true, 'order_id', p_order_id);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', 'Could not complete sale.');
END;
$$;

-- 7. Cancel draft order atomically
CREATE OR REPLACE FUNCTION rpc_cancel_sale(
    p_order_id TEXT,
    p_actor_id TEXT,
    p_actor_role TEXT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_order RECORD;
BEGIN
    SELECT * INTO v_order FROM orders WHERE id = p_order_id FOR UPDATE;
    IF NOT FOUND THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Order not found.');
    END IF;

    IF p_actor_role = 'staff' AND v_order.user_id <> p_actor_id THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Permission denied for this order.');
    END IF;

    IF v_order.status <> 'draft' THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Only draft orders can be completed or cancelled. This order has already been processed.');
    END IF;

    UPDATE orders SET status = 'cancelled' WHERE id = p_order_id;
    RETURN jsonb_build_object('ok', true, 'order_id', p_order_id);
END;
$$;

-- 8. Create invited user + invitation record atomically
CREATE OR REPLACE FUNCTION rpc_create_invitation(
    p_name TEXT,
    p_identity TEXT,
    p_code_hash TEXT,
    p_role TEXT,
    p_invited_by TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
    v_user_id TEXT;
    v_inv_id TEXT;
BEGIN
    IF EXISTS (SELECT 1 FROM users WHERE identity = p_identity) THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Identity is unavailable.');
    END IF;

    v_user_id := 'U' || nextval('seq_user_id');
    INSERT INTO users (id, name, identity, password_hash, role, status, question, answer_hash, created_at, updated_at)
    VALUES (v_user_id, p_name, p_identity, p_code_hash, p_role, 'invited', -1, '', p_now, p_now);

    v_inv_id := 'INV' || nextval('seq_invitation_id');
    INSERT INTO invitations (id, user_id, invited_by, code_hash, role, status, created_at, accepted_at)
    VALUES (v_inv_id, v_user_id, p_invited_by, p_code_hash, p_role, 'pending', p_now, 0);

    RETURN jsonb_build_object('ok', true, 'user_id', v_user_id, 'invitation_id', v_inv_id);
EXCEPTION WHEN OTHERS THEN
    RETURN jsonb_build_object('ok', false, 'error', SQLERRM);
END;
$$;

-- 9. Accept invitation atomically
CREATE OR REPLACE FUNCTION rpc_accept_invitation(
    p_user_id TEXT,
    p_password_hash TEXT,
    p_question INTEGER,
    p_answer_hash TEXT,
    p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
BEGIN
    UPDATE users
    SET password_hash = p_password_hash,
        question = p_question,
        answer_hash = p_answer_hash,
        status = 'active',
        password_fails = 0,
        answer_fails = 0,
        lock_until = 0,
        updated_at = p_now
    WHERE id = p_user_id AND status = 'invited';

    IF NOT FOUND THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Invitation invalid or unavailable.');
    END IF;

    UPDATE invitations
    SET status = 'accepted', accepted_at = p_now
    WHERE user_id = p_user_id AND status = 'pending';

    RETURN jsonb_build_object('ok', true);
END;
$$;
