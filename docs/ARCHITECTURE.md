# System Architecture — STOCKROOM 2.0

## 1. Core Architectural Principle
**100% of business logic lives exclusively in C11 (`backend/core/`).**
Neither the React frontend nor the Cloudflare Worker TypeScript adapter makes validation decisions, password checks, RBAC enforcement, stock math, or report calculations.

```
┌───────────────────────────┐         ┌──────────────────────────────┐
│   Website (React + Vite)  │         │  Native C Terminal (Windows) │
│   Cloudflare Pages        │         │  terminal/stockroom.exe      │
└─────────────┬─────────────┘         └──────────────┬───────────────┘
              │ HTTPS JSON + HttpOnly Cookie         │ Direct C Function Calls
              ▼                                      ▼
┌───────────────────────────┐         ┌──────────────────────────────┐
│ Cloudflare Worker Adapter │         │   Shared C11 Business Core   │
│ (Transport & CORS only)   │         │   backend/core/*             │
│ cloudflare/worker/index.ts│         └──────────────┬───────────────┘
└─────────────┬─────────────┘                        │
              │ Instantiates                         │
              ▼                                      │
┌───────────────────────────┐                        │
│  stockroom_core.wasm      │                        │
│  (Same C11 Business Core) │                        │
└─────────────┬─────────────┘                        │
              │                                      │
              ▼                                      ▼
┌────────────────────────────────────────────────────────────────────┐
│           C Repository Layer (backend/database/repository.c)       │
└─────────────────────────┬──────────────────────────┬───────────────┘
                          │ Worker fetch()           │ WinHTTP TLS
                          ▼                          ▼
┌────────────────────────────────────────────────────────────────────┐
│        Shared Supabase PostgreSQL Database (Single Source)         │
│  Tables + CHECK Constraints + Foreign Keys + FOR UPDATE RPCs + RLS │
└────────────────────────────────────────────────────────────────────┘
```

---

## 2. How C Runs Synchronously Inside Asynchronous Cloudflare Workers

Cloudflare Workers use asynchronous `fetch()` calls, while standard C functions are synchronous. Rather than rewriting every C business module into fragmented callbacks or introducing JavaScript business logic, STOCKROOM 2.0 uses a **Deterministic Replay Cache** inside `backend/database/repository.c` and `backend/api/wasm_entry.c`:

1. `cloudflare/runtime-adapter/wasm-bridge.ts` generates 32 bytes of `crypto.getRandomValues` entropy and current `now_unix`, writes the HTTP request envelope into WASM linear memory, and calls `wasm_api_start(inputLen)`.
2. `wasm_entry.c` calls `api_handle_request()` (`backend/api/api_router.c`), which routes directly to the feature function (e.g. `product_add()`, `auth_login()`, `sale_complete()`).
3. When `repository.c` reaches an uncached database call (`db_adapter_request()`), it records `(method, path, body)` and returns a yield signal (`step = 1`).
4. The minimal JS bridge performs `await fetch(SUPABASE_URL + path, ...)` using the server-side `SUPABASE_SERVICE_ROLE_KEY`, writes the raw HTTP response into WASM memory, and calls `wasm_api_resume(httpStatus, respLen)`.
5. On replay, `repository.c` returns cached responses for prior DB calls and resets the per-request SHA256-CTR DRBG to the exact initial entropy seed, ensuring deterministic salts/tokens until all DB calls finish (`step = 0`).

**Result:** Both Native C Terminal and Cloudflare Worker execute the **exact same linear C functions** with zero duplicated logic.

---

## 3. Security Architecture

| Layer | Mechanism | Implementation |
|---|---|---|
| Password Hashing | PBKDF2-HMAC-SHA256 (10,000 iterations, 16-byte CSPRNG salt, constant-time compare) | `backend/core/common/sha256.c`, `hash.c` |
| Session Auth | HMAC-SHA256 signed token verified in C + `HttpOnly; SameSite` cookie + live `token_version` & `status` check | `backend/core/authentication/session.c`, `api_router.c` |
| Authorization (RBAC) | Shared C capability checks with role-specific optional grants. Active sessions read grants from the database. | `backend/core/accounts/permissions.c`, `backend/api/api_router.c`, `terminal/src/main.c` |
| Recovery Protection | 3 wrong logins required; 3 wrong security answers trigger 15-minute lock; stateless hashed recovery token (`600s` TTL) | `backend/core/authentication/forgot_password.c` |
| SQL Injection Defense | PostgREST URL-encoded filters + parameterized PL/pgSQL RPCs (`rpc_*`) | `backend/database/repository.c`, `002_rpc_transactions.sql` |
| Secret Isolation | `SUPABASE_SERVICE_ROLE_KEY` & `AUTH_SECRET` never shipped to browser; RLS enabled on all tables | `003_rls_and_realtime.sql`, `.env.example` |
| Endpoint Rate Limiting | Sliding window limit (30 req/min/IP) on auth/recovery endpoints in Worker transport | `cloudflare/worker/index.ts` |

| Operation | Admin | Manager | Staff |
|---|---|---|---|
| Edit product catalog | Add, edit, and delete | Add and edit by grant | View |
| Record stock receipts | Allowed | Allowed | By grant |
| Apply or review stock adjustments | Allowed | By grant | Request adjustment |
| Sales and drafts | All orders | All orders | Own orders |
| Stock movement history | All movements; edit notes | All movements; edit notes | Own movements |
| Operational reports | Allowed | Allowed | Own sales and movements through dashboard/history |
| Account roles and optional grants | Manage | Own profile | Own profile |

Stock adjustment requests record the system count at submission. Approval locks the request and the product before comparing and applying the new count. A changed count requires rejection and a new request. This workflow and its C entry points are shared by the Worker and native terminal.

The native terminal has a service-role database credential by design and must run on a trusted workstation. Staff using their own devices should access Stockroom through the Worker.

---

## 4. Development Execution Tracing

When `DEV_TRACE=1`, `backend/core/common/trace.c` attaches a structured `ExecutionTrace` object to API responses and terminal screens containing `request_id`, `timestamp`, `endpoint`, `module`, `function`, `validations`, `repository`, `tables`, `result`, and `db_effect`. Sensitive values (passwords, answers, tokens, invite codes) are never recorded. In production (`DEV_TRACE=0`), tracing is disabled by default.
