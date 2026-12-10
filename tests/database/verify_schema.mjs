import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const rootDir = path.resolve(__dirname, "../..");

const schemaSql = fs.readFileSync(path.join(rootDir, "database/schema.sql"), "utf8");
const rpcSql = fs.readFileSync(path.join(rootDir, "database/migrations/002_rpc_transactions.sql"), "utf8");
const rlsSql = fs.readFileSync(path.join(rootDir, "database/migrations/003_rls_and_realtime.sql"), "utf8");

const requiredTables = [
  "users",
  "invitations",
  "products",
  "orders",
  "order_items",
  "stock_movements",
  "auth_audit_logs",
];

for (const tbl of requiredTables) {
  assert.match(schemaSql, new RegExp(`CREATE TABLE IF NOT EXISTS ${tbl}\\b`), `Missing table ${tbl}`);
  assert.match(rlsSql, new RegExp(`ALTER TABLE ${tbl} ENABLE ROW LEVEL SECURITY`), `Missing RLS on ${tbl}`);
}

assert.match(schemaSql, /REFERENCES users\(id\)/);
assert.match(schemaSql, /REFERENCES orders\(id\) ON DELETE CASCADE/);
assert.match(schemaSql, /REFERENCES products\(id\)/);
assert.match(schemaSql, /chk_product_value/);

const requiredRpcs = [
  "rpc_create_product",
  "rpc_receive_stock",
  "rpc_adjust_stock",
  "rpc_delete_product",
  "rpc_create_draft_order",
  "rpc_complete_sale",
  "rpc_cancel_sale",
  "rpc_create_invitation",
  "rpc_accept_invitation",
];

for (const fn of requiredRpcs) {
  assert.match(rpcSql, new RegExp(`CREATE OR REPLACE FUNCTION ${fn}\\b`), `Missing RPC ${fn}`);
}
assert.match(rpcSql, /FOR UPDATE/, "Missing row-level concurrency locking");
assert.match(rlsSql, /ALTER PUBLICATION supabase_realtime ADD TABLE products/);

console.log("[PASS] verify_schema (All 7 tables, FKs, CHECK constraints, 9 RPCs, FOR UPDATE locks, RLS & Realtime verified)");
