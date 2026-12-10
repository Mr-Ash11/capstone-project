# Testing Guide — STOCKROOM 2.0

## Test Layers

| Layer | Location | What It Verifies |
|---|---|---|
| C Unit Tests (Validation) | `tests/unit/test_validation.c` | Gmail/BD mobile normalization, strong passwords, integer overflow, integer-cent money parsing, labels, product IDs |
| C Unit Tests (Crypto & Session) | `tests/unit/test_hash_session.c` | PBKDF2-HMAC-SHA256 salting & constant-time verify, HMAC-SHA256 token signing, tamper rejection, expiration |
| C Unit Tests (Business Logic) | `tests/unit/test_business_logic.c` | First admin, registration, login lockouts, recovery, product CRUD, receive/adjust stock, sales draft/complete/cancel, RBAC, DB failure (`503`) |
| C API Integration Tests | `tests/integration/test_api_flows.c` | Full HTTP-style JSON routing through `api_handle_request()`, cookie auth, IDOR protection (`staff` isolation), reports, dev traces |
| WASM Bridge Integration & Sync Tests | `tests/integration/test_wasm_bridge.mjs` | Loads compiled `cloudflare/wasm/stockroom_core.wasm`, executes multi-hop DB replay loops, simulates concurrent Terminal + Website sync |
| Database Schema & RPC Verification | `tests/database/verify_schema.mjs` | Verifies SQL syntax, required tables, foreign keys, `CHECK` constraints, `FOR UPDATE` RPCs, and RLS policies (plus optional live Supabase probe) |
| Frontend & E2E Smoke Tests | `tests/e2e/e2e_smoke.mjs` | Verifies compiled frontend bundle, WASM API login → add product → receive stock → sale → RBAC rejection flow end-to-end |

## Running All Tests

```bat
tests\unit\run_unit_tests.bat
node tests\integration\test_wasm_bridge.mjs
node tests\database\verify_schema.mjs
node tests\e2e\e2e_smoke.mjs
```
