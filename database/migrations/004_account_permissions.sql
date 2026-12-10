-- Default access stays in the C policy. This column stores explicit grants only.
BEGIN;

ALTER TABLE users
    ADD COLUMN IF NOT EXISTS permission_grants INTEGER NOT NULL DEFAULT 0
    CHECK (permission_grants BETWEEN 0 AND 7);

-- The C backend calls these procedures with the service role. Restricting
-- their execution keeps browser credentials outside the mutation interface.
DO $$
DECLARE
    signature regprocedure;
BEGIN
    FOREACH signature IN ARRAY ARRAY[
        'public.rpc_create_product(text,text,text,bigint,bigint,text,bigint)'::regprocedure,
        'public.rpc_receive_stock(text,bigint,text,text,bigint)'::regprocedure,
        'public.rpc_adjust_stock(text,bigint,text,text,bigint)'::regprocedure,
        'public.rpc_delete_product(text,bigint)'::regprocedure,
        'public.rpc_create_draft_order(text,jsonb,bigint)'::regprocedure,
        'public.rpc_complete_sale(text,text,text,bigint)'::regprocedure,
        'public.rpc_cancel_sale(text,text,text)'::regprocedure,
        'public.rpc_create_invitation(text,text,text,text,text,bigint)'::regprocedure,
        'public.rpc_accept_invitation(text,text,integer,text,bigint)'::regprocedure
    ]
    LOOP
        EXECUTE format('REVOKE EXECUTE ON FUNCTION %s FROM PUBLIC, anon, authenticated', signature);
        EXECUTE format('GRANT EXECUTE ON FUNCTION %s TO service_role', signature);
    END LOOP;
END $$;

COMMIT;
