import assert from "node:assert/strict";
import fs from "node:fs";
import crypto from "node:crypto";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const rootDir = path.resolve(__dirname, "../..");
const wasmPath = path.join(rootDir, "cloudflare/wasm/stockroom_core.wasm");
const wasmBytes = fs.readFileSync(wasmPath);
const wasmModule = new WebAssembly.Module(wasmBytes);

const enc = new TextEncoder();
const dec = new TextDecoder();

/**
 * Simulates the shared Supabase PostgreSQL PostgREST + PL/pgSQL RPC layer
 * so we can execute the compiled C/WASM binary end-to-end offline.
 */
function createMockSupabase() {
  const db = {
    seqUser: 1,
    seqInv: 1,
    seqOrder: 1,
    seqMove: 1,
    users: [],
    invitations: [],
    products: [],
    orders: [],
    order_items: [],
    stock_movements: [],
    stock_adjustment_requests: [],
    audit: [],
  };

  function handler(method, reqPath, rawBody) {
    const body = rawBody ? JSON.parse(rawBody) : {};
    const url = new URL("https://mock.supabase.co" + reqPath);
    const p = url.pathname;

    if (p === "/rest/v1/users") {
      if (method === "GET") {
        const roleEq = url.searchParams.get("role");
        const idEq = url.searchParams.get("id");
        const identEq = url.searchParams.get("identity");
        let rows = db.users;
        if (roleEq?.startsWith("eq.")) rows = rows.filter((u) => u.role === roleEq.slice(3));
        if (idEq?.startsWith("eq.")) rows = rows.filter((u) => u.id === idEq.slice(3));
        if (identEq?.startsWith("eq.")) rows = rows.filter((u) => u.identity === identEq.slice(3));
        return { status: 200, text: JSON.stringify(rows) };
      }
      if (method === "POST") {
        const u = {
          id: `U${db.seqUser++}`,
          ...body,
          password_fails: 0,
          answer_fails: 0,
          lock_until: 0,
          recovery_token_hash: "",
          recovery_expires_at: 0,
          token_version: 1,
        };
        db.users.push(u);
        return { status: 201, text: JSON.stringify([u]) };
      }
      if (method === "PATCH") {
        const idEq = url.searchParams.get("id")?.slice(3);
        const u = db.users.find((x) => x.id === idEq);
        if (!u) return { status: 404, text: "[]" };
        Object.assign(u, body);
        return { status: 200, text: JSON.stringify([u]) };
      }
    }

    if (p === "/rest/v1/products") {
      if (method === "GET") {
        const idEq = url.searchParams.get("id");
        const activeEq = url.searchParams.get("active");
        let rows = db.products;
        if (idEq?.startsWith("eq.")) rows = rows.filter((x) => x.id === idEq.slice(3));
        if (activeEq === "eq.true") rows = rows.filter((x) => x.active);
        return { status: 200, text: JSON.stringify(rows) };
      }
      if (method === "PATCH") {
        const idEq = url.searchParams.get("id")?.slice(3);
        const prod = db.products.find((x) => x.id === idEq);
        if (!prod) return { status: 404, text: "[]" };
        Object.assign(prod, body);
        return { status: 200, text: JSON.stringify([prod]) };
      }
    }

    if (p === "/rest/v1/orders" && method === "GET") {
      const uid = url.searchParams.get("user_id");
      const rows = uid?.startsWith("eq.")
        ? db.orders.filter((o) => o.user_id === uid.slice(3))
        : db.orders;
      return { status: 200, text: JSON.stringify(rows) };
    }

    if (p === "/rest/v1/stock_adjustment_requests") {
      const requester = url.searchParams.get("requested_by");
      const rows = db.stock_adjustment_requests;
      if (method === "GET") {
        return { status: 200, text: JSON.stringify(requester ? rows.filter((row) => row.requested_by === requester.slice(3)) : rows) };
      }
      if (method === "POST") {
        if (rows.some((row) => row.status === "pending" && row.product_id === body.product_id && row.requested_by === body.requested_by)) {
          return { status: 409, text: "{}" };
        }
        const row = { id: rows.length + 1, status: "pending", ...body };
        rows.push(row);
        return { status: 201, text: JSON.stringify([row]) };
      }
    }

    if (p === "/rest/v1/rpc/rpc_review_stock_adjustment" && method === "POST") {
      const row = db.stock_adjustment_requests.find((item) => item.id === body.p_request_id);
      const product = db.products.find((item) => item.id === row?.product_id);
      if (!row || !product) return { status: 200, text: JSON.stringify({ ok: false, error: "Request not found." }) };
      if (row.status !== "pending" || row.requested_by === body.p_reviewer_id ||
          (body.p_approve && product.quantity !== row.expected_quantity)) {
        return { status: 200, text: JSON.stringify({ ok: false, error: "Request conflicts with current state." }) };
      }
      row.status = body.p_approve ? "approved" : "rejected";
      row.reviewed_by = body.p_reviewer_id;
      row.reviewed_at = body.p_now;
      if (body.p_approve) product.quantity = row.counted_quantity;
      return { status: 200, text: '{"ok":true}' };
    }

    if (p === "/rest/v1/order_items" && method === "GET") {
      return { status: 200, text: JSON.stringify(db.order_items) };
    }

    if (p === "/rest/v1/stock_movements") {
      if (method === "GET") {
        const uid = url.searchParams.get("user_id");
        const id = url.searchParams.get("id");
        let rows = db.stock_movements;
        if (uid?.startsWith("eq.")) rows = rows.filter((m) => m.user_id === uid.slice(3));
        if (id?.startsWith("eq.")) rows = rows.filter((m) => m.id === id.slice(3));
        return { status: 200, text: JSON.stringify(rows) };
      }
      if (method === "PATCH") {
        const id = url.searchParams.get("id")?.slice(3);
        const mov = db.stock_movements.find((m) => m.id === id);
        if (!mov) return { status: 404, text: "[]" };
        Object.assign(mov, body);
        return { status: 200, text: JSON.stringify([mov]) };
      }
    }

    if (p === "/rest/v1/auth_audit_logs" && method === "POST") {
      db.audit.push(body);
      return { status: 201, text: "[]" };
    }

    if (p === "/rest/v1/rpc/rpc_create_product") {
      if (db.products.some((x) => x.id === body.p_id)) {
        return { status: 200, text: JSON.stringify({ ok: false, error: "Product ID already exists." }) };
      }
      db.products.push({
        id: body.p_id,
        name: body.p_name,
        category: body.p_category,
        price_cents: body.p_price_cents,
        quantity: body.p_quantity,
        active: true,
        created_at: body.p_now,
        updated_at: body.p_now,
      });
      let movId = "";
      if (body.p_quantity > 0) {
        movId = `M${db.seqMove++}`;
        db.stock_movements.push({
          id: movId,
          product_id: body.p_id,
          delta: body.p_quantity,
          type: "receipt",
          user_id: body.p_user_id,
          order_id: "",
          note: "Initial stock",
          after_quantity: body.p_quantity,
          created_at: body.p_now,
        });
      }
      return { status: 200, text: JSON.stringify({ ok: true, product_id: body.p_id, movement_id: movId }) };
    }

    if (p === "/rest/v1/rpc/rpc_receive_stock") {
      const prod = db.products.find((x) => x.id === body.p_product_id && x.active);
      if (!prod) return { status: 200, text: JSON.stringify({ ok: false, error: "Product not found." }) };
      prod.quantity += body.p_amount;
      const movId = `M${db.seqMove++}`;
      db.stock_movements.push({
        id: movId,
        product_id: prod.id,
        delta: body.p_amount,
        type: "receipt",
        user_id: body.p_user_id,
        order_id: "",
        note: body.p_note,
        after_quantity: prod.quantity,
        created_at: body.p_now,
      });
      return { status: 200, text: JSON.stringify({ ok: true, after_quantity: prod.quantity, movement_id: movId }) };
    }

    if (p === "/rest/v1/rpc/rpc_create_draft_order") {
      const oid = `O${db.seqOrder++}`;
      let total = 0;
      for (const it of body.p_items_json) {
        const prod = db.products.find((x) => x.id === it.product_id && x.active);
        if (!prod || it.quantity < 1 || it.quantity > prod.quantity) {
          return { status: 200, text: JSON.stringify({ ok: false, error: "Insufficient stock." }) };
        }
        total += it.quantity * prod.price_cents;
        db.order_items.push({
          order_id: oid,
          product_id: prod.id,
          product_name: prod.name,
          quantity: it.quantity,
          price_cents: prod.price_cents,
        });
      }
      db.orders.push({
        id: oid,
        status: "draft",
        user_id: body.p_user_id,
        created_at: body.p_now,
        total_cents: total,
        completed_at: 0,
      });
      return { status: 200, text: JSON.stringify({ ok: true, order_id: oid, total_cents: total }) };
    }

    if (p === "/rest/v1/rpc/rpc_complete_sale") {
      const ord = db.orders.find((o) => o.id === body.p_order_id);
      if (!ord || ord.status !== "draft") {
        return { status: 200, text: JSON.stringify({ ok: false, error: "Order already processed." }) };
      }
      const items = db.order_items.filter((i) => i.order_id === ord.id);
      for (const it of items) {
        const prod = db.products.find((x) => x.id === it.product_id && x.active);
        if (!prod || prod.quantity < it.quantity) {
          return { status: 200, text: JSON.stringify({ ok: false, error: "Insufficient stock. No stock or order records were changed." }) };
        }
      }
      for (const it of items) {
        const prod = db.products.find((x) => x.id === it.product_id);
        prod.quantity -= it.quantity;
        db.stock_movements.push({
          id: `M${db.seqMove++}`,
          product_id: prod.id,
          delta: -it.quantity,
          type: "sale",
          user_id: body.p_actor_id,
          order_id: ord.id,
          note: "Completed sale",
          after_quantity: prod.quantity,
          created_at: body.p_now,
        });
      }
      ord.status = "completed";
      ord.completed_at = body.p_now;
      return { status: 200, text: JSON.stringify({ ok: true, order_id: ord.id }) };
    }

    return { status: 404, text: JSON.stringify({ error: `Unhandled mock path: ${p}` }) };
  }

  return { db, handler };
}

function readCString(mem, ptr) {
  const bytes = new Uint8Array(mem.buffer);
  let end = ptr;
  while (end < bytes.length && bytes[end] !== 0) end++;
  return dec.decode(bytes.subarray(ptr, end));
}

function writeCString(mem, ptr, cap, text) {
  const b = enc.encode(text);
  const len = Math.min(b.length, cap - 1);
  const view = new Uint8Array(mem.buffer, ptr, cap);
  view.set(b.subarray(0, len), 0);
  view[len] = 0;
  return len;
}

function invokeWasm(mockSupa, { method, path: reqPath, query = "", token = "", body = "" }) {
  const instance = new WebAssembly.Instance(wasmModule);
  const e = instance.exports;
  const envelope = JSON.stringify({
    method,
    path: reqPath,
    query,
    session_token: token,
    body: typeof body === "string" ? body : JSON.stringify(body),
    auth_secret: "wasm-integration-secret-key-2026",
    dev_trace: true,
    now_unix: Math.floor(Date.now() / 1000),
    entropy_hex: crypto.randomBytes(32).toString("hex"),
  });

  const inLen = writeCString(e.memory, e.wasm_get_input_ptr(), e.wasm_get_input_cap(), envelope);
  let step = e.wasm_api_start(inLen);

  while (step === 1) {
    const dbMethod = readCString(e.memory, e.wasm_get_db_method_ptr());
    const dbPath = readCString(e.memory, e.wasm_get_db_path_ptr());
    const dbBody = readCString(e.memory, e.wasm_get_db_body_ptr());
    const dbRes = mockSupa.handler(dbMethod, dbPath, dbBody);
    const rLen = writeCString(e.memory, e.wasm_get_db_resp_ptr(), e.wasm_get_db_resp_cap(), dbRes.text);
    step = e.wasm_api_resume(dbRes.status, rLen);
  }

  assert.equal(step, 0, `WASM execution failed with step=${step}`);
  const out = JSON.parse(readCString(e.memory, e.wasm_get_output_ptr()));
  return {
    httpStatus: out.http_status,
    setCookieToken: out.set_cookie_token,
    payload: JSON.parse(out.body),
  };
}

// Run WASM Bridge Integration Suite
const supa = createMockSupabase();

// 1. Setup status -> false
let res = invokeWasm(supa, { method: "GET", path: "/api/auth/setup-status" });
assert.equal(res.httpStatus, 200);
assert.equal(res.payload.data.has_admin, false);

// 2. First Admin Setup & Login
res = invokeWasm(supa, {
  method: "POST",
  path: "/api/auth/first-admin",
  body: {
    name: "WASM Admin",
    identity: "admin@gmail.com",
    password: "AdminPass1!",
    question: "0",
    answer: "dhaka",
  },
});
assert.equal(res.httpStatus, 201);
assert.equal(res.payload.trace.module, "authentication/first_admin.c");

res = invokeWasm(supa, {
  method: "POST",
  path: "/api/auth/login",
  body: { identity: "admin@gmail.com", password: "AdminPass1!" },
});
assert.equal(res.httpStatus, 200);
const adminToken = res.setCookieToken;
assert.ok(adminToken.length > 40);

// 3. Add product via WASM -> verify in shared DB
res = invokeWasm(supa, {
  method: "POST",
  path: "/api/products",
  token: adminToken,
  body: { id: "WASM-101", name: "POS Printer", category: "Hardware", price: "320.50", quantity: "4" },
});
assert.equal(res.httpStatus, 201);
assert.equal(supa.db.products[0].price_cents, 32050);

// 4. Receive stock (+6 -> 10)
res = invokeWasm(supa, {
  method: "POST",
  path: "/api/inventory/receive",
  token: adminToken,
  body: { product_id: "WASM-101", quantity: "6", note: "WASM restock" },
});
assert.equal(res.httpStatus, 200);
assert.equal(res.payload.data.after_quantity, 10);

// 5. Concurrent sale check: draft1 for 7, draft2 for 5 -> complete draft1 succeeds (stock=3), complete draft2 fails (insufficient stock!)
const d1 = invokeWasm(supa, {
  method: "POST",
  path: "/api/sales/draft",
  token: adminToken,
  body: { items_spec: "WASM-101:7" },
});
const d2 = invokeWasm(supa, {
  method: "POST",
  path: "/api/sales/draft",
  token: adminToken,
  body: { items_spec: "WASM-101:5" },
});
assert.equal(d1.httpStatus, 201);
assert.equal(d2.httpStatus, 201);

const c1 = invokeWasm(supa, {
  method: "POST",
  path: `/api/sales/${d1.payload.data.order_id}/complete`,
  token: adminToken,
  body: {},
});
assert.equal(c1.httpStatus, 200);
assert.equal(supa.db.products[0].quantity, 3);

const c2 = invokeWasm(supa, {
  method: "POST",
  path: `/api/sales/${d2.payload.data.order_id}/complete`,
  token: adminToken,
  body: {},
});
assert.equal(c2.httpStatus, 409);
assert.equal(supa.db.products[0].quantity, 3);

// 6. Reports via WASM
res = invokeWasm(supa, { method: "GET", path: "/api/reports", token: adminToken });
assert.equal(res.httpStatus, 200);
assert.equal(res.payload.data.total_units, 3);
assert.equal(res.payload.data.completed_sales_cents, 7 * 32050);
assert.equal(res.payload.data.low_stock.length, 1);

// 7. Staff request an adjustment through the WASM API. Approval stays with a reviewer.
const requestPath = "/api/inventory/adjustment-requests";
const adminAccount = supa.db.users[0];
const staffToken = (identity, id) => {
  supa.db.users.push({ ...adminAccount, id, identity, role: "staff", permission_grants: 0 });
  const login = invokeWasm(supa, {
    method: "POST", path: "/api/auth/login", body: { identity, password: "AdminPass1!" },
  });
  assert.equal(login.httpStatus, 200);
  return login.setCookieToken;
};
const requester = staffToken("staff1@gmail.com", "U20");
const colleague = staffToken("staff2@gmail.com", "U21");
const reportCount = { product_id: "WASM-101", quantity: "2", note: "Physical count" };
const decision = { request_id: "1", decision: "approve" };
assert.equal(invokeWasm(supa, { method: "POST", path: requestPath, token: requester, body: reportCount }).httpStatus, 201);
assert.equal(invokeWasm(supa, { method: "POST", path: requestPath, token: requester, body: reportCount }).httpStatus, 409);
assert.equal(invokeWasm(supa, { method: "GET", path: requestPath, token: requester }).payload.data.length, 1);
assert.equal(invokeWasm(supa, { method: "GET", path: requestPath, token: colleague }).payload.data.length, 0);
assert.equal(invokeWasm(supa, { method: "POST", path: requestPath + "/review", token: requester, body: decision }).httpStatus, 403);
assert.equal(supa.db.products[0].quantity, 3);
assert.equal(invokeWasm(supa, { method: "POST", path: requestPath + "/review", token: adminToken, body: decision }).httpStatus, 200);
assert.equal(supa.db.products[0].quantity, 2);
assert.equal(invokeWasm(supa, { method: "POST", path: requestPath + "/review", token: adminToken, body: decision }).httpStatus, 409);

console.log("[PASS] test_wasm_bridge (C/WASM replay, concurrent sales, reports, and adjustment requests)");
