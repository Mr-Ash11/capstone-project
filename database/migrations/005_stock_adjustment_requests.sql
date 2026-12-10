BEGIN;

CREATE TABLE IF NOT EXISTS public.stock_adjustment_requests (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    product_id TEXT NOT NULL REFERENCES public.products(id),
    requested_by TEXT NOT NULL REFERENCES public.users(id),
    expected_quantity BIGINT NOT NULL CHECK (expected_quantity BETWEEN 0 AND 1000000000),
    counted_quantity BIGINT NOT NULL CHECK (counted_quantity BETWEEN 0 AND 1000000000),
    note TEXT NOT NULL CHECK (char_length(note) BETWEEN 1 AND 200),
    status TEXT NOT NULL DEFAULT 'pending' CHECK (status IN ('pending', 'approved', 'rejected')),
    created_at BIGINT NOT NULL,
    reviewed_by TEXT REFERENCES public.users(id),
    reviewed_at BIGINT,
    CHECK (
        (status = 'pending' AND reviewed_by IS NULL AND reviewed_at IS NULL)
        OR (status <> 'pending' AND reviewed_by IS NOT NULL AND reviewed_at IS NOT NULL)
    )
);

CREATE UNIQUE INDEX IF NOT EXISTS stock_adjustment_one_pending_per_requester
    ON public.stock_adjustment_requests (requested_by, product_id) WHERE status = 'pending';
CREATE INDEX IF NOT EXISTS stock_adjustment_requester_history
    ON public.stock_adjustment_requests (requested_by, created_at DESC, id DESC);
ALTER TABLE public.stock_adjustment_requests ENABLE ROW LEVEL SECURITY;
REVOKE ALL ON public.stock_adjustment_requests FROM PUBLIC, anon, authenticated;
GRANT SELECT, INSERT, UPDATE ON public.stock_adjustment_requests TO service_role;
GRANT USAGE ON SEQUENCE public.stock_adjustment_requests_id_seq TO service_role;

CREATE OR REPLACE FUNCTION public.rpc_review_stock_adjustment(
    p_request_id BIGINT, p_reviewer_id TEXT, p_approve BOOLEAN, p_now BIGINT
) RETURNS JSONB
LANGUAGE plpgsql
SECURITY INVOKER
SET search_path = public, pg_temp
AS $$
DECLARE
    request_row public.stock_adjustment_requests%ROWTYPE;
    current_qty BIGINT;
    adjustment JSONB;
BEGIN
    SELECT * INTO request_row FROM public.stock_adjustment_requests
        WHERE id = p_request_id FOR UPDATE;
    IF NOT FOUND THEN
        RETURN jsonb_build_object('ok', false, 'error', 'Adjustment request not found.');
    END IF;
    IF request_row.status <> 'pending' THEN
        RETURN jsonb_build_object('ok', false, 'error', 'This request was already reviewed.');
    END IF;
    IF request_row.requested_by = p_reviewer_id THEN
        RETURN jsonb_build_object('ok', false, 'error', 'You cannot review your own request.');
    END IF;

    IF p_approve THEN
        SELECT quantity INTO current_qty FROM public.products
            WHERE id = request_row.product_id AND active FOR UPDATE;
        IF NOT FOUND THEN
            RETURN jsonb_build_object('ok', false, 'error', 'Product not found.');
        END IF;
        IF current_qty <> request_row.expected_quantity THEN
            RETURN jsonb_build_object('ok', false, 'error', 'Stock changed after this count. Reject the request and ask for a fresh count.');
        END IF;
        adjustment := public.rpc_adjust_stock(
            request_row.product_id, request_row.counted_quantity, p_reviewer_id,
            request_row.note, p_now
        );
        IF (adjustment->>'ok')::boolean IS NOT TRUE THEN
            RETURN adjustment;
        END IF;
    END IF;
    UPDATE public.stock_adjustment_requests
        SET status = CASE WHEN p_approve THEN 'approved' ELSE 'rejected' END,
            reviewed_by = p_reviewer_id, reviewed_at = p_now
        WHERE id = p_request_id;
    RETURN jsonb_build_object('ok', true);
END;
$$;

REVOKE EXECUTE ON FUNCTION public.rpc_review_stock_adjustment(bigint,text,boolean,bigint)
    FROM PUBLIC, anon, authenticated;
GRANT EXECUTE ON FUNCTION public.rpc_review_stock_adjustment(bigint,text,boolean,bigint)
    TO service_role;

COMMIT;
